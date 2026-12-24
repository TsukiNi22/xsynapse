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
##  @file Sidebar_test.cpp

File Description:
##  Tests of the tree of the notes: filters, selection, folded folders
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/browse/browse.hpp"
#include "xsynapse/core/agent/Service.hpp"
#include "xsynapse/ui/gui/Sidebar.hpp"
#include "support.hpp"
#include "widgets.hpp"
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <vector>

// The tree of two notes: "zeta" at the top, "alpha" in work/deep
class SidebarTest: public ::testing::Test {
    protected:
        xsynapse::test::Widgets _widgets;
        xsynapse::test::World _world;
        std::unique_ptr<xsynapse::agent::Service> _service;
        std::unique_ptr<xsynapse::gui::Sidebar> _sidebar;
        std::vector<std::string> _opened; // "vault/path"
        std::string _zeta;
        std::string _alpha;

        inline void fill_(void)                          {this->_sidebar->setTree(xsynapse::browse::tree_of(this->_service->indexes()), xsynapse::browse::tags_of(this->_service->indexes()));};
        _nodiscard inline QTreeWidget* tree_(void) const {return this->_sidebar->findChild<QTreeWidget*>();};

        _nodiscard QTreeWidgetItem* item_(const char* name) const
        {
            const QList<QTreeWidgetItem*> found = this->tree_()->findItems(name, Qt::MatchExactly | Qt::MatchRecursive);

            return found.isEmpty() ? nullptr : found.front();
        }

        void SetUp(void) override
        {
            this->_zeta = this->_world.note("", "zeta", "one #idea");
            this->_alpha = this->_world.note("work/deep", "alpha", "two #todo");
            this->_service = std::make_unique<xsynapse::agent::Service>(this->_world.library());
            this->_service->sync();
            this->_sidebar = std::make_unique<xsynapse::gui::Sidebar>(this->_widgets.texts,
                [this](const std::string& vault, const std::string& path) {this->_opened.push_back(vault + "/" + path);});
            this->fill_();
        }
};

TEST_F(SidebarTest, ShowsVaultFoldersAndNotes)
{
    ASSERT_EQ(this->tree_()->topLevelItemCount(), 1);
    EXPECT_EQ(this->tree_()->topLevelItem(0)->text(0), "work");
    ASSERT_NE(this->item_("zeta"), nullptr);
    ASSERT_NE(this->item_("alpha"), nullptr);
    EXPECT_EQ(this->item_("alpha")->parent()->text(0), "deep");
}

TEST_F(SidebarTest, ClickOpensNotesAndNotFolders)
{
    this->tree_()->itemClicked(this->item_("deep"), 0);
    EXPECT_TRUE(this->_opened.empty());

    this->tree_()->itemClicked(this->item_("alpha"), 0);
    ASSERT_EQ(this->_opened.size(), 1U);
    EXPECT_EQ(this->_opened.front(), "work/" + this->_alpha);
}

TEST_F(SidebarTest, PlaceIsTheFolderOfTheSelection)
{
    this->_sidebar->select("work", this->_alpha);

    const xsynapse::gui::Place place = this->_sidebar->place();
    EXPECT_EQ(place.vault, "work");
    EXPECT_EQ(place.folder, "work/deep");
}

TEST_F(SidebarTest, TextFilterKeepsTheFoldersOfAHit)
{
    this->_sidebar->findChild<QLineEdit*>()->setText("ALP");

    EXPECT_TRUE(this->item_("zeta")->isHidden());
    EXPECT_FALSE(this->item_("alpha")->isHidden());
    EXPECT_FALSE(this->item_("deep")->isHidden());
}

TEST_F(SidebarTest, TagFilterSurvivesANewTree)
{
    QComboBox* tags = this->_sidebar->findChild<QComboBox*>();

    tags->setCurrentIndex(tags->findData("idea"));
    this->fill_();

    EXPECT_EQ(tags->currentData().toString(), "idea");
    EXPECT_FALSE(this->item_("zeta")->isHidden());
    EXPECT_TRUE(this->item_("alpha")->isHidden());
}

TEST_F(SidebarTest, FoldedFolderAndSelectionSurviveANewTree)
{
    this->_sidebar->select("work", this->_zeta);
    this->item_("deep")->setExpanded(false);
    this->fill_();

    EXPECT_FALSE(this->item_("deep")->isExpanded());
    ASSERT_NE(this->tree_()->currentItem(), nullptr);
    EXPECT_EQ(this->tree_()->currentItem()->text(0), "zeta");
}
