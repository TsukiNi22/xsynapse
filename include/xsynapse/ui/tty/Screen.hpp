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
##  @file Screen.hpp

File Description:
##  The terminal interface: tree, note, links, the graph around, the search box
\**************************************************************/

#ifndef SCREEN_H
    #define SCREEN_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _cold, _nodiscard
    #include "../../core/agent/Builder.hpp" // xsynapse::agent::Builder
    #include "../../core/browse/browse.hpp" // xsynapse::browse::Folder
    #include "../../core/agent/Seeker.hpp"  // xsynapse::agent::Seeker
    #include "../../core/graph/Solver.hpp"  // xsynapse::graph::Solver
    #include "../../core/note/Note.hpp"     // xsynapse::note::Note
    #include "neighbourhood.hpp"            // xsynapse::tty::Neighbourhood
    #include "markdown.hpp"                 // xsynapse::tty::Line
    #include "Finder.hpp"                   // xsynapse::tty::Finder
    #include "tree.hpp"                     // xsynapse::tty::TreeRow
    #include <x/term/tui/widget/Dialog.hpp> // x::term::Dialog
    #include <x/term/tui/theme/Theme.hpp>   // x::term::Theme
    #include <x/term/tui/widget/List.hpp>   // x::term::List
    #include <x/term/grid/Grid.hpp>         // x::term::Grid, Point, Rect
    #include <x/design/Texts.hpp>           // x::design::Texts, Language
    #include <string_view>                  // std::string_view
    #include <optional>                     // std::optional
    #include <cstddef>                      // std::size_t
    #include <utility>                      // std::pair
    #include <string>                       // std::string
    #include <vector>                       // std::vector
    #include <set>                          // std::set

    //----------------------------------------------------------------//
    /* ENUM */

namespace xsynapse::tty { // namespace start

enum class Pane {
    Tree,
    Note,
    Side, // links, or the tree of neighbours with the graph
};
// What the open dialog is for
enum class Ask {
    Nothing,
    New,
    Rename,
    Move,
    Delete,
    Help,
};

    //----------------------------------------------------------------//
    /* STRUCT */

// One line of the panel of links
struct LinkRow {
    std::string path; // "": no such note
    std::string title;
    bool back = false; // a note that links here
};
// The note to open in the editor of the person
struct Edited {
    std::string vault;
    std::string path;
    std::string source; // as loaded
};

    //----------------------------------------------------------------//
    /* CLASS */

class Screen {
    private:
        xsynapse::agent::Service& _service;
        xsynapse::agent::Actor _actor;
        x::term::Theme _theme;
        bool _unicode;
        x::design::Texts _texts; // in the language of the person
        // The tree
        std::vector<xsynapse::browse::Folder> _vaults; // as last built
        std::optional<std::pair<std::string, std::string>> _reveal; // <vault, path> to select once in the tree
        std::vector<xsynapse::tty::TreeRow> _rows;
        std::set<std::string> _closed;
        x::term::List _tree;
        // The note shown
        std::string _vault;
        std::string _path;
        std::optional<xsynapse::note::Note> _note;
        std::vector<std::pair<std::string, std::string>> _past; // <vault, path> seen before
        bool _detail = false;
        std::size_t _scroll = 0;
        std::size_t _lineCount = 0; // of the last draw
        std::size_t _page = 1;      // rows of the note shown
        std::optional<unsigned> _section; // to scroll to at the next draw
        // The side panel
        std::vector<xsynapse::tty::LinkRow> _links;
        x::term::List _side;
        bool _graph = false;
        unsigned _depth = 1;
        xsynapse::tty::Neighbourhood _near;
        // Over the screen
        std::optional<xsynapse::tty::Finder> _finder;
        std::optional<x::term::Dialog> _dialog;
        xsynapse::tty::Ask _ask = xsynapse::tty::Ask::Nothing;
        // The rest
        xsynapse::tty::Pane _focus = xsynapse::tty::Pane::Tree;
        std::string _status;
        x::term::Tone _tone = x::term::Tone::Muted;
        std::optional<xsynapse::tty::Edited> _edit;
        bool _done = false;
        // Their own threads: a model server or a big graph never holds the keys
        xsynapse::agent::Seeker _seeker;
        xsynapse::graph::Solver _solver;
        xsynapse::agent::Builder _builder; // of the tree and of the graph around

        // ---------- Pre-Function -------- //
        void show_(std::string_view vault, std::string_view path, const bool keep = true);
        void around_(void); // the links and the graph of the note shown
        void rows_(void);   // the rows of the tree, folders opened or shut
        void grow_(std::vector<xsynapse::browse::Folder> vaults); // the tree once built
        void back_(void);
        void select_(std::string_view vault, std::string_view path); // its row in the tree
        void key_(const x::term::Event& event); // nothing over the screen
        void pane_key_(const x::term::Event& event);
        void answer_(const x::term::Event& event); // the dialog
        void apply_(const xsynapse::tty::Ask ask, const std::string& value);
        void ask_(const xsynapse::tty::Ask ask);
        void draw_tree_(x::term::Grid& grid, const x::term::Rect& area);
        void draw_note_(x::term::Grid& grid, const x::term::Rect& area);
        void draw_side_(x::term::Grid& grid, const x::term::Rect& area);
        _nodiscard std::string current_folder_(void) const; // where a new note goes

    public:
        // ---------- Pre-Function -------- //
        void handle(const x::term::Event& event);
        _nodiscard std::optional<x::term::Point> draw(x::term::Grid& grid); // returns the cursor
        _cold void reload(void); // the vaults read again, what is shown kept; the tree follows once built
        void open(std::string_view vault, std::string_view path);
        // A note asked at the start, by id or title; false: not known, maybe once the disk is read
        _nodiscard bool reach(std::string_view note);
        // The text the editor gave back, saved
        void save(const xsynapse::tty::Edited& edited, std::string_view text);
        // Asks the search due and takes what the threads computed; true: something new to draw
        bool poll(const xsynapse::tty::Finder::Clock::time_point now);
        // ------------ Function ---------- //
        /* setup */
        inline void wait(void)                                                                   {this->_seeker.wait(); this->_builder.wait(); this->_solver.wait();}; // for what was asked of the threads
        inline void report(std::string message, const x::term::Tone tone = x::term::Tone::Muted) {this->_status = std::move(message); this->_tone = tone;};
        /* getter */
        _nodiscard inline std::optional<xsynapse::tty::Edited> takeEdit(void) {return std::exchange(this->_edit, std::nullopt);};
        _nodiscard inline bool editing(void) const                            {return this->_edit.has_value();};
        _nodiscard inline bool done(void) const                               {return this->_done;};
        _nodiscard inline const std::string& shown(void) const                {return this->_path;};
        _nodiscard inline const x::design::Texts& texts(void) const           {return this->_texts;};

        // ---------- Constructor --------- //
        Screen(xsynapse::agent::Service& service, const xsynapse::agent::Actor& actor, const x::term::Theme& theme, const bool unicode,
            const x::design::Language language = x::design::Language::En);
};

} // namespace end

#endif /* SCREEN_H */
