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
##  @file graph_test.cpp

File Description:
##  Tests of the links panel and the graph page: what is listed and shown
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/agent/Service.hpp"
#include "xsynapse/ui/gui/LinksPanel.hpp"
#include "xsynapse/ui/gui/GraphPage.hpp"
#include "support.hpp"
#include "widgets.hpp"
#include <gtest/gtest.h>
#include <memory>

// Without Q_OBJECT the view is not found by its class
static xsynapse::gui::GraphView* view_of(const QWidget& page)
{
    for (QWidget* child: page.findChildren<QWidget*>())
        if (xsynapse::gui::GraphView* view = dynamic_cast<xsynapse::gui::GraphView*>(child)) return view;
    return nullptr;
}

// "a" links to "b" and to a note that is not there
class GraphPanelsTest: public ::testing::Test {
    protected:
        xsynapse::test::Widgets _widgets;
        xsynapse::test::World _world;
        std::unique_ptr<xsynapse::agent::Service> _service;
        std::vector<std::string> _opened; // "vault/path"
        std::string _a;
        std::string _b;

        void SetUp(void) override
        {
            this->_a = this->_world.note("", "a", "see [[b]] and [[nothing]]");
            this->_b = this->_world.note("", "b", "end");
            this->_service = std::make_unique<xsynapse::agent::Service>(this->_world.library());
            this->_service->sync();
        }
};

TEST_F(GraphPanelsTest, LinksAndBacklinksOfTheShownNote)
{
    xsynapse::gui::LinksPanel panel(this->_widgets.texts,
        [this](const std::string& vault, const std::string& path) {this->_opened.push_back(vault + "/" + path);});
    const QList<QListWidget*> lists = panel.findChildren<QListWidget*>(); // links, backlinks

    panel.setIndexes(&this->_service->indexes());
    panel.show("work", this->_a);
    ASSERT_EQ(lists.size(), 2);
    ASSERT_EQ(lists[0]->count(), 2);
    EXPECT_EQ(lists[1]->count(), 0);
    EXPECT_TRUE(lists[0]->item(1)->text().contains("nothing"));

    lists[0]->itemActivated(lists[0]->item(1)); // reaches nothing
    EXPECT_TRUE(this->_opened.empty());
    lists[0]->itemActivated(lists[0]->item(0));
    EXPECT_EQ(this->_opened, std::vector<std::string>{"work/" + this->_b});

    panel.show("work", this->_b);
    EXPECT_EQ(lists[0]->count(), 0);
    ASSERT_EQ(lists[1]->count(), 1);
    EXPECT_EQ(lists[1]->item(0)->text(), "a");

    panel.show("work", "gone.md");
    EXPECT_EQ(lists[1]->count(), 0);
}

TEST_F(GraphPanelsTest, TextFilterReachesTheGraph)
{
    xsynapse::gui::GraphPage page(this->_widgets.texts);
    xsynapse::gui::GraphView* view = view_of(page);

    ASSERT_NE(view, nullptr);
    page.setIndexes(&this->_service->indexes());
    view->select("work/" + this->_a);
    EXPECT_EQ(view->accessibleDescription(), "a");

    page.findChild<QLineEdit*>()->setText("zzz");
    view->select("work/" + this->_a);
    EXPECT_TRUE(view->accessibleDescription().isEmpty());
}
