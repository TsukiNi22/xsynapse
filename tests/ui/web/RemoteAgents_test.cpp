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
##  @file RemoteAgents_test.cpp

File Description:
##  MCP over HTTPS: the key decides
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/ui/web/RemoteAgents.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <string>

static x::net::Request call(const std::string& key, const std::string& method)
{
    x::net::Request request;

    request.method = "POST";
    request.path = "/mcp";
    if (!key.empty()) request.headers["authorization"] = "Bearer " + key;
    request.body = R"({"jsonrpc":"2.0","id":1,"method":")" + method + R"(","params":{}})";
    return request;
}

static std::string key_of(const xsynapse::test::World& world, const std::string& name, const xsynapse::access::Level level)
{
    xsynapse::access::Rights rights(world.places().config);

    rights.load();
    const std::string secret = rights.addKey(name, {level, {}, {}});
    rights.save();
    return secret;
}

TEST(RemoteAgents, NothingWithoutAKnownKey)
{
    const xsynapse::test::World world;
    xsynapse::web::Site site(world.places());
    xsynapse::web::RemoteAgents agents(site, xsynapse::access::Way::Lan);

    EXPECT_EQ(agents.answer(call("", "tools/list")).status, 401);
    EXPECT_EQ(agents.answer(call("0123", "tools/list")).status, 401);
}

TEST(RemoteAgents, ToolsFollowTheRightsOfTheKey)
{
    const xsynapse::test::World world;
    xsynapse::web::Site site(world.places());
    xsynapse::web::RemoteAgents agents(site, xsynapse::access::Way::Lan);
    const std::string reader = key_of(world, "reader", xsynapse::access::Level::Read);
    const std::string writer = key_of(world, "writer", xsynapse::access::Level::Admin);

    EXPECT_EQ(agents.answer(call(reader, "initialize")).status, 200);
    EXPECT_EQ(agents.answer(call(reader, "tools/list")).body.find("\"write\""), std::string::npos);
    EXPECT_NE(agents.answer(call(writer, "tools/list")).body.find("\"write\""), std::string::npos);
}
