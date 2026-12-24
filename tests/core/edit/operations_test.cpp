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
##  @file operations_test.cpp

File Description:
##  Tests of the changes made by people
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/edit/operations.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>
#include <memory>

static xsynapse::index::Indexes indexes_of(const xsynapse::test::World& world)
{
    xsynapse::index::Indexes indexes;

    indexes.push_back(std::make_unique<xsynapse::index::Index>(world.vault()));
    (void)indexes.front()->refresh();
    return indexes;
}

TEST(Operations, CreatesAndLocates)
{
    xsynapse::test::World world;
    xsynapse::index::Indexes indexes = indexes_of(world);
    const std::string path = xsynapse::edit::create_note(indexes, *indexes.front(), "Build rules", "tools", "me");

    EXPECT_EQ(path, "tools/build-rules.syn");
    EXPECT_EQ(xsynapse::edit::locate(indexes, "Build rules").path, path);
    EXPECT_THROW((void)xsynapse::edit::locate(indexes, "absent"), utils::exception::IException);
    EXPECT_THROW((void)xsynapse::edit::create_note(indexes, *indexes.front(), " ?! ", "", "me"), utils::exception::IException);
}

TEST(Operations, RefusesToSaveOverANewerText)
{
    xsynapse::test::World world;
    const std::string path = world.note("", "Build", "one job");
    xsynapse::index::Indexes indexes = indexes_of(world);
    xsynapse::index::Index& index = *indexes.front();
    const std::string loaded = xsynapse::edit::note_source(index, path);
    std::string first = loaded;
    std::string second = loaded;

    first.replace(first.find("one job"), 7, "two jobs");
    second.replace(second.find("one job"), 7, "six jobs");
    xsynapse::edit::save_source(index, path, first, loaded, "me");
    EXPECT_THROW(xsynapse::edit::save_source(index, path, second, loaded, "you"), utils::exception::IException);
    EXPECT_EQ(world.vault().load(path).sections[0].brief, "two jobs");
}

TEST(Operations, RenamesKeepingTheOldTitle)
{
    xsynapse::test::World world;
    const std::string path = world.note("tools", "Build", "one job");
    xsynapse::index::Indexes indexes = indexes_of(world);
    const std::string renamed = xsynapse::edit::rename_note(*indexes.front(), path, "Compile", "me");

    EXPECT_EQ(renamed, "tools/compile.syn");
    EXPECT_EQ(xsynapse::edit::locate(indexes, "Build").path, renamed);
    EXPECT_EQ(world.vault().notes(), (std::vector<std::string>{renamed}));
}

TEST(Operations, DeletesAndRestores)
{
    xsynapse::test::World world;
    const std::string path = world.note("", "Build", "one job");
    xsynapse::index::Indexes indexes = indexes_of(world);
    xsynapse::index::Index& index = *indexes.front();

    xsynapse::edit::delete_note(index, path);
    EXPECT_TRUE(world.vault().notes().empty());
    const std::vector<xsynapse::vault::Trashed> trashed = world.vault().archive().trashed();
    ASSERT_EQ(trashed.size(), 1u);
    EXPECT_EQ(xsynapse::edit::restore_trashed(index, trashed.front().entry), path);
    EXPECT_EQ(world.vault().load(path).sections[0].brief, "one job");
}

TEST(Operations, RestoresAnOlderVersion)
{
    xsynapse::test::World world;
    const std::string path = world.note("", "Build", "one job");
    xsynapse::index::Indexes indexes = indexes_of(world);
    xsynapse::index::Index& index = *indexes.front();
    const std::string loaded = xsynapse::edit::note_source(index, path);
    std::string changed = loaded;

    changed.replace(changed.find("one job"), 7, "two jobs");
    xsynapse::edit::save_source(index, path, changed, loaded, "me");
    const std::vector<xsynapse::vault::Version> versions = world.vault().archive().versions(world.vault().load(path).id);
    ASSERT_FALSE(versions.empty());
    xsynapse::edit::restore_version(index, path, versions.front().stamp, "me");
    EXPECT_EQ(world.vault().load(path).sections[0].brief, "one job");
}
