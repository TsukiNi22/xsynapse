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
##  @file widgets.hpp

File Description:
##  The Qt application of the window tests, offscreen, and who answers their questions
\**************************************************************/

#ifndef WIDGETS_H
    #define WIDGETS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "xsynapse/ui/gui/texts.hpp" // xsynapse::gui::add_texts
    #include <x/design/Texts.hpp>        // x::design::Texts
    #include <gtest/gtest.h>             // testing::Environment
    #include <QApplication>              // QApplication
    #include <QPushButton>               // QPushButton
    #include <QTimer>                    // QTimer
    #include <memory>                    // std::unique_ptr

    //----------------------------------------------------------------//
    /* FUNCTION */

namespace xsynapse::test { // namespace start

inline std::unique_ptr<QApplication> application;

// Destroyed when the tests end: left to the exit, it would clean the caches of Qt already destroyed there
class Closing: public testing::Environment {
    public:

        void TearDown(void) override {application.reset();};
};

inline const testing::Environment* const closing = testing::AddGlobalTestEnvironment(new Closing);

// One application for every test of the binary, without a display
inline void start_application(void)
{
    static int argc = 1;
    static char name[] = "unit_tests";
    static char* argv[] = {name, nullptr};

    if (QCoreApplication::instance() != nullptr) return;
    (void)qputenv("QT_QPA_PLATFORM", "offscreen");
    application = std::make_unique<QApplication>(argc, argv);
}

    //----------------------------------------------------------------//
    /* CLASS */

// The texts of the window, with the application started: a widget can be made after it
class Widgets {
    public:
        x::design::Texts texts;

        // ---------- Constructor --------- //

        explicit Widgets(const x::design::Language language = x::design::Language::En): texts{language}
        {
            start_application();
            xsynapse::gui::add_texts(this->texts);
        }
};

// Clicks a button of the next question asked, by its object name: "yes" or "no"
class Answering {
    private:
        QTimer _timer;
        bool _asked = false;

    public:

        // ------------ Function ---------- //

        _nodiscard inline bool asked(void) const {return this->_asked;};

        // ---------- Constructor --------- //

        explicit Answering(const char* button)
        {
            QObject::connect(&this->_timer, &QTimer::timeout, &this->_timer, [this, button]() {
                QWidget* box = QApplication::activeModalWidget();
                if (box == nullptr || box->objectName() != "confirm") return;
                this->_asked = true;
                this->_timer.stop();
                box->findChild<QPushButton*>(button)->click();
            });
            this->_timer.start(5);
        }
};

} // namespace end

#endif /* WIDGETS_H */
