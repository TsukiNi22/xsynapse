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
##  @file seeker_test.cpp

File Description:
##  Tests of the searches run on their own thread
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/agent/Seeker.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <atomic>

TEST(Seeker, AnswersTheLastQuestionAskedOnce)
{
    xsynapse::test::World world;
    (void)world.note("", "Wheels", "a car has four");
    (void)world.note("", "Sails", "a boat has some");
    std::atomic<int> told = 0;
    xsynapse::agent::Seeker seeker(world.places(), [&told](void) {++told;});

    seeker.ask({}, {"boat", "", "", 5});
    seeker.ask({}, {"car", "", "", 5});
    seeker.wait();
    const std::optional<xsynapse::agent::Answer> answer = seeker.take();
    ASSERT_TRUE(answer);
    EXPECT_TRUE(answer->error.empty());
    ASSERT_FALSE(answer->results.hits.empty());
    EXPECT_EQ(answer->results.hits.front().title, "Wheels");
    EXPECT_GE(told, 1);
    EXPECT_FALSE(seeker.take());
}

TEST(Seeker, NothingIsAnsweredOnceCancelled)
{
    xsynapse::test::World world;
    (void)world.note("", "Wheels", "a car has four");
    xsynapse::agent::Seeker seeker(world.places());

    seeker.ask({}, {"car", "", "", 5});
    seeker.cancel();
    seeker.wait();
    EXPECT_FALSE(seeker.take());
}

TEST(Seeker, ARefusedQuestionIsAnsweredWithItsReason)
{
    const xsynapse::test::World world;
    xsynapse::agent::Seeker seeker(world.places());

    seeker.ask({}, {"car", "no such mode", "", 5});
    seeker.wait();
    const std::optional<xsynapse::agent::Answer> answer = seeker.take();
    ASSERT_TRUE(answer);
    EXPECT_FALSE(answer->error.empty());
    EXPECT_TRUE(answer->results.hits.empty());
}
