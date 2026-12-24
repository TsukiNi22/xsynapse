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
##  @file sync_commands.cpp

File Description:
##  Obsidian import, Markdown export and the git repository of a vault
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/obsidian/transfer.hpp"
#include "xsynapse/core/edit/operations.hpp"
#include "xsynapse/ui/cli/commands.hpp"
#include "xsynapse/core/note/Note.hpp"
#include "xsynapse/core/sync/sync.hpp"
#include <algorithm>
#include <set>

static void invalid(const std::string& reason)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, reason);
}

static std::filesystem::path folder_of_word(const xsynapse::cli::Context& context, const std::size_t index, std::string_view what)
{
    return std::filesystem::absolute(xsynapse::vault::from_utf8(xsynapse::cli::target(context, index, what))).lexically_normal();
}

static void list_lines(std::ostream& output, std::string_view title, const std::vector<std::string>& lines)
{
    if (lines.empty()) return;
    output << title << " (" << lines.size() << "):\n";
    for (const std::string& line: lines)
        output << "  " << line << '\n';
}

int xsynapse::cli::import_command(xsynapse::cli::Context& context)
{
    const xsynapse::vault::Library library(context.places);
    const xsynapse::agent::Actor actor = xsynapse::cli::actor_of(context);

    xsynapse::cli::require(actor, xsynapse::access::Level::Admin);
    const std::filesystem::path source = folder_of_word(context, 0, "folder of the Obsidian vault");
    const xsynapse::vault::Vault vault = library.open(context.arguments.vault);
    xsynapse::agent::Service service{xsynapse::vault::Library(context.places)};
    std::set<std::string, std::less<>> given; // not indexed yet
    service.sync();
    const xsynapse::obsidian::Imported done = xsynapse::obsidian::import_vault(vault, {
        .source = source,
        .folder = context.arguments.in,
        .author = actor.name,
        .id = [&](void) {
            std::string id = xsynapse::edit::free_id(service.indexes());
            while (!given.insert(id).second)
                id = xsynapse::edit::free_id(service.indexes());
            return id;
        },
    });
    service.sync();

    context.output << "imported into " << vault.name() << ": " << done.created << " new, " << done.updated << " updated, "
        << done.unchanged << " unchanged, " << done.attachments << " attachments\n";
    list_lines(context.output, "edited here, left as they are", done.edited);
    list_lines(context.output, "links to nothing", done.unresolved);
    list_lines(context.output, "skipped", done.skipped);
    return OK;
}

int xsynapse::cli::export_command(xsynapse::cli::Context& context)
{
    const xsynapse::vault::Library library(context.places);

    xsynapse::cli::require(xsynapse::cli::actor_of(context), xsynapse::access::Level::Admin);
    const std::filesystem::path destination = folder_of_word(context, 0, "destination folder");
    const xsynapse::vault::Vault vault = library.open(context.arguments.vault);
    const xsynapse::obsidian::Exported done = xsynapse::obsidian::export_vault(vault, destination);

    context.output << "exported " << vault.name() << ": " << done.notes << " notes, " << done.attachments << " attachments\n";
    list_lines(context.output, "skipped", done.skipped);
    return done.skipped.empty() ? OK : 1;
}

static void show_state(xsynapse::cli::Context& context, const xsynapse::vault::Vault& vault)
{
    const xsynapse::sync::State state = xsynapse::sync::state_of(vault);

    if (!state.repository) {
        context.output << vault.name() << ": no repository (xsynapse sync init)\n";
        return;
    }
    context.output << vault.name() << ": " << xsynapse::vault::utf8(state.root) << '\n';
    context.output << "remote: " << (state.remote.empty() ? "none" : state.remote) << '\n';
    context.output << "not committed: " << state.changed.size() << ", to push: " << state.ahead
        << ", to pull: " << state.behind << '\n';
    list_lines(context.output, "to settle", state.conflicts);
}

static int push(xsynapse::cli::Context& context, const xsynapse::vault::Vault& vault)
{
    const std::vector<std::string> lines = xsynapse::sync::outgoing(vault);

    if (lines.empty()) {
        context.output << "nothing to push\n";
        return OK;
    }
    list_lines(context.output, "would be sent", lines);
    const std::vector<std::string> secrets = xsynapse::sync::secrets_of(vault);
    list_lines(context.output, "warning, this looks like secrets", secrets);
    if (!xsynapse::cli::confirm(context, secrets.empty() ? "Push?" : "Push with these possible secrets?")) return 1;
    xsynapse::sync::push(vault);
    context.output << "pushed\n";
    return OK;
}

static void pull(xsynapse::cli::Context& context, const xsynapse::vault::Vault& vault)
{
    const xsynapse::sync::Pulled done = xsynapse::sync::pull(vault);

    context.output << (done.updated ? "pulled" : done.conflicts.empty() ? "already up to date" : "not merged yet") << '\n';
    list_lines(context.output, "kept twice, to settle by hand", done.merged);
    list_lines(context.output, "conflicts (xsynapse sync resolve <path> ours|theirs)", done.conflicts);
    list_lines(context.output, "notes", done.notes);
}

static void resolve(xsynapse::cli::Context& context, const xsynapse::vault::Vault& vault)
{
    const std::string& file = xsynapse::cli::target(context, 1, "path");
    const std::string& side = xsynapse::cli::target(context, 2, "ours or theirs");

    if (side != "ours" && side != "theirs") invalid("ours or theirs");
    const std::vector<std::string> said = xsynapse::sync::resolve(vault, file, side == "ours");
    context.output << "settled: " << file << '\n';
    list_lines(context.output, "notes", said);
}

int xsynapse::cli::sync_command(xsynapse::cli::Context& context)
{
    const xsynapse::vault::Library library(context.places);
    const std::string action = context.arguments.targets.empty() ? "status" : context.arguments.targets.front();

    xsynapse::cli::require(xsynapse::cli::actor_of(context), xsynapse::access::Level::Admin);
    const xsynapse::vault::Vault vault = library.open(context.arguments.vault);
    if (action == "status") {
        show_state(context, vault);
    } else if (action == "init") {
        const bool grouped = context.arguments.targets.size() > 1;
        xsynapse::sync::init(vault, grouped ? folder_of_word(context, 1, "folder") : std::filesystem::path{});
        context.output << "repository made, nothing published (xsynapse sync remote <url>)\n";
    } else if (action == "remote") {
        xsynapse::sync::set_remote(vault, xsynapse::cli::target(context, 1, "url"));
    } else if (action == "commit") {
        const std::optional<std::string> message = xsynapse::sync::commit(vault);
        context.output << (message ? "committed: " + *message : std::string("nothing to commit")) << '\n';
    } else if (action == "pull") {
        pull(context, vault);
    } else if (action == "push") {
        return push(context, vault);
    } else if (action == "resolve") {
        resolve(context, vault);
    } else if (action == "ignore") {
        xsynapse::sync::ignore(vault, xsynapse::cli::target(context, 1, "folder"));
    } else if (action == "annex") {
        xsynapse::sync::annex(vault, xsynapse::cli::target(context, 1, "folder"),
            context.arguments.targets.size() > 2 ? context.arguments.targets[2] : "");
    } else {
        invalid("sync: status, init, remote, commit, pull, push, resolve, ignore or annex");
    }
    return OK;
}

static bool name_taken(const std::vector<xsynapse::vault::Entry>& entries, std::string_view name)
{
    return std::ranges::any_of(entries, [&](const xsynapse::vault::Entry& entry) {
        return xsynapse::note::slug(entry.name) == xsynapse::note::slug(name);
    });
}

// The name the user keeps for a vault found, "": left out
static std::string name_for(xsynapse::cli::Context& context, const xsynapse::vault::Library& library, const std::filesystem::path& root)
{
    const std::string wanted = xsynapse::vault::Vault(root, context.places).name();
    const std::vector<xsynapse::vault::Entry> entries = library.entries();
    std::string name = wanted;
    std::string answer;

    for (unsigned i = 2; name_taken(entries, name); ++i)
        name = wanted + "-" + std::to_string(i);
    if (context.arguments.yes) return name;
    context.output << "register " << xsynapse::vault::utf8(root) << " as '" << name << "'? [Y/n/other name] " << std::flush;
    if (!std::getline(context.input, answer) || answer == "n" || answer == "N") return "";
    return answer.empty() || answer == "y" || answer == "Y" ? name : answer;
}

void xsynapse::cli::clone_vaults(xsynapse::cli::Context& context, const xsynapse::vault::Library& library)
{
    const std::string& url = xsynapse::cli::target(context, 1, "url");
    const std::filesystem::path folder = folder_of_word(context, 2, "folder");

    xsynapse::sync::clone(url, folder);
    const std::vector<std::filesystem::path> roots = xsynapse::sync::vaults_under(folder);
    if (roots.empty()) context.output << "cloned, no vault in it: " << xsynapse::vault::utf8(folder) << '\n';
    for (const std::filesystem::path& root: roots) {
        // Nobody to ask: said, not done
        if (!context.interactive && !context.arguments.yes) {
            context.output << "found: " << xsynapse::vault::utf8(root) << " (xsynapse vault add <name> <folder>)\n";
            continue;
        }
        const std::string name = name_for(context, library, root);
        if (name.empty()) continue;
        library.add(name, root);
        context.output << "vault " << name << ": " << xsynapse::vault::utf8(root) << '\n';
    }
}
