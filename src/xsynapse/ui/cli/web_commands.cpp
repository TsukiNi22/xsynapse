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
##  @file web_commands.cpp

File Description:
##  serve, share and device: the web server and who may use it
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/settings/Settings.hpp"
#include "xsynapse/core/access/rights.hpp"
#include "xsynapse/ui/cli/commands.hpp"
#include "xsynapse/ui/web/serve.hpp"
#include "xsynapse/ui/web/Site.hpp"
#include <x/security/pairing/DeviceRegistry.hpp>
#include <iostream>

static constexpr std::string_view DEFAULT_DEVICE_LEVEL = "edit";

static void refuse(const std::string& why)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, why);
}

// Who serves or grants rights has every right
static void require_owner(const xsynapse::cli::Context& context)
{
    xsynapse::cli::require(xsynapse::cli::actor_of(context), xsynapse::access::Level::Admin);
}

static xsynapse::access::Level level_of(const std::string& name)
{
    const std::optional<xsynapse::access::Level> level = xsynapse::access::level_from(name);

    if (!level) refuse("unknown level: " + name + " (none, read, add, edit, admin)");
    return *level;
}

// --in "vault" or "vault/folder"
static xsynapse::access::Grant grant_of(const xsynapse::cli::Context& context, const std::string& level)
{
    xsynapse::access::Grant grant = {level_of(level), {}, {}};
    const std::string& in = context.arguments.in;
    const std::size_t slash = in.find('/');

    if (in.empty()) return grant;
    grant.vaults.push_back(in.substr(0, slash));
    if (slash != std::string::npos) grant.folders.push_back(in.substr(slash + 1));
    return grant;
}

static std::string scope_of(const xsynapse::access::Grant& grant)
{
    std::string scope = grant.vaults.empty() ? "every vault" : xsynapse::cli::joined(grant.vaults, 0, ',');

    if (!grant.folders.empty()) scope += " in " + xsynapse::cli::joined(grant.folders, 0, ',');
    return std::string(xsynapse::access::level_name(grant.level)) + ", " + scope;
}

static int serve(xsynapse::cli::Context& context, const xsynapse::web::ServeOptions& options)
{
    xsynapse::web::Site site(context.places);

    xsynapse::cli::use_vectors(context, site.service(), std::cerr);
    return xsynapse::web::serve(site, options, context.output);
}

int xsynapse::cli::serve_command(xsynapse::cli::Context& context)
{
    require_owner(context);
    return serve(context, {.port = context.arguments.port, .way = std::nullopt, .publicHost = ""});
}

int xsynapse::cli::share_command(xsynapse::cli::Context& context)
{
    const std::string& name = xsynapse::cli::target(context, 0, "way");
    const std::optional<x::net::Exposing> way = x::net::exposing_from(name);
    const std::vector<std::string>& targets = context.arguments.targets;

    require_owner(context);
    if (!way) refuse("unknown way: " + name + " (lan, tailscale, upnp, bore, cloudflared, ngrok, manual)");

    const std::uint16_t port = context.arguments.port != 0 ? context.arguments.port
        : xsynapse::settings::load_settings(context.places.config).port;
    return serve(context, {.port = port, .way = way, .publicHost = targets.size() > 1 ? targets[1] : ""});
}

static void list_devices(xsynapse::cli::Context& context, const x::security::DeviceRegistry& registry,
    const xsynapse::access::Rights& rights)
{
    for (const x::security::Device& device: registry.devices())
        context.output << "device " << device.id << "  " << device.name << "  "
            << scope_of(rights.device(device.id, xsynapse::access::Way::Local)) << '\n';
    for (const xsynapse::access::Key& key: rights.keys())
        context.output << "key    " << key.name << "  " << scope_of(key.grant) << '\n';
    for (const xsynapse::access::Way way: {xsynapse::access::Way::Local, xsynapse::access::Way::Lan,
        xsynapse::access::Way::Tailscale, xsynapse::access::Way::Upnp, xsynapse::access::Way::Bore,
        xsynapse::access::Way::Cloudflared, xsynapse::access::Way::Ngrok, xsynapse::access::Way::Manual})
        context.output << "way    " << xsynapse::access::way_name(way) << "  at most "
            << xsynapse::access::level_name(rights.ceiling(way)) << '\n';
}

// The id of the device of this id or name, "": none
static std::string device_of(const x::security::DeviceRegistry& registry, const std::string& wanted)
{
    for (const x::security::Device& device: registry.devices())
        if (device.id == wanted || device.name == wanted) return device.id;
    return "";
}

int xsynapse::cli::device_command(xsynapse::cli::Context& context)
{
    const std::vector<std::string>& targets = context.arguments.targets;
    const std::string action = targets.empty() ? "list" : targets.front();
    x::security::DeviceRegistry registry(context.places.data / "pairing");
    xsynapse::access::Rights rights(context.places.config);

    require_owner(context);
    registry.load();
    rights.load();
    if (action == "list") {
        list_devices(context, registry, rights);
        return OK;
    }

    const std::string& name = xsynapse::cli::target(context, 1, action == "ceiling" ? "way" : "name");
    if (action == "add") {
        const std::string level = targets.size() > 2 ? targets[2] : std::string(DEFAULT_DEVICE_LEVEL);
        const std::string secret = rights.addKey(name, grant_of(context, level));
        rights.save();
        context.output << "key of " << name << ", shown this once:\n" << secret
            << "\nMCP over HTTPS: POST https://<address>/mcp, header \"Authorization: Bearer <key>\"\n";
        return OK;
    }
    if (action == "revoke") {
        const std::string id = device_of(registry, name);
        if (!id.empty()) {
            registry.remove(id);
            rights.removeDevice(id);
        } else if (!rights.removeKey(name)) {
            refuse("no device and no key named " + name);
        }
        rights.save();
        context.output << "revoked " << name << '\n';
        return OK;
    }
    if (action == "rights") {
        const xsynapse::access::Grant grant = grant_of(context, xsynapse::cli::target(context, 2, "level"));
        const std::string id = device_of(registry, name);
        if (!id.empty()) rights.setDevice(id, grant);
        else if (!rights.setKey(name, grant)) refuse("no device and no key named " + name);
        rights.save();
        context.output << name << ": " << scope_of(grant) << '\n';
        return OK;
    }
    if (action == "ceiling") {
        const std::optional<xsynapse::access::Way> way = xsynapse::access::way_from(name);
        if (!way) refuse("unknown way: " + name);
        const xsynapse::access::Level level = level_of(xsynapse::cli::target(context, 2, "level"));
        rights.setCeiling(*way, level);
        rights.save();
        context.output << name << ": at most " << xsynapse::access::level_name(level) << '\n';
        return OK;
    }
    refuse("unknown action: " + action + " (list, add, revoke, rights, ceiling)");
    return KO;
}
