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
##  @file references_test.cpp

File Description:
##  Tests of the references, links and tags
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/note/references.hpp"
#include "xsynapse/core/note/Note.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

TEST(References, ReadsSectionsRangesAndSeveralNotes)
{
    const std::vector<xsynapse::note::Ref> refs = xsynapse::note::parse_refs("k3f9.1-3, k3f9.check,a8c2");

    ASSERT_EQ(refs.size(), 2u);
    EXPECT_EQ(refs[0].note, "k3f9");
    EXPECT_EQ(refs[0].sections, (std::vector<std::string>{"1", "2", "3", "check"}));
    EXPECT_EQ(refs[1].note, "a8c2");
    EXPECT_TRUE(refs[1].sections.empty());
}

TEST(References, MarksAnAppend)
{
    const std::vector<xsynapse::note::Ref> refs = xsynapse::note::parse_refs("k3f9.2+");

    ASSERT_EQ(refs.size(), 1u);
    EXPECT_TRUE(refs[0].append);
    EXPECT_EQ(refs[0].sections, (std::vector<std::string>{"2"}));
}

TEST(References, RefusesWrongForms)
{
    for (const char* wrong: {"", "k3f9.", "../etc", "k3f9.3-1", "k3f9.1-500"})
        EXPECT_THROW((void)xsynapse::note::parse_refs(wrong), utils::exception::IException) << wrong;
}

TEST(Links, ReadsTargetsSectionsAndTexts)
{
    const std::vector<xsynapse::note::Link> links = xsynapse::note::links_of(
        "see [[Kill by PID]], [[k3f9.2|the check]] and [[Traps#shell]]\n`[[not a link]]`\n```\n[[nor this]]\n```\n");

    ASSERT_EQ(links.size(), 3u);
    EXPECT_EQ(links[0].target, "Kill by PID");
    EXPECT_EQ(links[1].target, "k3f9");
    EXPECT_EQ(links[1].section, "2");
    EXPECT_EQ(links[1].text, "the check");
    EXPECT_EQ(links[2].section, "shell");
}

TEST(Tags, IgnoresNumbersCodeAndHeadings)
{
    EXPECT_EQ(xsynapse::note::tags_of("# Title\nissue #12, #build and (#ci/cd) `#no` #build"),
        (std::vector<std::string>{"build", "ci/cd"}));
}

TEST(Note, SlugsAndIds)
{
    EXPECT_EQ(xsynapse::note::slug("  Kill by PID!  "), "kill-by-pid");
    EXPECT_EQ(xsynapse::note::slug("???"), "note");
    EXPECT_EQ(xsynapse::note::new_id(6).size(), 6u);
}

TEST(Note, FindsSectionsByNumberOrName)
{
    xsynapse::note::Note note;

    (void)xsynapse::note::add_section(note, "First rule");
    (void)xsynapse::note::add_section(note, "check");
    ASSERT_NE(xsynapse::note::find_section(note, "2"), nullptr);
    EXPECT_EQ(xsynapse::note::find_section(note, "2")->name, "check");
    ASSERT_NE(xsynapse::note::find_section(note, "first-rule"), nullptr);
    EXPECT_EQ(xsynapse::note::find_section(note, "9"), nullptr);
}

TEST(Note, TakesTheCapitalLines)
{
    xsynapse::note::Section section;

    section.brief = "a: 1\n!never\nb: 2\n!always";
    EXPECT_EQ(xsynapse::note::capital_lines(section), "!never\n!always");
}
