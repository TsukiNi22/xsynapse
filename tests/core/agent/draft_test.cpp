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
##  @file draft_test.cpp

File Description:
##  Tests of the text written by an agent
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/agent/draft.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

TEST(Draft, ReadsTitleTagsAndSections)
{
    const xsynapse::agent::Draft draft = xsynapse::agent::parse_draft(
        "# Kill by PID #shell #rule\n== rule\nsignal: exact PID\n++\nwhy it matters\n== trap\npkill: never\n");

    EXPECT_EQ(draft.title, "Kill by PID");
    EXPECT_EQ(draft.tags, (std::vector<std::string>{"shell", "rule"}));
    ASSERT_EQ(draft.parts.size(), 2u);
    EXPECT_EQ(draft.parts[0].name, "rule");
    EXPECT_EQ(draft.parts[0].brief, "signal: exact PID");
    EXPECT_EQ(draft.parts[0].detail, "why it matters");
    EXPECT_EQ(draft.parts[1].brief, "pkill: never");
}

TEST(Draft, MarksInsideACodeBlockAreText)
{
    const xsynapse::agent::Draft draft = xsynapse::agent::parse_draft("```\n== not a section\n++\n```\n");

    ASSERT_EQ(draft.parts.size(), 1u);
    EXPECT_EQ(draft.parts[0].brief, "```\n== not a section\n++\n```");
    EXPECT_TRUE(draft.parts[0].detail.empty());
}

TEST(Draft, RefusesNothing)
{
    EXPECT_THROW((void)xsynapse::agent::parse_draft("\n  \n"), utils::exception::IException);
}
