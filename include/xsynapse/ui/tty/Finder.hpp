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
##  @file Finder.hpp

File Description:
##  The search box over the screen: what is typed, the hits, the one chosen
\**************************************************************/

#ifndef FINDER_H
    #define FINDER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                 // _nodiscard
    #include "../../core/agent/Seeker.hpp"     // xsynapse::agent::Seeker, Actor
    #include <x/term/tui/widget/TextField.hpp> // x::term::TextField
    #include <x/term/tui/theme/Theme.hpp>      // x::term::Theme
    #include <x/term/tui/widget/List.hpp>      // x::term::List
    #include <x/design/Texts.hpp>              // x::design::Texts
    #include <optional>                        // std::optional
    #include <chrono>                          // std::chrono::steady_clock
    #include <string>                          // std::string
    #include <vector>                          // std::vector

    //----------------------------------------------------------------//
    /* CLASS */

namespace xsynapse::tty { // namespace start

/*
 * Searches a moment after the last key, so that a model server is not asked at each one.
 * Tab changes the way of searching, enter gives the hit chosen
*/
class Finder {
    public: // xstyle: ignore CPP-ACCESS-ORDER (public type the private members name)
        using Clock = std::chrono::steady_clock;
    private:
        const x::design::Texts& _texts; // of the screen, which outlives the box
        x::term::TextField _field;
        x::term::List _list;
        std::vector<xsynapse::search::Hit> _hits;
        std::string _message; // why there is nothing
        std::size_t _mode = 0;
        std::optional<Clock::time_point> _typed; // a search is due
        bool _waiting = false;                   // asked, not answered yet

    public:
        // ---------- Pre-Function -------- //
        // nullopt: still open. `closed` set when the box is to be shut
        _nodiscard std::optional<xsynapse::search::Hit> handle(const x::term::Event& event, bool& closed);
        // Asks when due, takes the answer when it is there; true: something new to draw
        bool refresh(xsynapse::agent::Seeker& seeker, const xsynapse::agent::Actor& actor, const Clock::time_point now);
        x::term::Point draw(x::term::Grid& grid, const x::term::Theme& theme); // returns the cursor
        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::vector<xsynapse::search::Hit>& hits(void) const {return this->_hits;};

        // ---------- Constructor --------- //
        explicit Finder(const x::design::Texts& texts): _texts{texts} { /* Nothing */ };
};

} // namespace end

#endif /* FINDER_H */
