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
##  @file vault_commands.cpp

File Description:
##  Vaults, history, trash, and what moves or removes notes
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/edit/operations.hpp"
#include "xsynapse/core/meaning/meaning.hpp"
#include "xsynapse/core/note/dates.hpp"
#include "xsynapse/ui/cli/commands.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <optional>
#include <limits>

static void invalid(const std::string& reason)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, reason);
}

// The note named by the first word, with the right asked on its folder
static xsynapse::edit::Found found_note(xsynapse::cli::Context& context, xsynapse::agent::Service& service,
    const std::size_t index, const xsynapse::access::Level needed)
{
    service.sync();
    const xsynapse::edit::Found found = xsynapse::edit::locate(service.indexes(),
        xsynapse::cli::target(context, index, "note"), context.arguments.vault);

    xsynapse::cli::require(xsynapse::cli::actor_of(context), needed, found.index->vault().name(),
        xsynapse::agent::folder_of(found.path));
    return found;
}

static void list_vaults_json(xsynapse::cli::Context& context, const xsynapse::vault::Library& library)
{
    const std::string preferred = library.defaultName();
    nlohmann::json vaults = nlohmann::json::array();

    for (const xsynapse::vault::Entry& entry: library.entries()) {
        vaults.push_back({{"name", entry.name}, {"path", xsynapse::vault::utf8(entry.root)},
            {"default", entry.name == preferred}, {"missing", !xsynapse::vault::is_vault(entry.root)}});
    }
    context.output << nlohmann::json({{"vaults", vaults}}).dump(2) << '\n';
}

static void list_vaults(xsynapse::cli::Context& context, const xsynapse::vault::Library& library)
{
    const std::string preferred = library.defaultName();

    for (const xsynapse::vault::Entry& entry: library.entries()) {
        context.output << entry.name << "  " << xsynapse::vault::utf8(entry.root);
        if (entry.name == preferred) context.output << "  (default)";
        if (!xsynapse::vault::is_vault(entry.root)) context.output << "  (missing)";
        context.output << '\n';
    }
    if (library.entries().empty()) context.output << "no vault yet: xsynapse vault add <name> <folder>\n";
}

static void set_vault(xsynapse::cli::Context& context, const xsynapse::vault::Library& library)
{
    xsynapse::vault::Vault vault = library.open(xsynapse::cli::target(context, 1, "vault"));
    xsynapse::vault::VaultConfig config = vault.config();
    const std::string& key = xsynapse::cli::target(context, 2, "key (storage, conflicts, auto_commit, idle)");
    const std::string& value = xsynapse::cli::target(context, 3, "value");

    if (key == "storage") {
        const std::optional<xsynapse::vault::Storage> storage = xsynapse::vault::storage_from(value);
        if (!storage) invalid("storage is files or packed");
        config.storage = *storage;
    } else if (key == "conflicts") {
        const std::optional<xsynapse::vault::Conflicts> conflicts = xsynapse::vault::conflicts_from(value);
        if (!conflicts) invalid("conflicts is merge, newest or ask");
        config.conflicts = *conflicts;
    } else if (key == "auto_commit") {
        if (value != "true" && value != "false") invalid("auto_commit is true or false");
        config.autoCommit = value == "true";
    } else if (key == "idle") {
        if (value.empty() || value.size() > 5 || value.find_first_not_of("0123456789") != std::string::npos) invalid("idle is a number of seconds");
        config.idle = static_cast<unsigned>(std::stoul(value));
    } else {
        invalid("unknown key of a vault: " + key);
    }
    vault.setConfig(config);
}

static void add_vault(xsynapse::cli::Context& context, const xsynapse::vault::Library& library)
{
    const std::string& name = xsynapse::cli::target(context, 1, "name");
    const std::filesystem::path root = std::filesystem::absolute(
        xsynapse::vault::from_utf8(xsynapse::cli::target(context, 2, "folder"))).lexically_normal();
    const std::string& storage = context.arguments.storage;

    if (!storage.empty() && !xsynapse::vault::storage_from(storage)) invalid("storage is files or packed");
    library.add(name, root);
    if (!storage.empty()) {
        xsynapse::vault::Vault vault = library.open(name);
        xsynapse::vault::VaultConfig config = vault.config();
        config.storage = *xsynapse::vault::storage_from(storage);
        vault.setConfig(config);
    }
    context.output << "vault " << name << ": " << xsynapse::vault::utf8(root) << '\n';
}

int xsynapse::cli::vault_command(xsynapse::cli::Context& context)
{
    const xsynapse::vault::Library library(context.places);
    const std::string action = context.arguments.targets.empty() ? "list" : context.arguments.targets.front();

    xsynapse::cli::require(xsynapse::cli::actor_of(context), xsynapse::access::Level::Admin);
    if (action == "list" && context.arguments.common.json) list_vaults_json(context, library);
    else if (action == "list") list_vaults(context, library);
    else if (action == "add" || action == "create") add_vault(context, library);
    else if (action == "default") library.setDefault(xsynapse::cli::target(context, 1, "name"));
    else if (action == "forget") library.forget(xsynapse::cli::target(context, 1, "name"));
    else if (action == "set") set_vault(context, library);
    else if (action == "clone") xsynapse::cli::clone_vaults(context, library);
    else invalid("vault: list, add, default, forget, set or clone");
    return OK;
}

int xsynapse::cli::history_command(xsynapse::cli::Context& context)
{
    xsynapse::agent::Service service{xsynapse::vault::Library(context.places)};
    const bool restore = context.arguments.targets.size() > 1 && context.arguments.targets[1] == "restore";
    const xsynapse::edit::Found found = found_note(context, service, 0,
        restore ? xsynapse::access::Level::Edit : xsynapse::access::Level::Read);
    const xsynapse::vault::Vault& vault = found.index->vault();

    if (restore) {
        xsynapse::edit::restore_version(*found.index, found.path, xsynapse::cli::target(context, 2, "version"),
            xsynapse::cli::actor_of(context).name);
        context.output << "restored\n";
        return OK;
    }
    const std::vector<xsynapse::vault::Version> versions = vault.archive().versions(vault.load(found.path).id);
    for (const xsynapse::vault::Version& version: versions)
        context.output << version.stamp << "  " << xsynapse::note::stamp_date(version.stamp) << '\n';
    if (versions.empty()) context.output << "no older version\n";
    return OK;
}

// The entry wherever it is, restored or listed
static void list_trash(xsynapse::cli::Context& context, const xsynapse::index::Indexes& indexes)
{
    std::size_t count = 0;

    for (const std::unique_ptr<xsynapse::index::Index>& index: indexes) {
        for (const xsynapse::vault::Trashed& trashed: index->vault().archive().trashed()) {
            context.output << trashed.entry << "  " << index->vault().name() << "  " << trashed.relative << '\n';
            ++count;
        }
    }
    if (count == 0) context.output << "the trash is empty\n";
}

static void restore_entry(xsynapse::cli::Context& context, const xsynapse::index::Indexes& indexes, const std::string& entry)
{
    for (const std::unique_ptr<xsynapse::index::Index>& index: indexes) {
        const std::vector<xsynapse::vault::Trashed> trashed = index->vault().archive().trashed();
        if (std::ranges::none_of(trashed, [&](const xsynapse::vault::Trashed& one) {return one.entry == entry;})) continue;
        const std::string path = xsynapse::edit::restore_trashed(*index, entry);
        context.output << "restored: " << index->vault().name() << "/" << path << '\n';
        return;
    }
    throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "nothing in the trash named " + entry);
}

int xsynapse::cli::trash_command(xsynapse::cli::Context& context)
{
    xsynapse::agent::Service service{xsynapse::vault::Library(context.places)};
    const std::string action = context.arguments.targets.empty() ? "list" : context.arguments.targets.front();

    xsynapse::cli::require(xsynapse::cli::actor_of(context), xsynapse::access::Level::Admin);
    service.sync();
    if (action == "list") {
        list_trash(context, service.indexes());
    } else if (action == "restore") {
        restore_entry(context, service.indexes(), xsynapse::cli::target(context, 1, "entry"));
    } else if (action == "empty") {
        if (!xsynapse::cli::confirm(context, "Remove every note of the trash for good?")) return 1;
        std::size_t removed = 0;
        for (const std::unique_ptr<xsynapse::index::Index>& index: service.indexes())
            removed += index->vault().archive().empty();
        context.output << "removed for good: " << removed << '\n';
    } else {
        invalid("trash: list, restore or empty");
    }
    return OK;
}

int xsynapse::cli::delete_command(xsynapse::cli::Context& context)
{
    xsynapse::agent::Service service{xsynapse::vault::Library(context.places)};
    const xsynapse::edit::Found found = found_note(context, service, 0, xsynapse::access::Level::Admin);

    xsynapse::edit::delete_note(*found.index, found.path);
    context.output << "in the trash: " << found.path << " (xsynapse trash list)\n";
    return OK;
}

int xsynapse::cli::rename_command(xsynapse::cli::Context& context)
{
    xsynapse::agent::Service service{xsynapse::vault::Library(context.places)};
    const xsynapse::edit::Found found = found_note(context, service, 0, xsynapse::access::Level::Admin);
    const std::string title = xsynapse::cli::joined(context.arguments.targets, 1, ' ');

    (void)xsynapse::cli::target(context, 1, "title");
    context.output << "renamed: " << xsynapse::edit::rename_note(*found.index, found.path, title,
        xsynapse::cli::actor_of(context).name) << '\n';
    return OK;
}

int xsynapse::cli::move_command(xsynapse::cli::Context& context)
{
    xsynapse::agent::Service service{xsynapse::vault::Library(context.places)};
    const xsynapse::edit::Found found = found_note(context, service, 0, xsynapse::access::Level::Admin);

    context.output << "moved: " << xsynapse::edit::move_note(*found.index, found.path,
        xsynapse::cli::target(context, 1, "folder")) << '\n';
    return OK;
}

int xsynapse::cli::index_command(xsynapse::cli::Context& context)
{
    const xsynapse::vault::Library library(context.places);
    const bool rebuild = !context.arguments.targets.empty() && context.arguments.targets.front() == "rebuild";

    if (!rebuild && !context.arguments.targets.empty()) invalid("index, or index rebuild");
    xsynapse::cli::require(xsynapse::cli::actor_of(context), xsynapse::access::Level::Admin);
    const std::shared_ptr<xsynapse::meaning::IEmbedder> embedder = xsynapse::meaning::embedder_of(
        xsynapse::settings::load_settings(context.places.config).vectors, context.places.cache);
    for (const xsynapse::vault::Vault& vault: library.openAll()) {
        if (!context.arguments.vault.empty() && vault.name() != context.arguments.vault) continue;
        xsynapse::index::Index index(vault);
        const xsynapse::index::Refresh done = rebuild ? index.rebuild() : index.refresh();
        context.output << vault.name() << ": " << done.changed << " read, " << done.removed << " removed\n";
        for (const xsynapse::index::Broken& broken: done.broken)
            context.output << "  unreadable " << broken.path << ": " << broken.error << '\n';
        if (embedder) context.output << "  vectors made: " << xsynapse::meaning::fill(index, *embedder, std::numeric_limits<std::size_t>::max()) << '\n';
    }
    return OK;
}
