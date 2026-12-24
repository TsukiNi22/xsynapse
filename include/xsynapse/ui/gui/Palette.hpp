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
##  @file Palette.hpp

File Description:
##  The search over every vault, from anywhere in the window
\**************************************************************/

#ifndef PALETTE_H
    #define PALETTE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../../core/agent/Seeker.hpp"  // xsynapse::agent::Answer
    #include "actions.hpp"                  // xsynapse::gui::OpenNote
    #include <x/design/Texts.hpp>           // x::design::Texts
    #include <QListWidget>                  // QListWidget
    #include <functional>                   // std::function
    #include <QLineEdit>                    // QLineEdit
    #include <QComboBox>                    // QComboBox
    #include <QDialog>                      // QDialog
    #include <QLabel>                       // QLabel
    #include <QTimer>                       // QTimer
    #include <string>                       // std::string

    //----------------------------------------------------------------//
    /* TYPEDEF */

namespace xsynapse::gui { // namespace start

// Asks a search, answered later by answer(); an empty query: nothing is awaited any more
using Question = std::function<void(const std::string& query, const std::string& mode)>;

    //----------------------------------------------------------------//
    /* CLASS */

class Palette: public QDialog {
    private:
        const x::design::Texts& _texts;
        xsynapse::gui::Question _question;
        xsynapse::gui::OpenNote _open;
        QLineEdit* _query = nullptr;
        QComboBox* _mode = nullptr;
        QListWidget* _hits = nullptr;
        QLabel* _message = nullptr;
        QTimer _delay; // after the last key
        bool _waiting = false; // asked, not answered yet
        bool _opening = false; // return was pressed before the hits were there

        // ---------- Pre-Function -------- //

        void run_(void);
        void accept_(void); // return in the query
        void choose_(const QListWidgetItem* item);

    protected:

        // ---------- Pre-Function -------- //

        bool eventFilter(QObject* watched, QEvent* event) override; // arrows of the query move in the hits

    public:

        // ---------- Pre-Function -------- //

        void ask(void); // shown with the last query selected
        void answer(const xsynapse::agent::Answer& answer);

        // ---------- Constructor --------- //

        Palette(const x::design::Texts& texts, xsynapse::gui::Question question, xsynapse::gui::OpenNote open, QWidget* parent);
};

} // namespace end

#endif /* PALETTE_H */
