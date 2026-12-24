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
##  @file RemoteAgents.cpp

File Description:
##  The key of a request found, its MCP server answers
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/ui/web/RemoteAgents.hpp"
#include "xsynapse/ui/web/api.hpp"
#include <x/mcp/http.hpp>
#include <mutex>

xsynapse::web::Remote::Remote(xsynapse::agent::Service& service, const xsynapse::agent::Actor& actor)
: client{.service = service, .actor = actor}, server{xsynapse::mcp::server_info(), this->registry}
{
    xsynapse::mcp::add_tools(this->registry, this->client);
}

x::net::Response xsynapse::web::RemoteAgents::answer(const x::net::Request& request)
{
    static constexpr std::string_view SCHEME = "Bearer ";
    const std::string_view header = request.header("authorization");

    if (!header.starts_with(SCHEME)) return xsynapse::web::failure(401, "a key is needed");

    const std::string secret(header.substr(SCHEME.size()));
    const std::unique_lock<std::mutex> guard = this->_site.lock();
    try {
        // Read again: a key may be added or removed while serving
        xsynapse::access::Rights rights(this->_site.places().config);
        rights.load();
        const xsynapse::access::Key* key = rights.findKey(secret);
        if (key == nullptr) return xsynapse::web::failure(401, "unknown key");

        const xsynapse::access::Grant grant = xsynapse::access::lower(key->grant, rights.ceiling(this->_way));
        std::unique_ptr<xsynapse::web::Remote>& remote = this->_remotes[key->name];
        if (!remote) remote = std::make_unique<xsynapse::web::Remote>(this->_site.service(),
            xsynapse::agent::Actor{key->name, grant});
        remote->client.actor.grant = grant;
        remote->server.setPolicy(xsynapse::mcp::policy_of(grant));

        // A new conversation of the agent holds nothing of the last one
        const x::app::Value message = x::app::Value::parse(request.body, nullptr, false);
        if (message.is_object() && message.contains("method") && message["method"] == "initialize")
            remote->client.session.forget();
        return x::mcp::http_handler(remote->server, secret)(request);
    } catch (const utils::exception::IException& error) {
        return xsynapse::web::failure(500, error.info());
    }
}
