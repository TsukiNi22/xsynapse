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
##  @file commands_test.cpp

File Description:
##  Tests of the command line, with streams and folders of their own
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/ui/cli/commands.hpp"
#include "support.hpp"
#include <nlohmann/json.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

struct Outcome {
    int code = 0;
    std::string output;
};

static Outcome run(const xsynapse::test::World& world, std::vector<std::string> words, const std::string& typed = "")
{
    std::istringstream input(typed);
    std::ostringstream output;

    words.insert(words.begin(), "xsynapse");
    xsynapse::cli::Context context{
        .arguments = xsynapse::cli::parse_arguments(words),
        .places = world.places(),
        .home = {.home = world.path("home"), .config = world.path("home/.config")},
        .program = "/opt/xsynapse",
        .input = input,
        .output = output,
    };
    const int code = xsynapse::cli::run(context);
    return {code, output.str()};
}

TEST(Arguments, WordsAndFlagsInAnyOrder)
{
    const xsynapse::cli::Arguments arguments = xsynapse::cli::parse_arguments(
        {"xsynapse", "-n", "3", "find", "build", "-job", "--mode", "exact", "--", "--in"});

    EXPECT_EQ(arguments.command, "find");
    EXPECT_EQ(arguments.most, 3u);
    EXPECT_EQ(arguments.mode, "exact");
    EXPECT_EQ(arguments.targets, (std::vector<std::string>{"build", "-job", "--in"}));
}

TEST(Commands, WritesFromTheInputThenFinds)
{
    const xsynapse::test::World world;

    EXPECT_EQ(run(world, {"write", "-"}, "# Build\n== rule\njobs: one\n").code, 0);
    const Outcome found = run(world, {"find", "jobs"});
    EXPECT_EQ(found.code, 0);
    EXPECT_NE(found.output.find("Build > rule | jobs: one"), std::string::npos) << found.output;
    EXPECT_EQ(run(world, {"find", "absent"}).code, 1);
}

TEST(Commands, AnAgentMayNotDelete)
{
    const xsynapse::test::World world;

    (void)run(world, {"write", "--text", "# Build\nx"});
    EXPECT_THROW((void)run(world, {"delete", "Build", "--as", "claude"}), utils::exception::IException);
    EXPECT_EQ(run(world, {"delete", "Build"}).code, 0);
    EXPECT_NE(run(world, {"trash"}).output.find("build.syn"), std::string::npos);
}

TEST(Commands, AsksBeforeWhatCannotBeUndone)
{
    const xsynapse::test::World world;

    (void)run(world, {"write", "--text", "# Build\nx"});
    (void)run(world, {"delete", "Build"});
    EXPECT_EQ(run(world, {"trash", "empty"}).code, 1);
    EXPECT_NE(run(world, {"trash"}).output.find("build.syn"), std::string::npos);
    EXPECT_EQ(run(world, {"trash", "empty", "--yes"}).code, 0);
    EXPECT_EQ(run(world, {"trash"}).output, "the trash is empty\n");
}

TEST(Commands, ChangesNoAgentWithoutAgreement)
{
    const xsynapse::test::World world;
    const Outcome outcome = run(world, {"setup", "agents", "cursor"});

    EXPECT_EQ(outcome.code, 1);
    EXPECT_NE(outcome.output.find("add --yes"), std::string::npos) << outcome.output;
    EXPECT_FALSE(std::filesystem::exists(world.path("home/.cursor/mcp.json")));
    EXPECT_EQ(run(world, {"setup", "agents", "cursor", "--yes"}).code, 0);
    EXPECT_TRUE(std::filesystem::exists(world.path("home/.cursor/mcp.json")));
}

TEST(Commands, RefusesWhatItDoesNotKnow)
{
    const xsynapse::test::World world;

    EXPECT_THROW((void)run(world, {"explode"}), utils::exception::IException);
    EXPECT_THROW((void)run(world, {"read"}), utils::exception::IException);
}

TEST(Commands, GrantsListsAndTakesBackTheRights)
{
    const xsynapse::test::World world;

    EXPECT_EQ(run(world, {"rights", "grant", "work", "read", "tools"}).code, 0);
    nlohmann::json rights = nlohmann::json::parse(run(world, {"rights", "list", "--json"}).output);
    EXPECT_EQ(rights["vaults"][0]["level"], "read");
    EXPECT_EQ(rights["vaults"][0]["folders"][0], "tools");
    EXPECT_EQ(rights["vaults"][0]["own"], true);
    EXPECT_EQ(rights["default"]["level"], "edit");

    EXPECT_EQ(run(world, {"rights", "revoke", "work"}).code, 0);
    EXPECT_NE(run(world, {"rights"}).output.find("work  none"), std::string::npos);
    EXPECT_EQ(run(world, {"rights", "reset", "work"}).code, 0);
    EXPECT_EQ(run(world, {"rights", "reset", "work"}).code, 1);
    EXPECT_THROW((void)run(world, {"rights", "grant", "absent", "read"}), utils::exception::IException);
    EXPECT_THROW((void)run(world, {"rights", "default", "read", "--as", "claude"}), utils::exception::IException);
}

TEST(Commands, AsksBeforeGivingEveryRight)
{
    const xsynapse::test::World world;

    EXPECT_EQ(run(world, {"rights", "grant", "work", "admin"}).code, 1);
    EXPECT_EQ(run(world, {"rights", "grant", "work", "admin", "--yes"}).code, 0);
}

TEST(Commands, BindsTheServerToAVaultItMayUse)
{
    const xsynapse::test::World world;

    EXPECT_EQ(run(world, {"mcp", "--in", "work"}).code, 0);
    EXPECT_THROW((void)run(world, {"mcp", "--in", "absent"}), utils::exception::IException);
    (void)run(world, {"rights", "revoke", "work"});
    EXPECT_THROW((void)run(world, {"mcp", "--in", "work"}), utils::exception::IException);
}

TEST(Commands, ReadCommandsGiveJson)
{
    const xsynapse::test::World world;

    (void)run(world, {"write", "--text", "# Build\n== rule\njobs: one [[Missing]]\n", "--in", "tools"});
    const nlohmann::json vaults = nlohmann::json::parse(run(world, {"vault", "list", "--json"}).output);
    EXPECT_EQ(vaults["vaults"][0]["name"], "work");
    EXPECT_EQ(vaults["vaults"][0]["default"], true);
    EXPECT_EQ(vaults["vaults"][0]["missing"], false);
    const nlohmann::json counts = nlohmann::json::parse(run(world, {"list", "--json"}).output);
    EXPECT_EQ(counts["vaults"][0]["folders"][0]["folder"], "tools");
    const nlohmann::json notes = nlohmann::json::parse(run(world, {"list", "tools", "--json"}).output);
    EXPECT_EQ(notes["notes"][0]["title"], "Build");
    EXPECT_EQ(notes["more"], 0);
    const nlohmann::json read = nlohmann::json::parse(run(world, {"read", "Build", "--json"}).output);
    EXPECT_EQ(read["notes"][0]["sections"][0]["name"], "rule");
    const nlohmann::json links = nlohmann::json::parse(run(world, {"links", "Build", "--json"}).output);
    EXPECT_EQ(links["missing"][0]["target"], "Missing");
}
