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
##  @file rights_commands.cpp

File Description:
##  rights: what the agents of this computer may do on each vault
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/access/rights.hpp"
#include "xsynapse/core/vault/places.hpp"
#include "xsynapse/ui/cli/commands.hpp"
#include "xsynapse/core/note/Note.hpp"
#include <x/app/settings/access.hpp>
#include <filesystem>

static std::string folders_of(const xsynapse::access::Share& share)
{
    if (share.level == xsynapse::access::Level::None) return "no folder";
    if (share.folders.empty()) return "every folder";
    return xsynapse::cli::joined(share.folders, 0, ',');
}

// What holds now: the grant under the ceiling of this computer
static void list_json(xsynapse::cli::Context& context, const xsynapse::access::Rights& rights)
{
    const xsynapse::access::Level ceiling = rights.ceiling(xsynapse::access::Way::Local);
    const xsynapse::access::Grant grant = xsynapse::access::lower(rights.agent(), ceiling);
    x::app::Value vaults = x::app::Value::array();

    for (const xsynapse::vault::Entry& entry: xsynapse::vault::Library(context.places).entries()) {
        const xsynapse::access::Share share = xsynapse::access::share_of(grant, entry.name);
        vaults.push_back({
            {"name", entry.name},
            {"level", std::string(xsynapse::access::level_name(share.level))},
            {"folders", share.folders},
            {"own", grant.perVault.contains(xsynapse::note::slug(entry.name))},
        });
    }
    const x::app::Value value = {
        {"ceiling", std::string(xsynapse::access::level_name(ceiling))},
        {"default", {
            {"level", std::string(xsynapse::access::level_name(grant.level))},
            {"vaults", grant.vaults},
            {"folders", grant.folders},
        }},
        {"vaults", vaults},
    };
    context.output << value.dump(2) << '\n';
}

static void list_rights(xsynapse::cli::Context& context, const xsynapse::access::Rights& rights)
{
    const xsynapse::access::Grant grant = xsynapse::access::lower(rights.agent(), rights.ceiling(xsynapse::access::Way::Local));

    context.output << "default  " << xsynapse::access::level_name(grant.level) << "  "
        << (grant.vaults.empty() ? "every vault" : xsynapse::cli::joined(grant.vaults, 0, ',')) << '\n';
    for (const xsynapse::vault::Entry& entry: xsynapse::vault::Library(context.places).entries()) {
        const xsynapse::access::Share share = xsynapse::access::share_of(grant, entry.name);
        context.output << entry.name << "  " << xsynapse::access::level_name(share.level) << "  " << folders_of(share)
            << (grant.perVault.contains(xsynapse::note::slug(entry.name)) ? "  (set)" : "") << '\n';
    }
}

// rights grant <vault> <level> [folder]...
static int grant_vault(xsynapse::cli::Context& context, xsynapse::access::Rights& rights)
{
    const xsynapse::vault::Vault vault = xsynapse::vault::Library(context.places).open(
        xsynapse::cli::target(context, 1, "vault"));
    xsynapse::access::Share share{.level = xsynapse::cli::level_named(xsynapse::cli::target(context, 2, "level")), .folders = {}};

    for (std::size_t i = 3; i < context.arguments.targets.size(); ++i) {
        const std::string folder = xsynapse::vault::safe_folder(context.arguments.targets[i]);
        if (!folder.empty()) share.folders.push_back(folder);
    }
    if (share.level == xsynapse::access::Level::Admin && !xsynapse::cli::confirm(context,
        "agents may then delete, rename, move and push in " + vault.name()))
        return 1;
    rights.setAgentShare(vault.name(), share);
    rights.save();
    context.output << vault.name() << "  " << xsynapse::access::level_name(share.level) << "  " << folders_of(share) << '\n';
    // A folder may be shared before its first note: said, a typing mistake shares nothing
    for (const std::string& folder: share.folders)
        if (!std::filesystem::is_directory(vault.root() / folder)) context.output << "! no folder yet: " << folder << '\n';
    return OK;
}

// rights default <level>
static int set_default(xsynapse::cli::Context& context, xsynapse::access::Rights& rights)
{
    xsynapse::access::Grant grant = rights.agent();

    grant.level = xsynapse::cli::level_named(xsynapse::cli::target(context, 1, "level"));
    if (grant.level == xsynapse::access::Level::Admin
        && !xsynapse::cli::confirm(context, "agents may then delete, rename, move and push"))
        return 1;
    rights.setAgent(grant);
    rights.save();
    context.output << "default  " << xsynapse::access::level_name(grant.level) << '\n';
    return OK;
}

int xsynapse::cli::rights_command(xsynapse::cli::Context& context)
{
    const std::vector<std::string>& targets = context.arguments.targets;
    const std::string action = targets.empty() ? "list" : targets.front();
    xsynapse::access::Rights rights(context.places.config);

    // An agent never changes what it may do without holding every right
    xsynapse::cli::require(xsynapse::cli::actor_of(context), xsynapse::access::Level::Admin);
    rights.load();
    if (action == "list") {
        if (context.arguments.common.json) list_json(context, rights);
        else list_rights(context, rights);
        return OK;
    }
    if (action == "grant") return grant_vault(context, rights);
    if (action == "default") return set_default(context, rights);
    if (action == "revoke") {
        const std::string vault = xsynapse::vault::Library(context.places).open(
            xsynapse::cli::target(context, 1, "vault")).name();
        rights.setAgentShare(vault, {});
        rights.save();
        context.output << vault << "  none\n";
        return OK;
    }
    if (action == "reset") {
        // Not opened: a forgotten vault can still be reset
        const std::string& vault = xsynapse::cli::target(context, 1, "vault");
        if (!rights.resetAgentShare(vault)) {
            context.output << vault << " follows the default already\n";
            return 1;
        }
        rights.save();
        context.output << vault << "  default\n";
        return OK;
    }
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
        "rights " + action + ": list, grant, revoke, reset or default");
}
