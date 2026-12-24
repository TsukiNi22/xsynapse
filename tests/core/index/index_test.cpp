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
##  @file index_test.cpp

File Description:
##  Tests of the index
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "support.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <fstream>
#include <string>
#include <vector>

TEST(Index, FollowsTheFiles)
{
    xsynapse::test::World world;
    const std::string path = world.note("tools", "Kill by PID", "exact PID #process", "see [[Traps]]");
    (void)world.note("", "Traps", "shell aliases");
    xsynapse::index::Index index(world.vault());

    EXPECT_EQ(index.refresh().changed, 2u);
    EXPECT_EQ(index.refresh().changed, 0u);
    const std::optional<xsynapse::index::NoteInfo> note = index.note(path);
    ASSERT_TRUE(note);
    EXPECT_EQ(note->folder, "tools");
    EXPECT_EQ(note->tags, (std::vector<std::string>{"process"}));
    EXPECT_EQ(index.pathOf(note->id), path);

    world.vault().remove(path);
    EXPECT_EQ(index.refresh().removed, 1u);
    EXPECT_FALSE(index.note(path));
}

TEST(Index, ResolvesLinksAndBacklinks)
{
    xsynapse::test::World world;
    const std::string from = world.note("", "Source", "see [[traps]] and [[Nowhere]]");
    const std::string to = world.note("", "Traps", "facts");
    xsynapse::index::Index index(world.vault());

    (void)index.refresh();
    const std::vector<xsynapse::index::Link> links = index.links(from);
    ASSERT_EQ(links.size(), 2u);
    EXPECT_EQ(links[0].path, to);
    EXPECT_TRUE(links[1].path.empty());
    ASSERT_EQ(index.backlinks(to).size(), 1u);
    EXPECT_EQ(index.backlinks(to).front().source, from);
}

TEST(Index, ReportsADamagedNoteAndKeepsTheOthers)
{
    xsynapse::test::World world;
    (void)world.note("", "Good", "facts");
    std::ofstream(world.path("vault/bad.syn")) << "not a note";
    xsynapse::index::Index index(world.vault());

    const xsynapse::index::Refresh result = index.refresh();
    EXPECT_EQ(result.changed, 1u);
    ASSERT_EQ(result.broken.size(), 1u);
    EXPECT_EQ(result.broken.front().path, "bad.syn");
}

TEST(Index, FiltersByFolderAndTag)
{
    xsynapse::test::World world;
    (void)world.note("a/b", "Deep", "facts #x");
    (void)world.note("a", "Near", "facts");
    (void)world.note("ab", "Other", "facts");
    xsynapse::index::Index index(world.vault());

    (void)index.refresh();
    EXPECT_EQ(index.notes({.folders = {"a"}}).size(), 2u);
    EXPECT_EQ(index.notes({.tags = {"x"}}).size(), 1u);
    EXPECT_EQ(index.match("\"facts\"", {.folders = {"ab"}}, 10).size(), 1u);
}
