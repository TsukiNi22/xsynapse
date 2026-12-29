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
##  @file Repo.cpp

File Description:
##  The git repository that holds a folder, driven by the git program
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/note/format.hpp"
#include "xsynapse/core/vault/places.hpp"
#include "xsynapse/core/sync/Repo.hpp"
#include <x/app/process/Command.hpp>
#include <x/app/system.hpp>
#include <algorithm>
#include <chrono>
#include <mutex>

static constexpr std::size_t MOST_OUTPUT = 32 * 1024 * 1024; // bytes
static constexpr std::chrono::seconds MOST_WAIT{180};

xsynapse::sync::Done xsynapse::sync::run_git(const std::filesystem::path& folder, const std::vector<std::string>& arguments, const bool alone)
{
    static std::once_flag quiet;
    // No "ext::" address: a cloned setting could run anything. No link: it could point anywhere.
    // A file named "[a].syn" is that file, not a pattern
    std::vector<std::string> full = {
        "--literal-pathspecs", "-C", folder.string(), "-c", "core.quotepath=false", "-c", "protocol.ext.allow=never", "-c", "core.symlinks=false",
    };

    std::call_once(quiet, [](void) {x::app::set_environment("GIT_TERMINAL_PROMPT", "0");});
    full.insert(full.end(), arguments.begin(), arguments.end());
    const x::app::CommandResult result = x::app::run_command("git", full, {.timeout = MOST_WAIT, .limit = MOST_OUTPUT,
        .errors = alone ? x::app::ErrorOutput::Dropped : x::app::ErrorOutput::Merged});
    // A cut output must never be taken for a whole file
    if (result.timedOut || result.truncated)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read,
            result.timedOut ? "git did not answer" : "git answered too much");
    return {result.code, result.output};
}

std::vector<std::string> xsynapse::sync::split_zero(std::string_view output)
{
    std::vector<std::string> parts;
    std::size_t start = 0;

    while (start < output.size()) {
        const std::size_t end = std::min(output.find('\0', start), output.size());
        parts.emplace_back(output.substr(start, end - start));
        start = end + 1;
    }
    return parts;
}

std::optional<xsynapse::sync::Repo> xsynapse::sync::Repo::of(const std::filesystem::path& folder)
{
    const xsynapse::sync::Done done = xsynapse::sync::run_git(folder, {"rev-parse", "--show-toplevel"}, true);
    std::string top = done.output;

    while (top.ends_with('\n') || top.ends_with('\r'))
        top.pop_back();
    if (done.code != 0 || top.empty()) return std::nullopt;
    return xsynapse::sync::Repo(xsynapse::vault::from_utf8(top));
}

// xstyle: ignore-next CPP-SINGLE-STATEMENT (run_git is declared after the class)
xsynapse::sync::Done xsynapse::sync::Repo::run(const std::vector<std::string>& arguments) const
{
    return xsynapse::sync::run_git(this->_root, arguments);
}

std::string xsynapse::sync::Repo::check(const std::vector<std::string>& arguments) const
{
    xsynapse::sync::Done done = xsynapse::sync::run_git(this->_root, arguments, true);

    if (done.code == 0) return std::move(done.output);
    // Asked again to have what it says
    const xsynapse::sync::Done said = this->run({"status", "--short", "--branch"});
    std::string command;
    for (const std::string& argument: arguments)
        command += " " + argument;
    throw utils::exception::ErrorException(utils::exception::InternalCode::Read,
        "git" + command + " failed (" + std::to_string(done.code) + ")\n" + std::string(xsynapse::note::cut_text(said.output, 600)));
}

std::optional<std::string> xsynapse::sync::Repo::show(std::string_view revision, std::string_view path) const
{
    xsynapse::sync::Done done = xsynapse::sync::run_git(this->_root, {"show", std::string(revision) + ":" + std::string(path)}, true);

    if (done.code != 0) return std::nullopt;
    return std::move(done.output);
}

std::string xsynapse::sync::Repo::relative(const std::filesystem::path& path) const
{
    const std::filesystem::path full = std::filesystem::weakly_canonical(path);
    std::filesystem::path below;
    std::error_code error;

    // Folders compared as files, not as texts: one has several names (the short ones of Windows, another case)
    for (std::filesystem::path above = full; above != above.parent_path(); above = above.parent_path()) {
        if (std::filesystem::equivalent(above, this->_root, error)) return xsynapse::vault::utf8(below);
        below = below.empty() ? above.filename() : above.filename() / below;
    }
    return xsynapse::vault::utf8(full.lexically_relative(std::filesystem::weakly_canonical(this->_root)));
}

bool xsynapse::sync::Repo::merging(void) const
{
    return xsynapse::sync::run_git(this->_root, {"rev-parse", "--quiet", "--verify", "MERGE_HEAD"}, true).code == 0;
}
