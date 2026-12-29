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
##  @file NotePane_test.cpp

File Description:
##  Tests of the editor of a note: no typed text is lost without a yes
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/edit/operations.hpp"
#include "xsynapse/core/agent/Service.hpp"
#include "xsynapse/ui/gui/NotePane.hpp"
#include "support.hpp"
#include "widgets.hpp"
#include <gtest/gtest.h>
#include <memory>
#include <string>

class NotePaneTest: public ::testing::Test {
    protected:
        xsynapse::test::Widgets _widgets;
        xsynapse::test::World _world;
        std::unique_ptr<xsynapse::agent::Service> _service;
        std::unique_ptr<xsynapse::gui::NotePane> _pane;
        std::string _alpha;
        std::string _beta;

        _nodiscard inline xsynapse::index::Index& index_(void) const {return *this->_service->indexes().front();};
        _nodiscard inline QPlainTextEdit* editor_(void) const        {return this->_pane->findChild<QPlainTextEdit*>();};
        _nodiscard inline QString text_(void) const                  {return this->editor_()->toPlainText();};

        // As typed: the document is modified
        void replace_(const char* what, const char* by)
        {
            this->editor_()->moveCursor(QTextCursor::Start);
            ASSERT_TRUE(this->editor_()->find(what));
            this->editor_()->insertPlainText(by);
        }

        // The note changed by someone else
        void change_(const std::string& brief)
        {
            const xsynapse::vault::Vault vault = this->_world.vault();
            xsynapse::note::Note note = vault.load(this->_alpha);

            note.sections.front().brief = brief;
            vault.save(note, this->_alpha);
        }

        void SetUp(void) override
        {
            this->_alpha = this->_world.note("", "alpha", "first words");
            this->_beta = this->_world.note("", "beta", "other words");
            this->_service = std::make_unique<xsynapse::agent::Service>(this->_world.library());
            this->_service->sync();
            this->_pane = std::make_unique<xsynapse::gui::NotePane>(this->_widgets.texts,
                [this](const std::string& vault) {return vault == "work" ? &this->index_() : nullptr;});
            ASSERT_TRUE(this->_pane->open("work", this->_alpha));
        }
};

TEST_F(NotePaneTest, OpenedNoteIsNotDirty)
{
    EXPECT_TRUE(this->text_().contains("first words"));
    EXPECT_FALSE(this->_pane->dirty());
    EXPECT_FALSE(this->_pane->open("gone", this->_alpha));
}

TEST_F(NotePaneTest, SaveWritesTheTypedText)
{
    this->replace_("first words", "new words");
    ASSERT_TRUE(this->_pane->dirty());

    this->_pane->save("tester");

    EXPECT_FALSE(this->_pane->dirty());
    EXPECT_EQ(this->_world.vault().load(this->_alpha).sections.front().brief, "new words");
}

TEST_F(NotePaneTest, RefusedQuestionKeepsTheText)
{
    this->replace_("first words", "new words");
    const xsynapse::test::Answering no("no");

    EXPECT_FALSE(this->_pane->open("work", this->_beta));
    EXPECT_TRUE(no.asked());
    EXPECT_EQ(this->_pane->path(), this->_alpha);
    EXPECT_TRUE(this->text_().contains("new words"));
}

TEST_F(NotePaneTest, AcceptedQuestionOpensTheOtherNote)
{
    this->replace_("first words", "new words");
    const xsynapse::test::Answering yes("yes");

    EXPECT_TRUE(this->_pane->open("work", this->_beta));
    EXPECT_TRUE(yes.asked());
    EXPECT_TRUE(this->text_().contains("other words"));
}

TEST_F(NotePaneTest, SaveKeepsNoBreakSpacesAndSymbols)
{
    // No-break space, narrow one, euro, emoji of 4 bytes
    const std::string typed = "a\xC2\xA0: b\xE2\x80\xAF; 3 \xE2\x82\xAC \xF0\x9F\x98\x80";

    this->replace_("first words", typed.c_str());
    this->_pane->save("tester");

    EXPECT_EQ(this->_world.vault().load(this->_alpha).sections.front().brief, typed);
}

TEST_F(NotePaneTest, SaveNeverWritesOverAChangeOfSomeoneElse)
{
    this->replace_("first words", "my words");
    this->change_("their words");
    const xsynapse::test::Answering no("no");

    this->_pane->save("tester");

    EXPECT_TRUE(no.asked());
    EXPECT_TRUE(this->_pane->dirty());
    EXPECT_TRUE(this->text_().contains("my words"));
    EXPECT_EQ(this->_world.vault().load(this->_alpha).sections.front().brief, "their words");
}

TEST_F(NotePaneTest, ReloadTakesAChangeOnlyWhenNothingWasTyped)
{
    this->change_("their words");
    this->_pane->reload();
    EXPECT_TRUE(this->text_().contains("their words"));

    this->replace_("their words", "my words");
    this->change_("later words");
    this->_pane->reload();
    EXPECT_TRUE(this->text_().contains("my words"));
}

TEST_F(NotePaneTest, ReloadEmptiesThePaneOfADeletedNote)
{
    xsynapse::edit::delete_note(this->index_(), this->_alpha);
    this->_pane->reload();

    EXPECT_TRUE(this->_pane->path().empty());
    EXPECT_TRUE(this->text_().isEmpty());
}
