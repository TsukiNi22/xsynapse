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
##  @file texts_test.cpp

File Description:
##  Tests of the texts of the window
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "widgets.hpp"
#include <gtest/gtest.h>

TEST(GuiTexts, BothLanguages)
{
    const xsynapse::test::Widgets english;
    const xsynapse::test::Widgets french(x::design::Language::Fr);

    EXPECT_EQ(english.texts.get("search"), "Search");
    EXPECT_EQ(french.texts.get("search"), "Rechercher");
    EXPECT_EQ(french.texts.get("graph"), "Graphe");
}

TEST(GuiTexts, NamePutInItsPlace)
{
    const xsynapse::test::Widgets widgets;

    EXPECT_EQ(widgets.texts.get("delete.text", {{"name", "alpha"}}), "\"alpha\" goes to the trash of the vault.");
}
