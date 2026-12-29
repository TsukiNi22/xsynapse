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
##  @file MainWindow.hpp

File Description:
##  The window: folders, the note or the graph, and what is around
\**************************************************************/

#ifndef MAINWINDOW_H
    #define MAINWINDOW_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "../../core/settings/Settings.hpp" // xsynapse::settings::load_settings
    #include "../../core/agent/Refresher.hpp"   // xsynapse::agent::Refresher
    #include "../../core/agent/Builder.hpp"     // xsynapse::agent::Builder
    #include "../../core/agent/Service.hpp"     // xsynapse::agent::Service
    #include "../../core/agent/Seeker.hpp"      // xsynapse::agent::Seeker
    #include "LinksPanel.hpp"                   // xsynapse::gui::LinksPanel
    #include "GraphPage.hpp"                    // xsynapse::gui::GraphPage
    #include "NotePane.hpp"                     // xsynapse::gui::NotePane
    #include "Sidebar.hpp"                      // xsynapse::gui::Sidebar
    #include "Palette.hpp"                      // xsynapse::gui::Palette
    #include <x/design/Texts.hpp>               // x::design::Texts
    #include <QStackedWidget>                   // QStackedWidget
    #include <QCloseEvent>                      // QCloseEvent
    #include <QSplitter>                        // QSplitter
    #include <functional>                       // std::function
    #include <QTabBar>                          // QTabBar
    #include <QWidget>                          // QWidget
    #include <QTimer>                           // QTimer
    #include <memory>                           // std::unique_ptr
    #include <string>                           // std::string
    #include <vector>                           // std::vector

    //----------------------------------------------------------------//
    /* CLASS */

namespace xsynapse::gui { // namespace start

class MainWindow: public QWidget {
    private:
        xsynapse::vault::Places _places;
        x::design::Texts _texts;
        std::unique_ptr<xsynapse::agent::Service> _service;
        xsynapse::gui::Sidebar* _sidebar = nullptr;
        QStackedWidget* _stack = nullptr;
        xsynapse::gui::NotePane* _pane = nullptr;
        xsynapse::gui::GraphPage* _graph = nullptr;
        xsynapse::gui::LinksPanel* _around = nullptr;
        xsynapse::gui::Palette* _palette = nullptr;
        QTabBar* _pages = nullptr;
        QSplitter* _columns = nullptr;
        QTimer _watch;          // the disk, then the commits
        unsigned _ticks = 0;
        std::string _commitError; // told once
        std::string _scanError;   // told once
        std::vector<std::string> _seen; // vaults and versions of their indexes, as shown
        std::string _wanted; // a note asked at the start, not known yet
        // Last: ended first, their threads call the window
        xsynapse::agent::Seeker _seeker;
        xsynapse::agent::Refresher _refresher;
        xsynapse::agent::Builder _builder;

        // ---------- Pre-Function -------- //

        _nodiscard QWidget* topBar_(void);
        void noteActions_(void);
        void shortcuts_(void);

        /* search */
        void ask_(const std::string& query, const std::string& mode);
        void answered_(void); // on the thread of the window

        /* state */
        void reload_(void);  // the vaults and the settings read again
        void scanned_(void); // the indexes brought up to date; on the thread of the window
        _nodiscard bool moved_(void); // an index was written by another connection since the last call
        void views_(void);   // after a change of the notes
        void built_(void);   // what the builder made is shown; on the thread of the window
        void watch_(void);
        void commit_(void);  // what the vaults ask to be committed by itself
        void open_(const std::string& vault, const std::string& path);
        void page_(const int page);
        void guard_(const std::function<void(void)>& action); // what goes wrong is shown
        _nodiscard xsynapse::index::Index* indexOf_(const std::string& vault) const;

        /* actions */
        void newNote_(void);
        void rename_(void);
        void move_(void);
        void delete_(void);
        void history_(void);
        void trash_(void);

        // ------------ Function ---------- //

        _nodiscard inline std::string author_(void) const {return xsynapse::settings::load_settings(this->_places.config).author;};

    protected:

        // ---------- Pre-Function -------- //

        // Unsaved text asked about first, then the size of the window kept for the next start
        void closeEvent(QCloseEvent* event) override;

    public:

        // ---------- Pre-Function -------- //

        // A first vault asked when there is none; false: refused
        _nodiscard bool ensureVault(void);
        void follow(const std::string& target); // a [[link]], an id or a title
        // A note asked at the start: at once when known, else when the disk is read
        void reach(const std::string& note);

        // ---------- Constructor --------- //

        explicit MainWindow(const xsynapse::vault::Places& places);
};

} // namespace end

#endif /* MAINWINDOW_H */
