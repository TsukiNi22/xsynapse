/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author TsukiNi

File Name:
##  @file sync.cpp

File Description:
##  A vault kept in a git repository: commits by itself, sent when the user says
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/sync/conflicts.hpp"
#include "xsynapse/core/vault/places.hpp"
#include "xsynapse/core/sync/secrets.hpp"
#include "xsynapse/core/sync/Repo.hpp"
#include "xsynapse/core/sync/sync.hpp"
#include <x/app/doctor/Doctor.hpp>
#include <x/app/paths/files.hpp>
#include <algorithm>
#include <sstream>
#include <chrono>

static constexpr std::size_t MOST_NAMED = 5; // files named in a commit message
static constexpr unsigned MOST_DEPTH = 3;    // of the search of vaults

static void invalid(const std::string& reason)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, reason);
}

// Said as it is: a program which is not there answers nothing at all
static void need_git(void)
{
    if (!x::app::find_program("git"))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "git is not installed");
}

static xsynapse::sync::Repo repo_of(const xsynapse::vault::Vault& vault)
{
    std::optional<xsynapse::sync::Repo> repo = xsynapse::sync::Repo::of(vault.root());

    if (!repo) invalid(vault.name() + " is in no repository (xsynapse sync init)");
    return std::move(*repo);
}

// The vault as git names it, "." when it is the whole repository
static std::string scope_of(const xsynapse::sync::Repo& repo, const xsynapse::vault::Vault& vault)
{
    const std::string scope = repo.relative(vault.root());

    return scope.empty() ? "." : scope;
}

static std::vector<std::string> lines_of(const std::string& text)
{
    std::istringstream stream(text);
    std::vector<std::string> lines;
    std::string line;

    while (std::getline(stream, line))
        if (!line.empty()) lines.push_back(line);
    return lines;
}

static std::vector<std::string> changed_of(const xsynapse::sync::Repo& repo, const std::string& scope)
{
    const std::vector<std::string> parts = xsynapse::sync::split_zero(
        repo.check({"status", "--porcelain=v1", "-z", "--untracked-files=all", "--", scope}));
    std::vector<std::string> files;

    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (parts[i].size() < 4) continue;
        files.push_back(parts[i].substr(3));
        // A rename is followed by the old name
        if (parts[i][0] == 'R' || parts[i][0] == 'C') ++i;
    }
    return files;
}

static std::string upstream_of(const xsynapse::sync::Repo& repo)
{
    const xsynapse::sync::Done done = xsynapse::sync::run_git(repo.root(), {"rev-parse", "--abbrev-ref", "--symbolic-full-name", "@{u}"}, true);

    return done.code != 0 || done.output.empty() ? "" : lines_of(done.output).front();
}

static std::string remote_of(const xsynapse::sync::Repo& repo)
{
    const std::vector<std::string> remotes = lines_of(repo.check({"remote"}));

    if (remotes.empty()) return "";
    return std::ranges::find(remotes, "origin") != remotes.end() ? "origin" : remotes.front();
}

xsynapse::sync::State xsynapse::sync::state_of(const xsynapse::vault::Vault& vault)
{
    const std::optional<xsynapse::sync::Repo> repo = xsynapse::sync::Repo::of(vault.root());
    xsynapse::sync::State state;

    if (!repo) return state;
    state.repository = true;
    state.root = repo->root();
    state.changed = changed_of(*repo, scope_of(*repo, vault));
    state.merging = repo->merging();
    if (state.merging) state.conflicts = xsynapse::sync::unmerged_of(*repo);
    const std::string remote = remote_of(*repo);
    if (!remote.empty()) state.remote = lines_of(repo->check({"remote", "get-url", remote})).front();
    const std::string upstream = upstream_of(*repo);
    if (!upstream.empty()) {
        std::istringstream counts(repo->check({"rev-list", "--left-right", "--count", "HEAD..." + upstream}));
        counts >> state.ahead >> state.behind;
    }
    return state;
}

void xsynapse::sync::init(const xsynapse::vault::Vault& vault, const std::filesystem::path& folder)
{
    const std::filesystem::path top = folder.empty() ? vault.root() : std::filesystem::weakly_canonical(folder);
    const std::filesystem::path down = std::filesystem::weakly_canonical(vault.root()).lexically_relative(top);

    need_git();
    if (down.empty() || *down.begin() == "..") invalid("the repository has to hold the vault");
    if (xsynapse::sync::Repo::of(vault.root()))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Override, "the vault is already in a repository");
    const xsynapse::sync::Done done = xsynapse::sync::run_git(top, {"init", "--initial-branch=main"});
    if (done.code != 0) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, done.output);
}

void xsynapse::sync::set_remote(const xsynapse::vault::Vault& vault, const std::string& url)
{
    const xsynapse::sync::Repo repo = repo_of(vault);

    // An address that starts like an option is one
    if (url.empty() || url.starts_with('-') || url.find("::") == 0) invalid("not an address of a repository");
    (void)repo.check({"remote", remote_of(repo).empty() ? "add" : "set-url", "origin", url});
}

static std::string message_of(const std::vector<std::string>& files)
{
    std::vector<std::string> names;

    for (const std::string& file: files)
        if (file.ends_with(".syn")) names.push_back(xsynapse::vault::utf8(xsynapse::vault::from_utf8(file).stem()));
    if (names.empty()) return "vault: " + std::to_string(files.size()) + " file(s)";
    std::string message = "notes: ";
    for (std::size_t i = 0; i < names.size() && i < MOST_NAMED; ++i)
        message += (i == 0 ? "" : ", ") + names[i];
    if (names.size() > MOST_NAMED) message += " and " + std::to_string(names.size() - MOST_NAMED) + " more";
    return message;
}

std::optional<std::string> xsynapse::sync::commit(const xsynapse::vault::Vault& vault)
{
    const xsynapse::sync::Repo repo = repo_of(vault);
    const std::string scope = scope_of(repo, vault);

    if (repo.merging())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Override,
            "a merge waits for its conflicts to be settled (xsynapse sync resolve)");
    const std::vector<std::string> files = changed_of(repo, scope);
    if (files.empty()) return std::nullopt;
    const std::string message = message_of(files);
    (void)repo.check({"add", "--all", "--", scope});
    (void)repo.check({"commit", "--message", message, "--", scope});
    return message;
}

std::optional<std::string> xsynapse::sync::auto_commit(const xsynapse::vault::Vault& vault)
{
    if (!vault.config().autoCommit) return std::nullopt;
    const std::optional<xsynapse::sync::Repo> repo = xsynapse::sync::Repo::of(vault.root());
    if (!repo || repo->merging()) return std::nullopt;
    const std::filesystem::file_time_type limit = std::filesystem::file_time_type::clock::now() - std::chrono::seconds(vault.config().idle);
    for (const std::string& file: changed_of(*repo, scope_of(*repo, vault))) {
        std::error_code error;
        const std::filesystem::file_time_type time = std::filesystem::last_write_time(repo->root() / xsynapse::vault::from_utf8(file), error);
        // Still being written
        if (!error && time > limit) return std::nullopt;
    }
    return xsynapse::sync::commit(vault);
}

std::vector<std::string> xsynapse::sync::outgoing(const xsynapse::vault::Vault& vault)
{
    const xsynapse::sync::Repo repo = repo_of(vault);
    const std::string upstream = upstream_of(repo);
    const std::string range = upstream.empty() ? "HEAD" : upstream + "..HEAD";
    std::vector<std::string> lines = lines_of(repo.check({"log", "--oneline", "--no-decorate", range}));

    if (lines.empty()) return lines;
    for (const std::string& file: lines_of(repo.check({"log", "--name-status", "--pretty=format:", range}))) {
        if (std::ranges::find(lines, file) == lines.end()) lines.push_back(file);
    }
    return lines;
}

std::vector<std::string> xsynapse::sync::secrets_of(const xsynapse::vault::Vault& vault)
{
    const xsynapse::sync::Repo repo = repo_of(vault);
    const std::string upstream = upstream_of(repo);
    std::vector<std::string> found;
    std::string file;

    // Every line ever added by what would leave: a secret removed later is still sent
    const std::string history = repo.check({"log", "--patch", "--no-color", "--no-ext-diff", "--no-textconv", "--pretty=format:",
        upstream.empty() ? "HEAD" : upstream + "..HEAD"});
    for (const std::string& text: lines_of(history)) {
        if (text.starts_with("+++ ")) {
            file = text.size() > 6 ? text.substr(6) : "";
        } else if (text.starts_with('+')) {
            for (const xsynapse::sync::Secret& secret: xsynapse::sync::find_secrets(std::string_view(text).substr(1)))
                found.push_back(file + ": " + secret.kind);
        }
    }
    // Compressed details cannot be read in a patch
    for (const std::string& path: vault.notes()) {
        try {
            const xsynapse::note::Note note = vault.load(path);
            for (const xsynapse::note::Section& section: note.sections) {
                if (section.place != xsynapse::note::Place::Packed) continue;
                for (const xsynapse::sync::Secret& secret: xsynapse::sync::find_secrets(section.detail))
                    found.push_back(path + " (" + section.name + "): " + secret.kind);
            }
        } catch (const utils::exception::IException&) {
            found.push_back(path + ": unreadable, not checked");
        }
    }
    std::ranges::sort(found);
    found.erase(std::ranges::unique(found).begin(), found.end());
    return found;
}

void xsynapse::sync::push(const xsynapse::vault::Vault& vault)
{
    const xsynapse::sync::Repo repo = repo_of(vault);
    const std::string remote = remote_of(repo);

    if (remote.empty()) invalid("no remote (xsynapse sync remote <url>)");
    const xsynapse::sync::Done done = upstream_of(repo).empty()
        ? repo.run({"push", "--set-upstream", remote, "HEAD"}) : repo.run({"push"});
    if (done.code != 0)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "git push failed:\n" + done.output);
}

void xsynapse::sync::ignore(const xsynapse::vault::Vault& vault, std::string_view folder)
{
    const xsynapse::sync::Repo repo = repo_of(vault);
    const std::string scope = scope_of(repo, vault);
    const std::string safe = xsynapse::vault::safe_folder(folder);

    if (safe.empty()) invalid("a folder of the vault");
    const std::filesystem::path file = repo.root() / ".gitignore";
    const std::string entry = "/" + (scope == "." ? "" : scope + "/") + safe + "/";
    std::string content = x::app::read_file(file).value_or("");
    const std::vector<std::string> lines = lines_of(content);
    if (std::ranges::find(lines, entry) == lines.end()) {
        if (!content.empty() && !content.ends_with('\n')) content += '\n';
        x::app::write_file(file, content + entry + "\n", x::app::Access::Shared);
    }
    // Already committed files stay on disk, they only leave the index
    (void)repo.run({"rm", "-r", "--cached", "--quiet", "--ignore-unmatch", "--", entry.substr(1)});
}

void xsynapse::sync::annex(const xsynapse::vault::Vault& vault, std::string_view folder, const std::string& url)
{
    const std::string safe = xsynapse::vault::safe_folder(folder);
    const std::filesystem::path target = vault.file(safe);

    if (safe.empty() || !std::filesystem::is_directory(target)) invalid("a folder of the vault");
    if (url.starts_with('-') || url.find("::") == 0) invalid("not an address of a repository");
    need_git();
    xsynapse::sync::ignore(vault, safe);
    const xsynapse::sync::Done made = xsynapse::sync::run_git(target, {"init", "--initial-branch=main"});
    if (made.code != 0) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, made.output);
    if (!url.empty()) (void)xsynapse::sync::run_git(target, {"remote", "add", "origin", url});
}

void xsynapse::sync::clone(const std::string& url, const std::filesystem::path& folder)
{
    std::error_code error;

    if (url.empty() || url.starts_with('-') || url.find("::") == 0) invalid("not an address of a repository");
    need_git();
    if (std::filesystem::exists(folder, error) && (!std::filesystem::is_directory(folder) || !std::filesystem::is_empty(folder)))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Override, "not an empty folder: " + folder.string());
    const std::filesystem::path full = std::filesystem::absolute(folder);
    std::filesystem::create_directories(full, error);
    if (error) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, full.string() + ": " + error.message());
    const xsynapse::sync::Done done = xsynapse::sync::run_git(full, {"clone", "--config", "core.symlinks=false", "--", url, "."});
    if (done.code != 0) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "git clone failed:\n" + done.output);
}

std::vector<std::filesystem::path> xsynapse::sync::vaults_under(const std::filesystem::path& folder)
{
    std::vector<std::filesystem::path> found;
    std::error_code error;

    if (xsynapse::vault::is_vault(folder)) found.push_back(folder);
    std::filesystem::recursive_directory_iterator it(folder, std::filesystem::directory_options::skip_permission_denied, error);
    for (; !error && it != std::filesystem::recursive_directory_iterator(); it.increment(error)) {
        if (!it->is_directory() || it->is_symlink() || it->path().filename().string().starts_with('.')) {
            it.disable_recursion_pending();
            continue;
        }
        if (it.depth() >= static_cast<int>(MOST_DEPTH) - 1) it.disable_recursion_pending();
        if (xsynapse::vault::is_vault(it->path())) found.push_back(it->path());
    }
    std::ranges::sort(found);
    return found;
}
