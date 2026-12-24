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
##  @file NotePane.hpp

File Description:
##  Middle column: the text of a note and, beside it, its two layers
\**************************************************************/

#ifndef NOTEPANE_H
    #define NOTEPANE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>    // _nodiscard
    #include "actions.hpp"        // xsynapse::gui::IndexOf
    #include <x/design/Texts.hpp> // x::design::Texts
    #include <QPlainTextEdit>     // QPlainTextEdit
    #include <QTextBrowser>       // QTextBrowser
    #include <QHBoxLayout>        // QHBoxLayout
    #include <functional>         // std::function
    #include <QCheckBox>          // QCheckBox
    #include <QWidget>            // QWidget
    #include <QLabel>             // QLabel
    #include <QTimer>             // QTimer
    #include <string>             // std::string

    //----------------------------------------------------------------//
    /* CLASS */

namespace xsynapse::gui { // namespace start

class NotePane: public QWidget {
    private:
        const x::design::Texts& _texts;
        xsynapse::gui::IndexOf _indexOf;
        std::function<void(const std::string& target)> _follow; // a [[link]] of the preview
        std::string _vault;
        std::string _path;   // "": nothing shown
        std::string _loaded; // the text as read
        QLabel* _title = nullptr;
        QWidget* _actions = nullptr; // enabled with a note
        QHBoxLayout* _bar = nullptr;
        QCheckBox* _brief = nullptr;
        QPlainTextEdit* _editor = nullptr;
        QTextBrowser* _preview = nullptr;
        QTimer _delay; // of the preview after a key

        // ---------- Pre-Function -------- //

        void render_(void);
        void show_(void); // the texts of the note, or the empty page

    public:

        // ---------- Pre-Function -------- //

        // False: the text in the editor is kept, the user did not agree to lose it
        bool open(const std::string& vault, const std::string& path);
        void save(const std::string& author);
        void reload(void); // from disk when the text was not touched
        _nodiscard bool discard(void); // true: nothing would be lost, or agreed
        void clear(void);

        // ------------ Function ---------- //

        _nodiscard inline bool dirty(void) const                             {return !this->_path.empty() && this->_editor->document()->isModified();};
        _nodiscard inline const std::string& vault(void) const               {return this->_vault;};
        _nodiscard inline const std::string& path(void) const                {return this->_path;};
        _nodiscard inline QHBoxLayout* bar(void) const                       {return this->_bar;}; // for the actions on the note
        inline void onFollow(std::function<void(const std::string&)> follow) {this->_follow = std::move(follow);};

        // ---------- Constructor --------- //

        NotePane(const x::design::Texts& texts, xsynapse::gui::IndexOf indexOf, QWidget* parent = nullptr);
};

} // namespace end

#endif /* NOTEPANE_H */
