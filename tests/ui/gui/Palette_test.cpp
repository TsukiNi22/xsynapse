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
##  @file Palette_test.cpp

File Description:
##  Tests of the search box: what it asks, late and failed answers
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/ui/gui/Palette.hpp"
#include "widgets.hpp"
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <vector>

class PaletteTest: public ::testing::Test {
    protected:
        xsynapse::test::Widgets _widgets;
        std::vector<std::string> _asked;  // the queries, "" is a cancel
        std::vector<std::string> _opened; // "vault/path"
        std::unique_ptr<xsynapse::gui::Palette> _palette;

        _nodiscard inline QLineEdit* query_(void) const  {return this->_palette->findChild<QLineEdit*>();};
        _nodiscard inline QListWidget* hits_(void) const {return this->_palette->findChild<QListWidget*>();};

        void type_(const char* query) // and return pressed before the delay ends
        {
            this->query_()->setText(query);
            this->query_()->returnPressed();
        }

        _nodiscard static xsynapse::agent::Answer found_(void)
        {
            xsynapse::agent::Answer answer;
            xsynapse::search::Hit hit;

            hit.vault = "work";
            hit.path = "a.md";
            hit.title = "a";
            answer.results.hits.push_back(hit);
            return answer;
        }

        void SetUp(void) override
        {
            this->_palette = std::make_unique<xsynapse::gui::Palette>(this->_widgets.texts,
                [this](const std::string& query, const std::string&) {this->_asked.push_back(query);},
                [this](const std::string& vault, const std::string& path) {this->_opened.push_back(vault + "/" + path);},
                nullptr);
            this->_palette->ask();
            this->_asked.clear();
        }
};

TEST_F(PaletteTest, ReturnBeforeTheAnswerOpensItsFirstHit)
{
    this->type_("  alpha ");
    ASSERT_EQ(this->_asked, std::vector<std::string>{"alpha"});
    EXPECT_TRUE(this->_opened.empty());

    this->_palette->answer(found_());

    EXPECT_EQ(this->_opened, std::vector<std::string>{"work/a.md"});
    EXPECT_EQ(this->_asked.size(), 1U); // answered: nothing to cancel on close
}

TEST_F(PaletteTest, ClosedWhileWaitingCancelsAndIgnoresTheAnswer)
{
    this->type_("alpha");
    this->_palette->reject();
    this->_palette->answer(found_());

    EXPECT_EQ(this->_asked, (std::vector<std::string>{"alpha", ""}));
    EXPECT_EQ(this->hits_()->count(), 0);
    EXPECT_TRUE(this->_opened.empty());
}

TEST_F(PaletteTest, ErrorOfTheSearchIsShown)
{
    xsynapse::agent::Answer answer;

    answer.error = "bad pattern";
    this->type_("/(/");
    this->_palette->answer(answer);

    EXPECT_TRUE(this->_palette->findChild<QLabel*>()->text().contains("bad pattern"));
    EXPECT_TRUE(this->_opened.empty());
}
