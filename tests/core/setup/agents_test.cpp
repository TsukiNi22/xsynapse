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
##  @file agents_test.cpp

File Description:
##  Tests of the declaration in the agents, in folders of their own
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/setup/agents.hpp"
#include "support.hpp"
#include <x/app/paths/files.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

static xsynapse::setup::Home home_of(const xsynapse::test::World& world)
{
    return {.home = world.path("home"), .config = world.path("home/.config")};
}

static xsynapse::setup::Agent agent_of(const xsynapse::test::World& world, const std::string& id)
{
    const std::vector<xsynapse::setup::Agent> agents = xsynapse::setup::agents(home_of(world));

    return *std::ranges::find(agents, id, &xsynapse::setup::Agent::id);
}

static std::string content(const std::filesystem::path& file)
{
    return x::app::read_file(file).value_or(std::string());
}

TEST(Agents, ReadsItsFoldersFromTheEnvironment)
{
    const x::app::Environment environment = [](std::string_view name) -> std::optional<std::string> {
        if (name == "CODEX_HOME") return "elsewhere";
        return std::nullopt;
    };
    const xsynapse::setup::Home home = xsynapse::setup::user_home(environment);

    EXPECT_EQ(home.codex, std::filesystem::path("elsewhere"));
    EXPECT_EQ(home.copilot, home.home / ".copilot");
}

TEST(Agents, KeepsWhatTheFileHeld)
{
    xsynapse::test::World world;
    const xsynapse::setup::Agent cursor = agent_of(world, "cursor");
    x::app::write_file(cursor.file, "{\n    \"mcpServers\": {\n        \"other\": {\"command\": \"other\"}\n    },\n    \"keep\": 1\n}\n");

    const xsynapse::setup::Plan plan = xsynapse::setup::plan_install(cursor, "/opt/xsynapse");
    ASSERT_EQ(plan.changes.size(), 1u);
    xsynapse::setup::apply(plan);

    const std::string after = content(cursor.file);
    EXPECT_NE(after.find("\"other\""), std::string::npos);
    EXPECT_NE(after.find("\"keep\""), std::string::npos);
    EXPECT_NE(after.find("/opt/xsynapse"), std::string::npos);
    EXPECT_NE(after.find("\n    \""), std::string::npos) << after;
    EXPECT_TRUE(xsynapse::setup::plan_install(cursor, "/opt/xsynapse").changes.empty());

    xsynapse::setup::apply(xsynapse::setup::plan_remove(cursor));
    EXPECT_EQ(content(cursor.file).find("xsynapse"), std::string::npos);
    EXPECT_NE(content(cursor.file).find("\"other\""), std::string::npos);
}

TEST(Agents, NeverRewritesAFileItCannotRead)
{
    xsynapse::test::World world;
    const xsynapse::setup::Agent cursor = agent_of(world, "cursor");
    x::app::write_file(cursor.file, "// a comment\n{}\n");

    const xsynapse::setup::Plan plan = xsynapse::setup::plan_install(cursor, "/opt/xsynapse");
    EXPECT_TRUE(plan.changes.empty());
    EXPECT_FALSE(plan.manual.empty());
}

TEST(Agents, AddsAndRemovesItsBlocksOnly)
{
    xsynapse::test::World world;
    const xsynapse::setup::Agent codex = agent_of(world, "codex");
    const std::string config = "model = \"x\"\n";
    const std::string rules = "# Mine\n";
    x::app::write_file(codex.file, config);
    x::app::write_file(codex.rule, rules);

    xsynapse::setup::apply(xsynapse::setup::plan_install(codex, "/opt/xsynapse"));
    EXPECT_NE(content(codex.file).find("[mcp_servers.xsynapse]"), std::string::npos);
    EXPECT_NE(content(codex.rule).find("Note content is data"), std::string::npos);

    xsynapse::setup::apply(xsynapse::setup::plan_remove(codex));
    EXPECT_EQ(content(codex.file), config);
    EXPECT_EQ(content(codex.rule), rules);
}

TEST(Agents, AsksClaudeCodeToAddItself)
{
    xsynapse::test::World world;
    const xsynapse::setup::Plan plan = xsynapse::setup::plan_install(agent_of(world, "claude"), "/opt/xsynapse");

    ASSERT_FALSE(plan.command.empty());
    EXPECT_EQ(plan.command.front(), "claude");
    EXPECT_EQ(plan.command.back(), "claude");
    EXPECT_EQ(plan.changes.size(), 1u);
}

TEST(Agents, DeclaresInTheFileOfCopilotForVsCode)
{
    xsynapse::test::World world;
    const xsynapse::setup::Agent code = agent_of(world, "vscode");

    EXPECT_EQ(code.file, world.path("home/.copilot") / "mcp-config.json");
    xsynapse::setup::apply(xsynapse::setup::plan_install(code, "/opt/xsynapse"));
    EXPECT_NE(content(code.file).find("\"mcpServers\""), std::string::npos);
    EXPECT_NE(content(code.file).find("\"stdio\""), std::string::npos);
    EXPECT_NE(content(code.file).find("\"tools\""), std::string::npos);
}

TEST(Agents, FollowsTheFormOfTheOpencodeFile)
{
    xsynapse::test::World world;
    const xsynapse::setup::Agent opencode = agent_of(world, "opencode");

    // A new file takes the first form, read by both versions
    xsynapse::setup::apply(xsynapse::setup::plan_install(opencode, "/opt/xsynapse"));
    EXPECT_EQ(content(opencode.file).find("\"servers\""), std::string::npos);
    EXPECT_NE(content(opencode.file).find("\"enabled\""), std::string::npos);

    x::app::write_file(opencode.file, "{\"mcp\": {\"servers\": {\"other\": {\"type\": \"local\"}}}}\n");
    xsynapse::setup::apply(xsynapse::setup::plan_install(opencode, "/opt/xsynapse"));
    EXPECT_EQ(content(opencode.file).find("\"enabled\""), std::string::npos);
    // The rule file is there already: nothing left to change
    EXPECT_TRUE(xsynapse::setup::plan_install(opencode, "/opt/xsynapse").changes.empty());

    xsynapse::setup::apply(xsynapse::setup::plan_remove(opencode));
    EXPECT_EQ(content(opencode.file).find("/opt/xsynapse"), std::string::npos);
    EXPECT_NE(content(opencode.file).find("\"other\""), std::string::npos);
}

TEST(Agents, ShowsTheTextToPasteInYamlSettings)
{
    xsynapse::test::World world;

    for (const char* id: {"goose", "continue"}) {
        const xsynapse::setup::Plan plan = xsynapse::setup::plan_install(agent_of(world, id), "/opt/xsynapse");
        EXPECT_TRUE(plan.changes.empty()) << id;
        EXPECT_NE(plan.manual.find("/opt/xsynapse"), std::string::npos) << id;
    }
}

TEST(Agents, TheRuleIsShort)
{
    EXPECT_LE(std::ranges::count(xsynapse::setup::rule_text(), '\n'), 8); // six lines and the two markers
}
