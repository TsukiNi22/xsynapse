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
##  @file tty_test.cpp

File Description:
##  The rows of the tree, the lines of a note, the braille dots and the neighbours
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/ui/tty/neighbourhood.hpp"
#include "xsynapse/core/agent/Service.hpp"
#include "xsynapse/ui/tty/markdown.hpp"
#include "xsynapse/ui/tty/Braille.hpp"
#include "xsynapse/ui/tty/tree.hpp"
#include "xsynapse/ui/tty/run.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <string_view>
#include <functional>
#include <optional>
#include <string>
#include <vector>

TEST(TtyTree, ClosedFoldersHideWhatIsBelow)
{
    xsynapse::browse::Folder vault;
    xsynapse::browse::Folder below;
    xsynapse::index::NoteInfo note;

    note.path = "ideas/one.syn";
    note.title = "One";
    below.name = "ideas";
    below.vault = "work";
    below.path = "ideas";
    below.notes.push_back(note);
    vault.name = "work";
    vault.vault = "work";
    vault.folders.push_back(below);

    const std::vector<xsynapse::tty::TreeRow> all = xsynapse::tty::tree_rows({vault}, {});
    ASSERT_EQ(all.size(), 3u);
    EXPECT_EQ(all[2].path, "ideas/one.syn");
    EXPECT_EQ(all[2].depth, 2u);
    EXPECT_EQ(xsynapse::tty::row_text(all[1], false), "  - ideas");
    const std::vector<xsynapse::tty::TreeRow> shut = xsynapse::tty::tree_rows({vault}, {"work/ideas"});
    ASSERT_EQ(shut.size(), 2u);
    EXPECT_FALSE(shut[1].open);
}

TEST(TtyMarkdown, HeadingsCodeAndLinks)
{
    const std::vector<xsynapse::tty::Line> lines = xsynapse::tty::render_markdown(
        "# Title\n\n- see [that](xsynapse:other) **now**\n```\nint **x;\n```\n---\n", 40, false);

    ASSERT_EQ(lines.size(), 5u);
    EXPECT_EQ(lines[0].text, "Title");
    EXPECT_TRUE(lines[0].bold);
    EXPECT_EQ(lines[2].text, "- see that now");
    EXPECT_EQ(lines[3].text, "int **x;");
    EXPECT_EQ(lines[4].text, std::string(40, '-'));
    EXPECT_TRUE(xsynapse::tty::render_markdown("text", 0, true).empty());
}

TEST(TtyMarkdown, ABracketAloneIsKept)
{
    EXPECT_EQ(xsynapse::tty::plain_inline("a [b] c"), "a [b] c");
    EXPECT_EQ(xsynapse::tty::plain_inline("[a](b"), "[a](b");
}

TEST(TtyBraille, DotsOfACell)
{
    xsynapse::tty::Braille canvas(2, 1);

    EXPECT_EQ(canvas.at(0, 0), U' ');
    canvas.line(0, 0, 3, 0);
    EXPECT_EQ(canvas.at(0, 0), static_cast<char32_t>(0x2809));
    EXPECT_EQ(canvas.at(1, 0), static_cast<char32_t>(0x2809));
    // Outside: nothing happens
    canvas.set(-1, 0);
    canvas.set(0, 4);
    EXPECT_EQ(canvas.at(5, 5), U' ');
}

TEST(TtyNeighbourhood, TreeFromTheNoteAndAnEmptyOneWhenUnknown)
{
    xsynapse::test::World world;
    const std::string first = world.note("", "First", "to [[Second]]");
    (void)world.note("", "Second", "to [[Third]]");
    (void)world.note("", "Third", "alone");
    xsynapse::agent::Service service{world.library()};
    service.sync();

    const xsynapse::tty::Neighbourhood near = xsynapse::tty::neighbourhood(service.indexes(), "work", first, 2, false);
    ASSERT_EQ(near.tree.size(), 3u);
    EXPECT_EQ(near.tree[0].text, "First");
    EXPECT_EQ(near.tree[1].text, "`- Second");
    EXPECT_EQ(near.tree[2].text, "   `- Third");
    EXPECT_EQ(near.positions.size(), near.graph.nodes.size());
    EXPECT_TRUE(xsynapse::tty::neighbourhood(service.indexes(), "work", "none.syn", 2, false).tree.empty());
}

TEST(TtyEditor, VisualThenEditorThenTheSystemOne)
{
    const x::app::Environment both = [](std::string_view name) -> std::optional<std::string> {
        return name == "VISUAL" ? "code -w" : "nano";
    };
    const x::app::Environment none = [](std::string_view) -> std::optional<std::string> {return std::nullopt;};
    const std::function<bool(std::string_view)> all = [](std::string_view) {return true;};
    const std::function<bool(std::string_view)> nothing = [](std::string_view) {return false;};

    EXPECT_EQ(xsynapse::tty::editor_command(both, all, false), (std::vector<std::string>{"code", "-w"}));
    EXPECT_EQ(xsynapse::tty::editor_command(none, all, false), std::vector<std::string>{"nano"});
    EXPECT_EQ(xsynapse::tty::editor_command(none, nothing, false), std::vector<std::string>{"vi"});
    EXPECT_EQ(xsynapse::tty::editor_command(none, all, true), std::vector<std::string>{"notepad"});
}

TEST(TtyEditor, QuotesKeepBlanksAndNothingElseIsRead)
{
    const x::app::Environment quoted = [](std::string_view name) -> std::optional<std::string> {
        if (name == "VISUAL") return "  ";
        return "\"/opt/My Editor/bin\" --wait '' $HOME;true";
    };
    const std::function<bool(std::string_view)> nothing = [](std::string_view) {return false;};

    EXPECT_EQ(xsynapse::tty::editor_command(quoted, nothing, false),
        (std::vector<std::string>{"/opt/My Editor/bin", "--wait", "", "$HOME;true"}));
}
