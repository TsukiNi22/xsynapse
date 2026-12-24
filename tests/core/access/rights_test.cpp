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
