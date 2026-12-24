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
##  @file api.hpp

File Description:
##  The routes of the page under /api/
\**************************************************************/

#ifndef API_H
    #define API_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "Gate.hpp"                  // xsynapse::web::Visitor, Gate
    #include "Site.hpp"                  // xsynapse::web::Site
    #include <x/app/settings/access.hpp> // x::app::Value
    #include <x/net/http/Response.hpp>   // x::net::Response
    #include <x/net/http/Request.hpp>    // x::net::Request
    #include <string_view>               // std::string_view
    #include <optional>                  // std::optional
    #include <string>                    // std::string

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::web { // namespace start

// What a route works on, the site locked
struct Call {
    xsynapse::web::Gate& gate;
    xsynapse::agent::Service& service;
    const xsynapse::web::Visitor& visitor;
    const x::net::Request& request;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// Errors are answered: 403 not allowed, 404 unknown, 409 changed meanwhile, 400 refused
_nodiscard x::net::Response api_answer(xsynapse::web::Site& site, xsynapse::web::Gate& gate,
    const xsynapse::web::Visitor& visitor, const x::net::Request& request);

// nullopt: no such route
_nodiscard std::optional<x::app::Value> read_route(const xsynapse::web::Call& call);
_nodiscard std::optional<x::app::Value> write_route(const xsynapse::web::Call& call, const x::app::Value& body);

/* shared by the routes */
// Throws UnknownId
_nodiscard xsynapse::index::Index& index_named(const xsynapse::web::Call& call, std::string_view vault);
// The note is there and the visitor may. Throws UnauthorizedCall, UnknownId
void require_note(const xsynapse::web::Call& call, const xsynapse::index::Index& index, std::string_view path,
    const xsynapse::access::Level needed);
// Throws UnauthorizedCall. Without a vault the level alone decides
void require_level(const xsynapse::web::Call& call, const xsynapse::access::Level needed,
    std::string_view vault = "", std::string_view folder = "");

_nodiscard x::net::Response failure(const int status, std::string_view message);

} // namespace end

#endif /* API_H */
