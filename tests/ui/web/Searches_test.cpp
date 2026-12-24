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
##  @file Searches_test.cpp

File Description:
##  Tests of the searches of the pages still wanted
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsynapse/ui/web/Searches.hpp"
#include <gtest/gtest.h>
#include <cstdint>

TEST(Searches, ANewerOneOfTheSamePageReplacesTheOlder)
{
    xsynapse::web::Searches searches;
    const std::uint64_t first = searches.ask("one");
    const std::uint64_t other = searches.ask("two");
    const std::uint64_t second = searches.ask("one");

    EXPECT_FALSE(searches.start("one", first));
    EXPECT_TRUE(searches.start("two", other));
    EXPECT_FALSE(searches.replaced());
    searches.done();
    EXPECT_TRUE(searches.start("one", second));
}

TEST(Searches, TheOneUnderWayIsToldItIsReplaced)
{
    xsynapse::web::Searches searches;
    const std::uint64_t first = searches.ask("one");

    ASSERT_TRUE(searches.start("one", first));
    (void)searches.ask("two");
    EXPECT_FALSE(searches.replaced());
    (void)searches.ask("one");
    EXPECT_TRUE(searches.replaced());
    searches.done();
    EXPECT_FALSE(searches.replaced());
}

TEST(Searches, WhatIsNotOfAPageIsNeverReplacedUntilServingEnds)
{
    xsynapse::web::Searches searches;

    EXPECT_EQ(searches.ask(""), 0U);
    EXPECT_TRUE(searches.start("", 0));
    EXPECT_FALSE(searches.replaced());
    searches.stop();
    EXPECT_TRUE(searches.replaced());
    EXPECT_FALSE(searches.start("", 0));
}
