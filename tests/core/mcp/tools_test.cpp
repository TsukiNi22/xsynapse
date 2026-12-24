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
##  @file tools_test.cpp

File Description:
##  Tests of the tools of the MCP server
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/mcp/tools.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <string>

using xsynapse::access::Level;

static x::mcp::ToolResult call(const x::mcp::Registry& registry, const x::mcp::Policy& policy,
    const std::string& name, const x::app::Value& arguments)
{
    x::mcp::Call asked;

    asked.arguments = arguments;
    return registry.call(name, asked, policy);
}

TEST(Tools, FiveToolsForAnAgentThatMayWrite)
{
    xsynapse::test::World world;
    xsynapse::agent::Service service(world.library());
    xsynapse::mcp::Client client{.service = service, .actor = {"claude", {Level::Edit, {}, {}}}};
    x::mcp::Registry registry;

    xsynapse::mcp::add_tools(registry, client);
    EXPECT_EQ(registry.list(xsynapse::mcp::policy_of(client.actor.grant)).size(), 5u);
    EXPECT_EQ(registry.list(xsynapse::mcp::policy_of({Level::Read, {}, {}})).size(), 4u);
    EXPECT_EQ(registry.list(xsynapse::mcp::policy_of({Level::None, {}, {}})).size(), 0u);
}

// The descriptions are paid by every session of an agent
TEST(Tools, AreShortToDeclare)
{
    xsynapse::test::World world;
    xsynapse::agent::Service service(world.library());
    xsynapse::mcp::Client client{.service = service, .actor = {"claude", {Level::Edit, {}, {}}}};
    x::mcp::Registry registry;

    xsynapse::mcp::add_tools(registry, client);
    EXPECT_LT(registry.list(xsynapse::mcp::policy_of(client.actor.grant)).dump().size(), 2000u);
}

TEST(Tools, WriteThenFind)
{
    xsynapse::test::World world;
    xsynapse::agent::Service service(world.library());
    xsynapse::mcp::Client client{.service = service, .actor = {"claude", {Level::Edit, {}, {}}}};
    x::mcp::Registry registry;
    xsynapse::mcp::add_tools(registry, client);
    const x::mcp::Policy policy = xsynapse::mcp::policy_of(client.actor.grant);

    EXPECT_FALSE(call(registry, policy, "write", {{"text", "# Build\n== rule\njobs: one"}}).failed);
    const x::mcp::ToolResult found = call(registry, policy, "find", {{"q", "jobs"}});
    EXPECT_FALSE(found.failed);
    EXPECT_NE(found.content.dump().find("Build > rule"), std::string::npos) << found.content.dump();
    EXPECT_TRUE(call(registry, policy, "read", {{"refs", "zzzz"}}).failed);
}

TEST(Tools, ARightTakenBackStopsAtOnce)
{
    xsynapse::test::World world;
    xsynapse::agent::Service service(world.library());
    xsynapse::access::Grant held{Level::Read, {}, {}};
    xsynapse::mcp::Client client{.service = service, .actor = {"claude", held}};
    x::mcp::Registry registry;

    (void)world.note("", "Build", "signal: shown");
    client.rights = [&held]() {return held;};
    xsynapse::mcp::add_tools(registry, client);
    const x::mcp::Policy policy = xsynapse::mcp::policy_of(held);
    EXPECT_FALSE(call(registry, policy, "read", {{"refs", "Build"}}).failed);
    held = {};
    EXPECT_TRUE(call(registry, policy, "read", {{"refs", "Build"}}).failed);
}
