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
##  @file settings_test.cpp

File Description:
##  Tests of the settings
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/settings/Settings.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <string>

TEST(Settings, DefaultsThenKept)
{
    xsynapse::test::World world;
    xsynapse::settings::Settings settings = xsynapse::settings::load_settings(world.places().config);

    EXPECT_EQ(settings.hits, 5u);
    EXPECT_FALSE(settings.vectors.enabled);
    xsynapse::settings::set_setting(settings, "hits", "8");
    xsynapse::settings::set_setting(settings, "vectors.model", "small");
    xsynapse::settings::save_settings(world.places().config, settings);

    const xsynapse::settings::Settings again = xsynapse::settings::load_settings(world.places().config);
    EXPECT_EQ(xsynapse::settings::setting(again, "hits"), "8");
    EXPECT_EQ(xsynapse::settings::setting(again, "vectors.model"), "small");
}

TEST(Settings, RefusesWhatIsNoValue)
{
    xsynapse::settings::Settings settings;

    EXPECT_THROW(xsynapse::settings::set_setting(settings, "hits", "0"), utils::exception::IException);
    EXPECT_THROW(xsynapse::settings::set_setting(settings, "hits", "5x"), utils::exception::IException);
    EXPECT_THROW(xsynapse::settings::set_setting(settings, "mode", "magic"), utils::exception::IException);
    EXPECT_THROW(xsynapse::settings::set_setting(settings, "vectors.url", "file:///etc"), utils::exception::IException);
    EXPECT_THROW(xsynapse::settings::set_setting(settings, "nope", "1"), utils::exception::IException);
    EXPECT_THROW((void)xsynapse::settings::setting(settings, "nope"), utils::exception::IException);
}

TEST(Settings, EveryKeyIsReadable)
{
    const xsynapse::settings::Settings settings;

    for (const std::string& key: xsynapse::settings::setting_keys())
        EXPECT_NO_THROW((void)xsynapse::settings::setting(settings, key)) << key;
}
