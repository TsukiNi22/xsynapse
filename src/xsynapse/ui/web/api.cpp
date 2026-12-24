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
##  @file api.cpp

File Description:
##  Dispatch of the routes, their checks and their errors
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/ui/web/api.hpp"
#include <exception>
#include <optional>
#include <memory>
#include <mutex>

x::net::Response xsynapse::web::failure(const int status, std::string_view message)
{
    x::net::Response response = x::net::Response::json({{"error", std::string(message)}}, status);

    response.headers.emplace_back("Cache-Control", "no-store");
    return response;
}

static int status_of(const utils::exception::InternalCode code)
{
    if (code == utils::exception::InternalCode::UnauthorizedCall) return 403;
    if (code == utils::exception::InternalCode::UnknownId) return 404;
    if (code == utils::exception::InternalCode::Override) return 409;
    if (code == utils::exception::InternalCode::InvalidArgument || code == utils::exception::InternalCode::Parser) return 400;
    return 500;
}

x::net::Response xsynapse::web::api_answer(xsynapse::web::Site& site, xsynapse::web::Gate& gate,
    const xsynapse::web::Visitor& visitor, const x::net::Request& request)
{
    const std::unique_lock<std::mutex> guard = site.lock();
    const xsynapse::web::Call call = {gate, site.service(), visitor, request};

    try {
        std::optional<x::app::Value> answer;
        site.service().sync();
        if (request.method == "POST") {
            const x::app::Value body = x::app::Value::parse(request.body, nullptr, false);
            if (!body.is_object()) return xsynapse::web::failure(400, "the body is not a JSON object");
            answer = xsynapse::web::write_route(call, body);
        } else {
            answer = xsynapse::web::read_route(call);
        }
        if (!answer) return xsynapse::web::failure(404, "no such request");

        x::net::Response response = x::net::Response::json(*answer);
        response.headers.emplace_back("Cache-Control", "no-store");
        return response;
    } catch (const utils::exception::IException& error) {
        return xsynapse::web::failure(status_of(error.getCode()), error.info());
    } catch (const std::exception& error) { // a value of the wrong type, a file gone
        return xsynapse::web::failure(400, error.what());
    }
}

xsynapse::index::Index& xsynapse::web::index_named(const xsynapse::web::Call& call, std::string_view vault)
{
    for (const std::unique_ptr<xsynapse::index::Index>& index: call.service.indexes())
        if (index->vault().name() == vault) return *index;
    throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "no such vault: " + std::string(vault));
}

void xsynapse::web::require_level(const xsynapse::web::Call& call, const xsynapse::access::Level needed,
    std::string_view vault, std::string_view folder)
{
    const xsynapse::access::Grant& grant = call.visitor.actor.grant;
    const bool allowed = vault.empty()
        ? xsynapse::access::lowest_level(grant) >= needed
        : xsynapse::access::allows(grant, needed, vault, folder);

    if (!allowed)
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnauthorizedCall,
            "not allowed: needs the right to " + std::string(xsynapse::access::level_name(needed)));
}

void xsynapse::web::require_note(const xsynapse::web::Call& call, const xsynapse::index::Index& index,
    std::string_view path, const xsynapse::access::Level needed)
{
    // The right first: a hidden note is not told to exist
    xsynapse::web::require_level(call, needed, index.vault().name(), xsynapse::agent::folder_of(path));
    if (!index.note(path))
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "no such note: " + std::string(path));
}
