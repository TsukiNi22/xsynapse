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
##  @file rights_test.cpp

File Description:
##  Tests of the levels, scopes, ways and keys
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/access/rights.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <vector>

using xsynapse::access::Level;
using xsynapse::access::Way;

TEST(Rights, LevelsHoldTheOnesBefore)
{
    const xsynapse::access::Grant grant{Level::Add, {}, {}};

    EXPECT_TRUE(xsynapse::access::allows(grant, Level::Read, "work", ""));
    EXPECT_TRUE(xsynapse::access::allows(grant, Level::Add, "work", ""));
    EXPECT_FALSE(xsynapse::access::allows(grant, Level::Edit, "work", ""));
}

TEST(Rights, ScopesByVaultAndFolder)
{
    const xsynapse::access::Grant grant{Level::Admin, {"Work"}, {"tools"}};

    EXPECT_TRUE(xsynapse::access::allows(grant, Level::Read, "work", "tools"));
    EXPECT_TRUE(xsynapse::access::allows(grant, Level::Read, "work", "tools/deep"));
    EXPECT_FALSE(xsynapse::access::allows(grant, Level::Read, "work", "toolsmith"));
    EXPECT_FALSE(xsynapse::access::allows(grant, Level::Read, "work", ""));
    EXPECT_FALSE(xsynapse::access::allows(grant, Level::Read, "home", "tools"));
}

TEST(Rights, DefaultsWithoutFile)
{
    xsynapse::test::World world;
    xsynapse::access::Rights rights(world.places().config);

    rights.load();
    EXPECT_EQ(rights.agent().level, Level::Edit);
    EXPECT_EQ(rights.ceiling(Way::Local), Level::Admin);
    EXPECT_EQ(rights.ceiling(Way::Cloudflared), Level::Edit);
    EXPECT_EQ(rights.device("unknown", Way::Lan).level, Level::Edit);
}

TEST(Rights, TheWayCapsTheDevice)
{
    xsynapse::test::World world;
    xsynapse::access::Rights rights(world.places().config);

    rights.setDevice("phone", {Level::Admin, {}, {}});
    rights.setCeiling(Way::Ngrok, Level::Read);
    rights.save();

    xsynapse::access::Rights again(world.places().config);
    again.load();
    EXPECT_EQ(again.device("phone", Way::Ngrok).level, Level::Read);
    EXPECT_EQ(again.device("phone", Way::Lan).level, Level::Edit);
}

TEST(Rights, KeysAreKeptAsHashes)
{
    xsynapse::test::World world;
    xsynapse::access::Rights rights(world.places().config);
    const std::string secret = rights.addKey("laptop", {Level::Read, {}, {}});

    ASSERT_NE(rights.findKey(secret), nullptr);
    EXPECT_EQ(rights.findKey(secret)->name, "laptop");
    EXPECT_NE(rights.keys().front().hash, secret);
    EXPECT_EQ(rights.findKey("wrong"), nullptr);
    EXPECT_THROW((void)rights.addKey("laptop", {}), utils::exception::IException);
    EXPECT_TRUE(rights.removeKey("laptop"));
    EXPECT_FALSE(rights.removeKey("laptop"));
    EXPECT_EQ(rights.findKey(secret), nullptr);
}

TEST(Rights, NamesGoBothWays)
{
    EXPECT_EQ(xsynapse::access::level_from(xsynapse::access::level_name(Level::Edit)), Level::Edit);
    EXPECT_EQ(xsynapse::access::way_from(xsynapse::access::way_name(Way::Bore)), Way::Bore);
    EXPECT_FALSE(xsynapse::access::level_from("root").has_value());
    EXPECT_FALSE(xsynapse::access::way_from("pigeon").has_value());
}

TEST(Rights, AVaultOfItsOwnWinsOverTheDefault)
{
    const xsynapse::access::Grant grant{Level::Edit, {}, {}, {{"private", {}}, {"work", {Level::Read, {"tools"}}}}};

    EXPECT_FALSE(xsynapse::access::covers_vault(grant, "Private"));
    EXPECT_TRUE(xsynapse::access::allows(grant, Level::Read, "work", "tools"));
    EXPECT_FALSE(xsynapse::access::allows(grant, Level::Add, "work", "tools"));
    EXPECT_FALSE(xsynapse::access::allows(grant, Level::Read, "work", ""));
    EXPECT_TRUE(xsynapse::access::allows(grant, Level::Edit, "home", ""));
    EXPECT_EQ(xsynapse::access::lowest_level(grant), Level::None);
    EXPECT_EQ(xsynapse::access::highest_level(grant), Level::Edit);
}

TEST(Rights, NarrowsToOneVaultAndFolder)
{
    const xsynapse::access::Grant grant{Level::Edit, {}, {"a/b"}, {{"private", {}}}};
    const std::optional<xsynapse::access::Grant> whole = xsynapse::access::narrowed(grant, "work", "");

    ASSERT_TRUE(whole.has_value());
    EXPECT_EQ(whole->vaults, std::vector<std::string>{"work"});
    EXPECT_EQ(whole->folders, std::vector<std::string>{"a/b"});
    EXPECT_FALSE(xsynapse::access::allows(*whole, Level::Read, "home", "a/b"));
    EXPECT_EQ(xsynapse::access::narrowed(grant, "work", "a")->folders, std::vector<std::string>{"a/b"});
    EXPECT_EQ(xsynapse::access::narrowed(grant, "work", "a/b/c")->folders, std::vector<std::string>{"a/b/c"});
    EXPECT_FALSE(xsynapse::access::narrowed(grant, "work", "other").has_value());
    EXPECT_FALSE(xsynapse::access::narrowed(grant, "private", "").has_value());
}

TEST(Rights, SharesOfAVaultAreKept)
{
    xsynapse::test::World world;
    xsynapse::access::Rights rights(world.places().config);

    rights.setAgentShare("Work", {Level::Admin, {"tools"}});
    rights.save();

    xsynapse::access::Rights again(world.places().config);
    again.load();
    EXPECT_EQ(xsynapse::access::share_of(again.agent(), "work").folders, std::vector<std::string>{"tools"});
    const xsynapse::access::Grant capped = xsynapse::access::lower(again.agent(), Level::Read);
    EXPECT_EQ(xsynapse::access::share_of(capped, "work").level, Level::Read);
    EXPECT_TRUE(again.resetAgentShare("work"));
    EXPECT_FALSE(again.resetAgentShare("work"));
    EXPECT_EQ(xsynapse::access::share_of(again.agent(), "work").level, Level::Edit);
}
