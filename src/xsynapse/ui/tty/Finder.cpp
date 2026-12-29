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
##  @file Finder.cpp

File Description:
##  The search box of the terminal interface
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/ui/tty/Finder.hpp"
#include <x/term/tui/widget/frame.hpp>
#include <x/term/text/layout.hpp>
#include <algorithm>
#include <array>

// Names of search::Mode, as in the window
static constexpr std::array<const char*, 7> MODES = {"auto", "exact", "grep", "fuzzy", "rank", "meaning", "all"};
static constexpr std::chrono::milliseconds QUIET{180}; // after the last key
static constexpr std::size_t MOST_HITS = 30;

std::optional<xsynapse::search::Hit> xsynapse::tty::Finder::handle(const x::term::Event& event, bool& closed)
{
    closed = false;
    if (x::term::is_key(event, "escape")) {
        closed = true;
        return std::nullopt;
    }
    if (x::term::is_key(event, "enter")) {
        if (this->_hits.empty()) return std::nullopt;
        closed = true;
        return this->_hits[this->_list.selected()];
    }
    if (x::term::is_key(event, "tab")) {
        this->_mode = (this->_mode + 1) % MODES.size();
        this->_typed = Clock::now() - QUIET;
        return std::nullopt;
    }
    // Arrows and pages move in the hits, the rest is typed
    const x::term::Key* key = std::get_if<x::term::Key>(&event);
    if (key && (key->code == x::term::KeyCode::Up || key->code == x::term::KeyCode::Down
        || key->code == x::term::KeyCode::PageUp || key->code == x::term::KeyCode::PageDown)) {
        (void)this->_list.handle(event);
        return std::nullopt;
    }
    const std::string before = this->_field.text();
    if (this->_field.handle(event) && this->_field.text() != before) this->_typed = Clock::now();
    return std::nullopt;
}

bool xsynapse::tty::Finder::refresh(xsynapse::agent::Seeker& seeker, const xsynapse::agent::Actor& actor,
    const Clock::time_point now)
{
    if (this->_typed && now - *this->_typed >= QUIET) {
        this->_typed.reset();
        this->_waiting = this->_field.text().find_first_not_of(' ') != std::string::npos;
        if (this->_waiting) {
            xsynapse::agent::FindRequest request;
            request.query = this->_field.text();
            request.mode = MODES[this->_mode];
            request.most = MOST_HITS;
            seeker.ask(actor, std::move(request));
            return true;
        }
        seeker.cancel();
        this->_hits.clear();
        this->_message.clear();
    } else {
        const std::optional<xsynapse::agent::Answer> answer = seeker.take();
        if (!answer) return false;
        this->_waiting = false;
        this->_hits = answer->results.hits;
        this->_message = answer->error;
        if (this->_message.empty() && !answer->results.warnings.empty()) this->_message = answer->results.warnings.front();
        if (this->_message.empty() && this->_hits.empty()) this->_message = this->_texts.get("search.none");
    }
    this->_list.resize(this->_hits.size());
    this->_list.select(0);
    return true;
}

x::term::Point xsynapse::tty::Finder::draw(x::term::Grid& grid, const x::term::Theme& theme)
{
    const x::term::Size size = grid.size();
    const int width = std::max(20, std::min(size.cols - 4, 100));
    const int height = std::max(8, std::min(size.rows - 2, 24));
    const x::term::Rect area{(size.cols - width) / 2, 1, width, height};

    grid.fill(area, theme.style());
    const x::term::Rect inside = x::term::draw_frame(grid, area, this->_texts.get("search"), theme, x::term::Border::Rounded,
        MODES[this->_mode]);
    const x::term::Point cursor = this->_field.draw(grid, {inside.x, inside.y, inside.w, 1}, theme);

    // Below the hits: the summary of the one chosen, then why something is missing
    const x::term::Rect list{inside.x, inside.y + 2, inside.w, inside.h - 5};
    this->_list.draw(grid, list, [this](const std::size_t i) {
        const xsynapse::search::Hit& hit = this->_hits[i];
        return x::term::ListRow{hit.title + (hit.section.empty() ? "" : " › " + hit.section), hit.vault, x::term::Tone::Normal};
    }, theme);
    const int below = inside.y + inside.h - 2;
    if (!this->_hits.empty())
        (void)grid.text(inside.x, below, x::term::fit_text(this->_hits[this->_list.selected()].summary, inside.w),
            theme.style(x::term::Tone::Muted));
    std::string said = this->_message.empty() ? this->_texts.get("search.keys") : this->_message;
    if (this->_waiting) said = this->_texts.get("search.running");
    (void)grid.text(inside.x, below + 1, x::term::fit_text(said, inside.w),
        theme.style(this->_waiting || this->_message.empty() ? x::term::Tone::Muted : x::term::Tone::Warn));
    return cursor;
}
