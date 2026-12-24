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
##  @file tokens_test.cpp

File Description:
##  What an answer costs an agent, measured against the usual form: the table of the spec
\**************************************************************/
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/mcp/tools.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <iostream>
#include <string>

using xsynapse::access::Level;

// The usual estimate: four characters by token
static std::size_t tokens(const std::size_t characters)
{
    return (characters + 3) / 4;
}

static void report(const std::string& measure, const std::size_t usual, const std::size_t compact)
{
    std::cout << "tokens " << measure << ": usual " << usual << ", xsynapse " << compact << std::endl;
}

static std::string long_text(const std::size_t sections)
{
    std::string text = "# Big";

    for (std::size_t i = 1; i <= sections; ++i) {
        text += "\n== part " + std::to_string(i) + "\nfact: the value of the part " + std::to_string(i);
        text += "\n++\nThe long explanation of this part, with the reasons, the history and the traps met on the way. ";
        text += "It is only sent to who asks for this very section, and never a second time in a session.";
    }
    return text;
}

TEST(Tokens, FiveHitsAgainstJsonWithSnippets)
{
    xsynapse::test::World world;
    const std::string detail = "Sent only when the section is read: the reasons, the history and the traps met on the way, "
        "far more than a search has to show of a note.";
    for (std::size_t i = 0; i < 8; ++i)
        (void)world.note("tools", "Stop a process " + std::to_string(i), "signal: the exact PID", detail);
    xsynapse::agent::Service service(world.library());
    const xsynapse::agent::Actor actor;

    const std::string compact = service.find(actor, {.query = "signal", .mode = "", .in = ""});
    std::string usual = "[";
    for (const xsynapse::search::Hit& hit: service.search(actor, {.query = "signal", .mode = "", .in = ""}).hits) {
        usual += R"({"vault":")" + hit.vault + R"(","path":")" + hit.path + R"(","title":")" + hit.title;
        usual += R"(","section":")" + hit.section + R"(","score":0.5,"snippet":")" + hit.summary + " " + detail + R"("},)";
    }
    usual += "]";

    report("5 hits", tokens(usual.size()), tokens(compact.size()));
    EXPECT_LT(compact.size() * 3, usual.size()) << compact;
}

TEST(Tokens, OutlineAndOneSectionAgainstTheWholeNote)
{
    xsynapse::test::World world;
    xsynapse::agent::Service service(world.library());
    xsynapse::agent::Session session;
    const xsynapse::agent::Actor actor;
    const std::string whole = long_text(30);
    const std::string written = service.write(session, actor, {.text = whole, .ref = "", .in = "tools"});
    const std::string id = written.substr(3, written.find('.') - 3);
    xsynapse::agent::Session reader;

    const std::string outline = service.read(reader, actor, id);
    const std::string section = service.read(reader, actor, id + ".7");

    report("big note", tokens(whole.size()), tokens(outline.size() + section.size()));
    EXPECT_LT((outline.size() + section.size()) * 2, whole.size()) << outline << section;
    EXPECT_NE(section.find("the value of the part 7"), std::string::npos) << section;
}

TEST(Tokens, ToolDefinitions)
{
    xsynapse::test::World world;
    xsynapse::agent::Service service(world.library());
    xsynapse::mcp::Client client{.service = service, .actor = {"claude", {Level::Edit, {}, {}}}};
    x::mcp::Registry registry;

    xsynapse::mcp::add_tools(registry, client);
    const std::size_t size = registry.list(xsynapse::mcp::policy_of(client.actor.grant)).dump().size();

    // 17 tools of the usual vault servers take about 800 tokens
    report("tool definitions", 800, tokens(size));
    EXPECT_LT(tokens(size), 500u);
}
