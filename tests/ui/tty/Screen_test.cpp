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
##  @file Screen_test.cpp

File Description:
##  The terminal interface drawn in a grid, driven by keys
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/ui/tty/Screen.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <memory>
#include <chrono>

struct Terminal {
    xsynapse::test::World world;
    std::string first = world.note("", "First", "about [[Second]]");
    std::string second = world.note("ideas", "Second", "a thought");
    xsynapse::agent::Service service{world.library()};
    xsynapse::tty::Screen screen{service, {}, x::term::dark_theme(), false};

    Terminal(void) {(void)this->settle();};
    // What the threads build is taken, then what that asked in turn; true: the last part brought something
    bool settle(void)
    {
        this->screen.wait();
        (void)this->screen.poll(std::chrono::steady_clock::now());
        this->screen.wait();
        return this->screen.poll(std::chrono::steady_clock::now());
    };
    void press(const std::string& key) {this->screen.handle(*x::term::parse_key(key));};
    std::string shown(const int cols = 120)
    {
        x::term::Grid grid({cols, 30});
        (void)this->screen.draw(grid);
        return grid.plain();
    }
};

TEST(TtyScreen, ShowsTheTreeThenTheNoteChosen)
{
    Terminal terminal;

    EXPECT_NE(terminal.shown().find("ideas"), std::string::npos);
    terminal.screen.open("work", terminal.first);
    EXPECT_EQ(terminal.screen.shown(), terminal.first);
    EXPECT_NE(terminal.shown().find("about Second"), std::string::npos);
    // The panel of links names the note linked
    EXPECT_NE(terminal.shown().find("> Second"), std::string::npos);
}

TEST(TtyScreen, SpeaksTheLanguageGiven)
{
    xsynapse::test::World world;
    (void)world.note("", "First", "text");
    xsynapse::agent::Service service{world.library()};
    xsynapse::tty::Screen screen{service, {}, x::term::dark_theme(), false, x::design::Language::Fr};
    x::term::Grid grid({120, 30});

    (void)screen.draw(grid);
    EXPECT_NE(grid.plain().find("Coffres"), std::string::npos);
    EXPECT_NE(grid.plain().find("chercher"), std::string::npos);
    screen.handle(*x::term::parse_key("?"));
    (void)screen.draw(grid);
    EXPECT_NE(grid.plain().find("Touches"), std::string::npos);
    screen.wait();
}

TEST(TtyScreen, FollowsALinkAndComesBack)
{
    Terminal terminal;

    terminal.screen.open("work", terminal.first);
    terminal.press("tab");
    terminal.press("enter");
    EXPECT_EQ(terminal.screen.shown(), terminal.second);
    terminal.press("backspace");
    EXPECT_EQ(terminal.screen.shown(), terminal.first);
}

TEST(TtyScreen, DeletesOnlyOnceConfirmed)
{
    Terminal terminal;

    terminal.screen.open("work", terminal.first);
    terminal.press("d");
    terminal.press("escape");
    EXPECT_EQ(terminal.screen.shown(), terminal.first);
    terminal.press("d");
    terminal.press("y");
    EXPECT_TRUE(terminal.screen.shown().empty());
    EXPECT_NE(terminal.shown().find("trash"), std::string::npos);
}

TEST(TtyScreen, EditGivesTheSourceAndSavesWhatComesBack)
{
    Terminal terminal;

    terminal.screen.open("work", terminal.first);
    terminal.press("e");
    ASSERT_TRUE(terminal.screen.editing());
    const std::optional<xsynapse::tty::Edited> edited = terminal.screen.takeEdit();
    ASSERT_TRUE(edited);
    EXPECT_FALSE(terminal.screen.editing());
    terminal.screen.save(*edited, edited->source + "\nmore of it\n");
    EXPECT_NE(terminal.shown().find("saved"), std::string::npos);
    EXPECT_THROW(terminal.screen.save(*edited, edited->source + "\nlate\n"), utils::exception::IException);
}

TEST(TtyScreen, GraphAndNarrowTerminalStillDraw)
{
    Terminal terminal;

    terminal.screen.open("work", terminal.first);
    terminal.press("g");
    EXPECT_NE(terminal.shown().find("depth 1"), std::string::npos);
    EXPECT_FALSE(terminal.shown(40).empty());
    terminal.press("q");
    EXPECT_TRUE(terminal.screen.done());
}

TEST(TtyScreen, SearchesOnItsOwnThreadAndShowsTheHits)
{
    Terminal terminal;
    const std::chrono::steady_clock::time_point later = std::chrono::steady_clock::now() + std::chrono::seconds(1);

    terminal.press("/");
    for (const char* key: {"t", "h", "o", "u", "g", "h", "t"})
        terminal.press(key);
    EXPECT_TRUE(terminal.screen.poll(later)); // asked
    terminal.screen.wait();
    EXPECT_TRUE(terminal.screen.poll(later)); // answered
    EXPECT_NE(terminal.shown().find("a thought"), std::string::npos);
    EXPECT_FALSE(terminal.screen.poll(later));
}

TEST(TtyScreen, SettlesTheGraphOffTheThreadThatDraws)
{
    Terminal terminal;

    terminal.screen.open("work", terminal.first);
    terminal.press("g");
    // Built off this thread, then settled off it: two things to take
    EXPECT_TRUE(terminal.settle());
    EXPECT_NE(terminal.shown().find("depth 1"), std::string::npos);
}

TEST(TtyScreen, SelectsANewNoteOnceTheTreeHasIt)
{
    Terminal terminal;
    const std::string third = terminal.world.note("", "Third", "late");

    EXPECT_FALSE(terminal.screen.reach("nothing of this name"));
    // Written beside the screen: not in its index before a scan
    for (const std::unique_ptr<xsynapse::index::Index>& index: terminal.service.indexes())
        (void)index->refresh();
    EXPECT_TRUE(terminal.screen.reach("Third"));
    EXPECT_EQ(terminal.screen.shown(), third);
    terminal.screen.reload();
    (void)terminal.settle();
    EXPECT_NE(terminal.shown().find("Third"), std::string::npos);
}
