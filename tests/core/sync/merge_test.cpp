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
##  @file merge_test.cpp

File Description:
##  Tests of the merge of two versions of one note
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/sync/merge.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

static xsynapse::note::Note note_of(const std::vector<std::string>& briefs)
{
    xsynapse::note::Note note;

    note.id = "ab12";
    note.title = "t";
    for (std::size_t i = 0; i < briefs.size(); ++i)
        xsynapse::note::add_section(note, "s" + std::to_string(i)).brief = briefs[i];
    return note;
}

TEST(Merge, TakesTheSideThatChanged)
{
    const xsynapse::note::Note base = note_of({"a", "b"});
    const xsynapse::note::Note ours = note_of({"A", "b"});
    const xsynapse::note::Note theirs = note_of({"a", "B"});
    const xsynapse::sync::Merged merged = xsynapse::sync::merge_notes(&base, ours, theirs);

    ASSERT_EQ(merged.note.sections.size(), 2u);
    EXPECT_EQ(merged.note.sections[0].brief, "A");
    EXPECT_EQ(merged.note.sections[1].brief, "B");
    EXPECT_TRUE(merged.kept.empty());
}

TEST(Merge, KeepsBothWhenBothChanged)
{
    const xsynapse::note::Note base = note_of({"a"});
    const xsynapse::sync::Merged merged = xsynapse::sync::merge_notes(&base, note_of({"mine"}), note_of({"other"}));

    ASSERT_EQ(merged.note.sections.size(), 2u);
    EXPECT_EQ(merged.note.sections[0].brief, "mine");
    EXPECT_EQ(merged.note.sections[1].brief, "other");
    EXPECT_EQ(merged.note.sections[1].name, "s0 (theirs)");
    EXPECT_EQ(merged.kept.size(), 1u);
}

TEST(Merge, DeletesOnlyWhatStayedTheSame)
{
    const xsynapse::note::Note base = note_of({"a", "b"});
    xsynapse::note::Note theirs = note_of({"a", "b"});

    theirs.sections.pop_back();
    EXPECT_EQ(xsynapse::sync::merge_notes(&base, base, theirs).note.sections.size(), 1u);
    EXPECT_EQ(xsynapse::sync::merge_notes(&base, note_of({"a", "changed"}), theirs).note.sections.size(), 2u);
}

TEST(Merge, KeepsTheOtherTitleAsAnAlias)
{
    const xsynapse::note::Note base = note_of({"a"});
    xsynapse::note::Note ours = base;
    xsynapse::note::Note theirs = base;

    ours.title = "mine";
    theirs.title = "other";
    const xsynapse::sync::Merged merged = xsynapse::sync::merge_notes(&base, ours, theirs);
    EXPECT_EQ(merged.note.title, "mine");
    EXPECT_EQ(merged.note.aliases, std::vector<std::string>{"other"});
    EXPECT_EQ(merged.kept.size(), 1u);
}

TEST(Merge, AddsAndRemovesTheWordsOfBothSides)
{
    xsynapse::note::Note base = note_of({"a"});
    base.tags = {"a", "b"};
    xsynapse::note::Note ours = base;
    xsynapse::note::Note theirs = base;

    ours.tags = {"a", "b", "c"};
    theirs.tags = {"a", "d"};
    EXPECT_EQ(xsynapse::sync::merge_notes(&base, ours, theirs).note.tags, (std::vector<std::string>{"a", "c", "d"}));
}

TEST(Merge, TellsWhatTheNewestLeftOut)
{
    const xsynapse::note::Note base = note_of({"a"});
    xsynapse::note::Note ours = note_of({"mine"});
    xsynapse::note::Note theirs = note_of({"other"});

    ours.edited = "2026-01-01T00:00Z";
    theirs.edited = "2026-02-01T00:00Z";
    const xsynapse::sync::Merged merged = xsynapse::sync::merge_notes(&base, ours, theirs, true);
    ASSERT_EQ(merged.note.sections.size(), 1u);
    EXPECT_EQ(merged.note.sections[0].brief, "other");
    EXPECT_EQ(merged.older.size(), 1u);
}

TEST(Merge, LosesNothingWhenANumberIsThereTwice)
{
    const xsynapse::note::Note base = note_of({"a"});
    xsynapse::note::Note ours = base;
    xsynapse::note::Section twin = ours.sections.front();

    twin.brief = "written under the same number";
    ours.sections.push_back(twin);
    const xsynapse::sync::Merged merged = xsynapse::sync::merge_notes(&base, ours, base);
    ASSERT_EQ(merged.note.sections.size(), 2u);
    EXPECT_EQ(merged.note.sections[1].brief, "written under the same number");
}
