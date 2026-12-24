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
##  @file gui.cpp

File Description:
##  The window of xsynapse
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/settings/Settings.hpp"
#include "xsynapse/ui/gui/MainWindow.hpp"
#include "xsynapse/core/version.hpp"
#include "xsynapse/ui/gui/gui.hpp"
#include <x/ui/widgets/keyboard.hpp>
#include <x/ui/theme/Theme.hpp>
#include <x/design/colors.hpp>
#include <QApplication>
#include <iostream>

int xsynapse::gui::run(const std::string& program, const xsynapse::vault::Places& places, const std::string& note)
{
    // Qt keeps the addresses as long as the application lives
    std::string name = program;
    char* argv[] = {name.data(), nullptr};
    int argc = 1;
    QApplication app(argc, argv);
    x::design::Mode mode = x::design::Mode::Auto;

    QApplication::setApplicationName("xsynapse");
    QApplication::setApplicationVersion(XSYNAPSE_VERSION);
    QApplication::setDesktopFileName("xsynapse");
    try {
        mode = x::design::parse_mode(xsynapse::settings::load_settings(places.config).theme);
    } catch (const utils::exception::IException& e) {
        std::cerr << "xsynapse: " << e.info() << std::endl;
    }
    x::ui::Theme::apply(app, mode);
    x::ui::install_keyboard(app);
    xsynapse::gui::MainWindow window(places);
    window.show();
    if (!window.ensureVault()) return OK;
    if (!note.empty()) {
        window.catchUp();
        window.follow(note);
    }
    return QApplication::exec();
}
