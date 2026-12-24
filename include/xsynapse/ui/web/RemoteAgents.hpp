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
##  @file RemoteAgents.hpp

File Description:
##  MCP over HTTPS: each remote agent with its own key, rights and memory of what it was given
\**************************************************************/

#ifndef REMOTEAGENTS_H
    #define REMOTEAGENTS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../../core/access/rights.hpp" // xsynapse::access::Way
    #include "../../core/mcp/tools.hpp"     // xsynapse::mcp::Client
    #include "Site.hpp"                     // xsynapse::web::Site
    #include <x/net/http/Response.hpp>      // x::net::Response
    #include <x/net/http/Request.hpp>       // x::net::Request
    #include <x/mcp/Registry.hpp>           // x::mcp::Registry
    #include <x/mcp/Server.hpp>             // x::mcp::Server
    #include <string>                       // std::string
    #include <memory>                       // std::unique_ptr
    #include <map>                          // std::map

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::web { // namespace start

// The MCP server of one key: kept, so a section already given is not given again
struct Remote {
    xsynapse::mcp::Client client;
    x::mcp::Registry registry{};
    x::mcp::Server server;

    Remote(xsynapse::agent::Service& service, const xsynapse::agent::Actor& actor);
};

    //----------------------------------------------------------------//
    /* CLASS */

class RemoteAgents {
    private:
        xsynapse::web::Site& _site;
        xsynapse::access::Way _way;
        std::map<std::string, std::unique_ptr<xsynapse::web::Remote>> _remotes; // by key name

    public:

        // ---------- Pre-Function -------- //

        // 401 without a known key. The ceiling of the way applies over the rights of the key
        _nodiscard x::net::Response answer(const x::net::Request& request);

        // ---------- Constructor --------- //

        RemoteAgents(xsynapse::web::Site& site, const xsynapse::access::Way way): _site{site}, _way{way} { /* Nothing */ };
};

} // namespace end

#endif /* REMOTEAGENTS_H */
