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
##  @file pages.cpp

File Description:
##  Pages, ticket and pairing
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/access/rights.hpp"
#include "xsynapse/ui/web/pages.hpp"
#include "xsynapse/ui/web/api.hpp"
#include <x/app/settings/access.hpp>
#include <x/web/assets/serve.hpp>
#include <algorithm>
#include <array>

// What a browser needs to ask for its code
static constexpr std::array<std::string_view, 5> PUBLIC = {"/", "/pair.js", "/x/x.css", "/x/x.js", "/style.css"};

static x::net::Response redirect(const std::string& cookie)
{
    x::net::Response response = x::net::Response::text(303, "");

    response.headers.emplace_back("Set-Cookie", cookie);
    response.headers.emplace_back("Location", "/");
    response.headers.emplace_back("Cache-Control", "no-store");
    return response;
}

x::net::Response xsynapse::web::page_answer(xsynapse::web::Gate& gate, const x::web::Assets& assets,
    const x::net::Request& request)
{
    const bool local = gate.way() == xsynapse::access::Way::Local;
    const std::optional<std::string> ticket = request.parameter("ticket");

    if (!gate.access().hostAllowed(request.header("host"))) return xsynapse::web::failure(403, "unknown host");
    if (local && request.path == "/" && ticket) {
        const std::optional<std::string> session = gate.access().redeem(*ticket);
        if (session) return redirect(gate.access().setCookie(*session));
        return x::net::Response::text(403, "This link was already used: start xsynapse serve again.\n");
    }
    if (gate.visitor(request)) return x::web::respond(assets, request);
    if (local) return x::net::Response::text(403, "Open the link written by xsynapse serve.\n");
    if (std::ranges::find(PUBLIC, request.path) == PUBLIC.end()) return xsynapse::web::failure(403, "not paired");

    x::net::Request page = request;
    if (page.path == "/") page.path = "/pair.html";
    return x::web::respond(assets, page);
}

x::net::Response xsynapse::web::pair_answer(xsynapse::web::Gate& gate, const x::net::Request& request)
{
    // Not yet a visitor: the page it comes from is checked here
    if (!gate.access().hostAllowed(request.header("host")) || !gate.access().originAllowed(request.header("origin")))
        return xsynapse::web::failure(403, "unknown host or page");

    const x::app::Value body = x::app::Value::parse(request.body, nullptr, false);
    if (!body.is_object()) return xsynapse::web::failure(400, "the body is not a JSON object");
    try {
        const std::string secret = gate.pair(x::app::string_member(body, "code"),
            xsynapse::web::device_name(x::app::string_member(body, "name")), request.peer.text());
        x::net::Response response = x::net::Response::json({{"ok", true}});
        response.headers.emplace_back("Set-Cookie", xsynapse::web::device_cookie(secret, true));
        response.headers.emplace_back("Cache-Control", "no-store");
        return response;
    } catch (const utils::exception::IException& error) {
        return xsynapse::web::failure(403, error.info());
    }
}
