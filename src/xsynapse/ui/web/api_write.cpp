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
##  @file api_write.cpp

File Description:
##  The routes that change: save, new, rename, move, delete, restore, revoke
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/edit/operations.hpp"
#include "xsynapse/core/vault/places.hpp"
#include "xsynapse/ui/web/api.hpp"
#include <optional>
#include <utility>
#include <array>
#include <deque>

static std::string text(const x::app::Value& body, const char* key)
{
    return x::app::string_member(body, key);
}

// The note of the body, the visitor allowed
static std::pair<xsynapse::index::Index&, std::string> note_of(const xsynapse::web::Call& call, const x::app::Value& body,
    const xsynapse::access::Level needed)
{
    xsynapse::index::Index& index = xsynapse::web::index_named(call, text(body, "vault"));
    const std::string path = text(body, "path");

    xsynapse::web::require_note(call, index, path, needed);
    return {index, path};
}

static x::app::Value save(const xsynapse::web::Call& call, const x::app::Value& body)
{
    const auto &[index, path] = note_of(call, body, xsynapse::access::Level::Edit);

    xsynapse::edit::save_source(index, path, text(body, "source"), text(body, "loaded"), call.visitor.actor.name);
    return {{"vault", index.vault().name()}, {"path", path}};
}

// The last notes made, by request: one sent again (its answer lost) makes no second note.
// Read and written under the lock of the site
static std::deque<std::pair<std::string, std::string>> MADE;
static constexpr std::size_t MOST_MADE = 64;

static x::app::Value create(const xsynapse::web::Call& call, const x::app::Value& body)
{
    xsynapse::index::Index& index = xsynapse::web::index_named(call, text(body, "vault"));
    const std::string asked = text(body, "folder");
    const std::string folder = asked.empty() ? "" : xsynapse::vault::safe_folder(asked);

    xsynapse::web::require_level(call, xsynapse::access::Level::Add, index.vault().name(), folder);
    const std::string request = text(body, "request");
    const std::string key = call.visitor.actor.name + '\n' + index.vault().name() + '\n' + folder + '\n'
        + text(body, "title") + '\n' + request;

    for (const auto &[known, made]: MADE)
        if (!request.empty() && known == key && index.note(made))
            return {{"vault", index.vault().name()}, {"path", made}};
    const std::string path = xsynapse::edit::create_note(call.service.indexes(), index, text(body, "title"),
        folder, call.visitor.actor.name);
    MADE.emplace_back(key, path);
    if (MADE.size() > MOST_MADE) MADE.pop_front();
    return {{"vault", index.vault().name()}, {"path", path}};
}

static x::app::Value rename(const xsynapse::web::Call& call, const x::app::Value& body)
{
    const auto &[index, path] = note_of(call, body, xsynapse::access::Level::Admin);
    const std::string place = xsynapse::edit::rename_note(index, path, text(body, "title"), call.visitor.actor.name);

    return {{"vault", index.vault().name()}, {"path", place}};
}

static x::app::Value move(const xsynapse::web::Call& call, const x::app::Value& body)
{
    const auto &[index, path] = note_of(call, body, xsynapse::access::Level::Admin);
    const std::string asked = text(body, "folder");
    const std::string folder = asked.empty() || asked == "/" ? "" : xsynapse::vault::safe_folder(asked);

    xsynapse::web::require_level(call, xsynapse::access::Level::Admin, index.vault().name(), folder);
    const std::string place = xsynapse::edit::move_note(index, path, folder);
    return {{"vault", index.vault().name()}, {"path", place}};
}

static x::app::Value remove(const xsynapse::web::Call& call, const x::app::Value& body)
{
    const auto &[index, path] = note_of(call, body, xsynapse::access::Level::Admin);

    xsynapse::edit::delete_note(index, path);
    return {{"ok", true}};
}

static x::app::Value restore(const xsynapse::web::Call& call, const x::app::Value& body)
{
    const auto &[index, path] = note_of(call, body, xsynapse::access::Level::Edit);

    xsynapse::edit::restore_version(index, path, text(body, "version"), call.visitor.actor.name);
    return {{"vault", index.vault().name()}, {"path", path}};
}

static x::app::Value untrash(const xsynapse::web::Call& call, const x::app::Value& body)
{
    xsynapse::index::Index& index = xsynapse::web::index_named(call, text(body, "vault"));
    const xsynapse::vault::Trashed entry = index.vault().archive().trashed(text(body, "entry"));

    xsynapse::web::require_level(call, xsynapse::access::Level::Admin, index.vault().name(),
        xsynapse::agent::folder_of(entry.relative));
    const std::string path = xsynapse::edit::restore_trashed(index, entry.entry);
    return {{"vault", index.vault().name()}, {"path", path}};
}

static x::app::Value revoke(const xsynapse::web::Call& call, const x::app::Value& body)
{
    xsynapse::web::require_level(call, xsynapse::access::Level::Admin);
    call.gate.revoke(text(body, "id"));
    return {{"ok", true}};
}

std::optional<x::app::Value> xsynapse::web::write_route(const xsynapse::web::Call& call, const x::app::Value& body)
{
    using Route = x::app::Value (*)(const xsynapse::web::Call&, const x::app::Value&);
    static constexpr std::array<std::pair<std::string_view, Route>, 8> ROUTES = {{
        {"/api/save", save}, {"/api/new", create}, {"/api/rename", rename}, {"/api/move", move},
        {"/api/delete", remove}, {"/api/restore", restore}, {"/api/untrash", untrash}, {"/api/revoke", revoke},
    }};

    for (const auto &[path, route]: ROUTES)
        if (call.request.path == path) return route(call, body);
    return std::nullopt;
}
