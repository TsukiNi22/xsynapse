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
##  @file refresher_test.cpp

File Description:
##  Tests of the indexing run on its own thread
\**************************************************************/
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/agent/Refresher.hpp"
#include "xsynapse/core/agent/Service.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <cstdint>
#include <atomic>
#include <string>
#include <vector>

TEST(Refresher, IndexesForAServiceThatDoesNotScan)
{
    xsynapse::test::World world;
    xsynapse::agent::Service service{world.library()};
    std::atomic<int> told = 0;
    xsynapse::agent::Refresher refresher(world.places(), [&told](void) {++told;});

    service.setScan(false);
    service.sync();
    ASSERT_EQ(service.indexes().size(), 1U);
    const std::int64_t before = service.indexes().front()->version();
    (void)world.note("", "Wheels", "a car has four");
    service.sync();
    EXPECT_TRUE(service.indexes().front()->notes().empty());

    refresher.ask();
    refresher.wait();
    EXPECT_EQ(service.indexes().front()->notes().size(), 1U);
    EXPECT_NE(service.indexes().front()->version(), before);
    EXPECT_EQ(told.load(), 1);
    EXPECT_TRUE(refresher.takeError().empty());
}

TEST(Refresher, MoreNotesThanOneWriteAreAllIndexedThenRemoved)
{
    xsynapse::test::World world;
    xsynapse::agent::Service service{world.library()};
    std::vector<std::string> paths;
    xsynapse::agent::Refresher refresher(world.places());

    for (int i = 0; i < 150; ++i)
        paths.push_back(world.note("", "Note " + std::to_string(i), "brief"));
    service.setScan(false);
    service.sync();
    refresher.ask();
    refresher.wait();
    EXPECT_EQ(service.indexes().front()->notes().size(), paths.size());

    for (const std::string& path: paths)
        std::filesystem::remove(world.vault().file(path));
    refresher.ask();
    refresher.wait();
    EXPECT_TRUE(service.indexes().front()->notes().empty());
}

TEST(Refresher, AStoppedScanRemovesNothing)
{
    xsynapse::test::World world;
    (void)world.note("", "Wheels", "a car has four");
    xsynapse::index::Index index(world.vault());

    EXPECT_EQ(index.refresh().changed, 1U);
    const xsynapse::index::Refresh stopped = index.refresh([](void) {return true;});
    EXPECT_EQ(stopped.removed, 0U);
    EXPECT_EQ(index.notes().size(), 1U);
}
