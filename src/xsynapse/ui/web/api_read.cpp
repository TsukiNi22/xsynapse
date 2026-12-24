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
##  @file api_read.cpp

File Description:
##  The routes that only look: tree, notes, search, graph, history, trash, devices
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/edit/operations.hpp"
#include "xsynapse/ui/web/payload.hpp"
#include "xsynapse/ui/web/api.hpp"
#include <x/app/paths/files.hpp>
#include <algorithm>
#include <charconv>
#include <optional>
#include <utility>
#include <array>

static std::string parameter(const xsynapse::web::Call& call, std::string_view name)
{
    return call.request.parameter(name).value_or("");
}

static unsigned number(const xsynapse::web::Call& call, std::string_view name, const unsigned fallback,
    const unsigned least, const unsigned most)
{
    const std::string text = parameter(call, name);
    unsigned value = fallback;

    (void)std::from_chars(text.data(), text.data() + text.size(), value);
    return std::clamp(value, least, most);
}

static x::app::Value state(const xsynapse::web::Call& call)
{
    x::app::Value value = xsynapse::web::tree_value(call.service.indexes(), call.visitor.actor);

    value["me"] = {
        {"name", call.visitor.actor.name},
        {"level", std::string(xsynapse::access::level_name(xsynapse::access::lowest_level(call.visitor.actor.grant)))},
        {"local", call.visitor.device.empty()},
    };
    return value;
}

static x::app::Value one_note(const xsynapse::web::Call& call)
{
    const xsynapse::index::Index& index = xsynapse::web::index_named(call, parameter(call, "vault"));
    const std::string path = parameter(call, "path");

    xsynapse::web::require_note(call, index, path, xsynapse::access::Level::Read);
    return xsynapse::web::note_value(index, path, call.visitor.actor);
}

// Where a [[link]] of a note leads
static x::app::Value open_link(const xsynapse::web::Call& call)
{
    const std::string target = parameter(call, "target");
    const std::size_t dot = target.find_first_of(".#");
    const xsynapse::edit::Found found = xsynapse::edit::locate(call.service.indexes(), target.substr(0, dot),
        parameter(call, "vault"));

    xsynapse::web::require_note(call, *found.index, found.path, xsynapse::access::Level::Read);
    return {{"vault", found.index->vault().name()}, {"path", found.path}};
}

static x::app::Value hits(const xsynapse::web::Call& call)
{
    return xsynapse::web::hits_value(call.service.search(call.visitor.actor, {
        .query = parameter(call, "q"),
        .mode = parameter(call, "mode"),
        .in = parameter(call, "in"),
        .most = number(call, "n", 20, 1, 50),
    }));
}

static x::app::Value drawn(const xsynapse::web::Call& call)
{
    xsynapse::graph::View view;
    const std::string folder = parameter(call, "folder");
    const std::string tag = parameter(call, "tag");

    view.vault = parameter(call, "vault");
    view.text = parameter(call, "text");
    view.center = parameter(call, "center");
    view.depth = number(call, "depth", 1, 1, 5);
    if (!folder.empty()) view.folders.push_back(folder);
    if (!tag.empty()) view.tags.push_back(tag);
    return xsynapse::web::graph_value(call.service.indexes(), view, call.visitor.actor, number(call, "dims", 2, 2, 3));
}

static x::app::Value history(const xsynapse::web::Call& call)
{
    const xsynapse::index::Index& index = xsynapse::web::index_named(call, parameter(call, "vault"));
    const std::string path = parameter(call, "path");
    const std::string stamp = parameter(call, "version");

    xsynapse::web::require_note(call, index, path, xsynapse::access::Level::Read);
    const xsynapse::vault::Archive& archive = index.vault().archive();
    x::app::Value versions = x::app::Value::array();
    for (const xsynapse::vault::Version& version: archive.versions(index.vault().load(path).id)) {
        if (stamp.empty()) versions.push_back(version.stamp);
        else if (version.stamp == stamp) return {{"source", x::app::read_file(version.file, 16 * 1024 * 1024).value_or("")}};
    }
    if (!stamp.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "no such version: " + stamp);
    return {{"versions", versions}};
}

static x::app::Value trash(const xsynapse::web::Call& call)
{
    const xsynapse::index::Index& index = xsynapse::web::index_named(call, parameter(call, "vault"));
    const std::string vault = index.vault().name();
    x::app::Value entries = x::app::Value::array();

    for (const xsynapse::vault::Trashed& entry: index.vault().archive().trashed()) {
        if (!xsynapse::access::allows(call.visitor.actor.grant, xsynapse::access::Level::Admin, vault,
            xsynapse::agent::folder_of(entry.relative))) continue;
        entries.push_back({{"entry", entry.entry}, {"path", entry.relative}});
    }
    return {{"entries", entries}};
}

static x::app::Value devices(const xsynapse::web::Call& call)
{
    x::app::Value list = x::app::Value::array();

    xsynapse::web::require_level(call, xsynapse::access::Level::Admin);
    for (const x::security::Device& device: call.gate.devices())
        list.push_back({{"id", device.id}, {"name", device.name}, {"lastSeen", device.seen}});
    return {{"devices", list}};
}

std::optional<x::app::Value> xsynapse::web::read_route(const xsynapse::web::Call& call)
{
    static constexpr std::array<std::pair<std::string_view, x::app::Value (*)(const xsynapse::web::Call&)>, 8> ROUTES = {{
        {"/api/state", state}, {"/api/note", one_note}, {"/api/open", open_link}, {"/api/search", hits},
        {"/api/graph", drawn}, {"/api/history", history}, {"/api/trash", trash}, {"/api/devices", devices},
    }};

    for (const auto &[path, route]: ROUTES)
        if (call.request.path == path) return route(call);
    return std::nullopt;
}
