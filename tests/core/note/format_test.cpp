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
##  @file format_test.cpp

File Description:
##  Tests of the .syn text
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/note/format.hpp"
#include <gtest/gtest.h>
#include <string_view>
#include <algorithm>
#include <string>
#include <vector>

static constexpr std::string_view SAMPLE =
    "syn 1\n"
    "id k3f9\n"
    "title Kill by PID\n"
    "tags process trap\n"
    "made 2026-12-24T10:00Z claude\n"
    "edit 2026-12-24T11:00Z user\n"
    "@@ 1 rule\n"
    "stop: only your own processes, by exact PID\n"
    "!never: the session server\n"
    "++\n"
    "A name pattern once matched other programs.\n"
    "@@ 2 check\n"
    "ps -p <pid> before signalling\n";

TEST(Format, ReadsHeaderAndLayers)
{
    const xsynapse::note::Note note = xsynapse::note::parse(SAMPLE);

    EXPECT_EQ(note.id, "k3f9");
    EXPECT_EQ(note.title, "Kill by PID");
    EXPECT_EQ(note.tags, (std::vector<std::string>{"process", "trap"}));
    EXPECT_EQ(note.madeBy, "claude");
    EXPECT_EQ(note.editedBy, "user");
    ASSERT_EQ(note.sections.size(), 2u);
    EXPECT_EQ(note.sections[0].brief, "stop: only your own processes, by exact PID\n!never: the session server");
    EXPECT_EQ(note.sections[0].detail, "A name pattern once matched other programs.");
    EXPECT_TRUE(note.sections[1].detail.empty());
    EXPECT_EQ(note.next, 3u);
}

TEST(Format, WritesWhatItRead)
{
    EXPECT_EQ(xsynapse::note::serialize(xsynapse::note::parse(SAMPLE)), SAMPLE);
}

TEST(Format, EscapesLinesThatLookLikeMarkers)
{
    xsynapse::note::Note note;

    note.id = "abcd";
    note.title = "Markers";
    xsynapse::note::Section& section = xsynapse::note::add_section(note, "body");
    section.brief = "@@ not a section\n++\n\\ backslash";
    section.detail = "++ file";

    const xsynapse::note::Note back = xsynapse::note::parse(xsynapse::note::serialize(note));
    ASSERT_EQ(back.sections.size(), 1u);
    EXPECT_EQ(back.sections[0].brief, section.brief);
    EXPECT_EQ(back.sections[0].detail, section.detail);
}

// Only what escape_body() added is taken back: typed by hand, a backslash stays
TEST(Format, KeepsABackslashTypedByHand)
{
    const xsynapse::note::Note note = xsynapse::note::parse("syn 1\nid abcd\n@@ 1 math\n\\frac{a}{b}\n\\@@ marker\n");

    ASSERT_EQ(note.sections.size(), 1u);
    EXPECT_EQ(note.sections[0].brief, "\\frac{a}{b}\n@@ marker");
}

TEST(Format, CutsBetweenCharacters)
{
    // 1, 2, 3 and 4 bytes, then a combining accent
    const std::string text = "a\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80" "e\xCC\x81";
    const std::vector<std::size_t> starts = {0, 1, 3, 6, 10, 11, 13};

    for (std::size_t most = 0; most <= text.size(); ++most) {
        const std::string_view cut = xsynapse::note::cut_text(text, most);
        EXPECT_LE(cut.size(), most);
        EXPECT_NE(std::ranges::find(starts, cut.size()), starts.end()) << most;
    }
    EXPECT_EQ(xsynapse::note::cut_text(text, 100), text);
}

TEST(Format, KeepsTheNumbersOfRemovedSections)
{
    xsynapse::note::Note note = xsynapse::note::parse(SAMPLE);

    note.sections.pop_back();
    const xsynapse::note::Note back = xsynapse::note::parse(xsynapse::note::serialize(note));
    EXPECT_EQ(back.next, 3u);
}

TEST(Format, KeepsTheMarkOfAutomaticBriefsAndOfOutsideDetails)
{
    const xsynapse::note::Note note = xsynapse::note::parse("syn 1\nid abcd\n@@ 1 ~intro\nfacts\n++ store\n");

    ASSERT_EQ(note.sections.size(), 1u);
    EXPECT_TRUE(note.sections[0].automatic);
    EXPECT_EQ(note.sections[0].name, "intro");
    EXPECT_EQ(note.sections[0].place, xsynapse::note::Place::Packed);
}

TEST(Format, RefusesWhatIsNotANote)
{
    EXPECT_THROW((void)xsynapse::note::parse("# Markdown\n"), utils::exception::IException);
    EXPECT_THROW((void)xsynapse::note::parse("syn 1\ntitle no id\n"), utils::exception::IException);
    EXPECT_THROW((void)xsynapse::note::parse("syn 1\nid abcd\n@@ name without number\n"), utils::exception::IException);
}

TEST(Format, NeverNamesAFileAfterADevice)
{
    EXPECT_EQ(xsynapse::note::slug("Con"), "con_");
    EXPECT_EQ(xsynapse::note::slug("LPT 1"), "lpt-1");
    EXPECT_EQ(xsynapse::note::slug("lpt1"), "lpt1_");
    EXPECT_EQ(xsynapse::note::slug("Contacts"), "contacts");
    EXPECT_EQ(xsynapse::note::slug("aux"), "aux_");
}
