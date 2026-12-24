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
##  @file builder_test.cpp

File Description:
##  What is drawn is built off the calling thread, the last asked wins
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/agent/Builder.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <thread>
#include <memory>

// Shows how many notes the builder read
static xsynapse::agent::Build count_into(std::size_t& notes)
{
    return [&notes](const xsynapse::index::Indexes& indexes) -> xsynapse::agent::Show {
        std::size_t read = 0;
        for (const std::unique_ptr<xsynapse::index::Index>& index: indexes)
            read += index->notes().size();
        return [&notes, read](void) {notes = read;};
    };
}

TEST(Builder, BuildsOnItsThreadAndShowsOnTheCallingOne)
{
    xsynapse::test::World world;
    (void)world.note("", "a", "one");
    (void)world.note("", "b", "two");
    xsynapse::agent::Service service(world.library());
    service.sync();
    xsynapse::agent::Builder builder(world.places());
    const std::thread::id caller = std::this_thread::get_id();
    std::thread::id built;
    std::thread::id shown;

    builder.ask("where", [&built, &shown](const xsynapse::index::Indexes&) -> xsynapse::agent::Show {
        built = std::this_thread::get_id();
        return [&shown](void) {shown = std::this_thread::get_id();};
    });
    std::size_t notes = 0;
    builder.ask("count", count_into(notes));
    builder.wait();
    EXPECT_EQ(notes, 0U); // nothing shown before it is taken
    EXPECT_TRUE(builder.deliver());
    EXPECT_EQ(notes, 2U);
    EXPECT_NE(built, caller);
    EXPECT_EQ(shown, caller);
    EXPECT_FALSE(builder.deliver());
}

TEST(Builder, OnlyTheLastOfANameIsShownAndADroppedOneNever)
{
    xsynapse::test::World world;
    xsynapse::agent::Builder builder(world.places());
    std::size_t first = 7;
    std::size_t last = 7;

    builder.ask("count", count_into(first));
    builder.ask("count", count_into(last));
    builder.wait();
    EXPECT_TRUE(builder.deliver());
    EXPECT_EQ(first, 7U);
    EXPECT_EQ(last, 0U);

    builder.ask("count", count_into(first));
    builder.drop("count");
    builder.wait();
    EXPECT_FALSE(builder.deliver());
    EXPECT_EQ(first, 7U);
}

TEST(Builder, TellsWhatCouldNotBeRead)
{
    xsynapse::test::World world;
    xsynapse::agent::Builder builder(world.places());

    builder.ask("broken", [](const xsynapse::index::Indexes&) -> xsynapse::agent::Show {
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no tree");
    });
    builder.wait();
    EXPECT_FALSE(builder.deliver());
    EXPECT_EQ(builder.takeError(), "not read: no tree");
    EXPECT_EQ(builder.takeError(), "");
}
