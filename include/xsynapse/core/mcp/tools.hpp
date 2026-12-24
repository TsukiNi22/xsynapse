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
##  @file tools.hpp

File Description:
##  The five tools of the MCP server, short on purpose: they are sent to every model
\**************************************************************/

#ifndef TOOLS_H
    #define TOOLS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>        // _nodiscard
    #include "../agent/Service.hpp"   // xsynapse::agent::Service, Actor
    #include "../agent/Session.hpp"   // xsynapse::agent::Session
    #include <x/mcp/Registry.hpp>     // x::mcp::Registry, Policy
    #include <x/mcp/Server.hpp>       // x::mcp::ServerInfo
    #include <functional>             // std::function
    #include <mutex>                  // std::mutex

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::mcp { // namespace start

// What one client of the server holds: who it is and what it was given
struct Client {
    xsynapse::agent::Service& service;
    xsynapse::agent::Actor actor;
    xsynapse::agent::Session session{};
    std::mutex lock{}; // one call at a time on the vaults
    std::function<xsynapse::access::Grant(void)> rights{}; // set: what the actor holds now, asked before each call
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// find, read, write, links, list. `client` outlives the registry
void add_tools(x::mcp::Registry& registry, xsynapse::mcp::Client& client);

_nodiscard x::mcp::ServerInfo server_info(void);

// write is not offered to a client that may only read
_nodiscard x::mcp::Policy policy_of(const xsynapse::access::Grant& grant);

} // namespace end

#endif /* TOOLS_H */
