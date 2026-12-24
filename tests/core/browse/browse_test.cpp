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
##  @file browse_test.cpp

File Description:
##  Tree of the vaults, notes around one and the preview of the layers
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/browse/preview.hpp"
#include "xsynapse/core/browse/browse.hpp"
#include "xsynapse/core/agent/Service.hpp"
#include "xsynapse/core/note/format.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <utility>
#include <string>
#include <vector>

TEST(Browse, TreeByVaultAndFolder)
{
    xsynapse::test::World world;
    world.note("", "zeta", "one #idea");
    world.note("work/deep", "alpha", "two #idea #todo");
    xsynapse::agent::Service service(world.library());
    service.sync();

    const std::vector<xsynapse::browse::Folder> tree = xsynapse::browse::tree_of(service.indexes());

    ASSERT_EQ(tree.size(), 1U);
    EXPECT_EQ(tree[0].name, "work");
    ASSERT_EQ(tree[0].notes.size(), 1U);
    ASSERT_EQ(tree[0].folders.size(), 1U);
    ASSERT_EQ(tree[0].folders[0].folders.size(), 1U);
    EXPECT_EQ(tree[0].folders[0].folders[0].path, "work/deep");
    EXPECT_EQ(tree[0].folders[0].folders[0].notes[0].title, "alpha");

    const std::vector<std::pair<std::string, std::size_t>> tags = xsynapse::browse::tags_of(service.indexes());
    ASSERT_EQ(tags.size(), 2U);
    EXPECT_EQ(tags[0], (std::pair<std::string, std::size_t>{"idea", 2}));
}

TEST(Browse, LinksBacklinksAndMissingOnes)
{
    xsynapse::test::World world;
    const std::string a = world.note("", "a", "see [[b]], [[b]] and [[nothing]]");
    const std::string b = world.note("", "b", "end");
    xsynapse::agent::Service service(world.library());
    service.sync();
    const xsynapse::index::Index& index = *service.indexes().front();

    const xsynapse::browse::Around around = xsynapse::browse::around(index, a);
    ASSERT_EQ(around.links.size(), 2U);
    EXPECT_EQ(around.links[0].path, b);
    EXPECT_EQ(around.links[1].path, "");
    EXPECT_EQ(around.links[1].title, "nothing");
    EXPECT_TRUE(around.backlinks.empty());

    const xsynapse::browse::Around back = xsynapse::browse::around(index, b);
    ASSERT_EQ(back.backlinks.size(), 1U);
    EXPECT_EQ(back.backlinks[0].title, "a");
}

TEST(Preview, LinksBecomeMarkdownOutsideOfCode)
{
    EXPECT_EQ(xsynapse::browse::markdown_links("a [[My Note]] b"), "a [My Note](xsynapse:My%20Note) b");
    EXPECT_EQ(xsynapse::browse::markdown_links("[[k3f9.2|here]]"), "[here](xsynapse:k3f9.2)");
    EXPECT_EQ(xsynapse::browse::markdown_links("`[[code]]`\n```\n[[block]]\n```"), "`[[code]]`\n```\n[[block]]\n```");
    EXPECT_EQ(xsynapse::browse::markdown_links("open [[ only"), "open [[ only");
}

TEST(Preview, TwoLayersOrTheBriefOnly)
{
    xsynapse::note::Note note;
    note.title = "Title";
    xsynapse::note::Section& section = xsynapse::note::add_section(note, "rule");
    section.brief = "first\nsecond";
    section.detail = "the long part";

    const std::string whole = xsynapse::browse::preview_markdown(note);
    EXPECT_NE(whole.find("## 1 · rule"), std::string::npos);
    EXPECT_NE(whole.find("first  \nsecond"), std::string::npos);
    EXPECT_NE(whole.find("the long part"), std::string::npos);
    EXPECT_EQ(xsynapse::browse::preview_markdown(note, true).find("the long part"), std::string::npos);
}
