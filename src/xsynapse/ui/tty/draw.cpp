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
##  @file draw.cpp

File Description:
##  Three panels side by side, one only on a narrow terminal
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/browse/preview.hpp"
#include "xsynapse/ui/tty/Screen.hpp"
#include <x/term/tui/widget/frame.hpp>
#include <x/term/text/layout.hpp>
#include <algorithm>

static constexpr int NARROW = 90; // columns under which one panel is shown

std::optional<x::term::Point> xsynapse::tty::Screen::draw(x::term::Grid& grid)
{
    const x::term::Size size = grid.size();
    const int height = size.rows - 1;

    grid.fill({0, 0, size.cols, size.rows}, this->_theme.style());
    if (size.cols < NARROW) {
        const x::term::Rect all{0, 0, size.cols, height};
        if (this->_focus == xsynapse::tty::Pane::Tree) this->draw_tree_(grid, all);
        else if (this->_focus == xsynapse::tty::Pane::Note) this->draw_note_(grid, all);
        else this->draw_side_(grid, all);
    } else {
        const int side = std::clamp(size.cols / 4, 22, 40);
        this->draw_tree_(grid, {0, 0, side, height});
        this->draw_note_(grid, {side, 0, size.cols - 2 * side, height});
        this->draw_side_(grid, {size.cols - side, 0, side, height});
    }

    const x::term::Rect bottom{0, height, size.cols, 1};
    if (this->_status.empty()) {
        const std::vector<x::term::Hint> hints = {
            {"/", this->_texts.get("hint.search"), {}}, {"tab", this->_texts.get("hint.panel"), {}},
            {"e", this->_texts.get("hint.edit"), {}}, {"n", this->_texts.get("hint.new"), {}},
            {"g", this->_texts.get("hint.graph"), {}}, {"f", this->_texts.get("hint.full"), {}},
            {"?", this->_texts.get("hint.keys"), {}}, {"q", this->_texts.get("hint.quit"), {}},
        };
        x::term::draw_hints(grid, bottom, hints, this->_theme);
    } else {
        (void)grid.text(1, height, x::term::fit_text(this->_status, size.cols - 2), this->_theme.style(this->_tone));
    }

    if (this->_dialog) return this->_dialog->draw(grid, this->_theme, this->_texts);
    if (this->_finder) return this->_finder->draw(grid, this->_theme);
    return std::nullopt;
}

void xsynapse::tty::Screen::draw_tree_(x::term::Grid& grid, const x::term::Rect& area)
{
    const x::term::Rect inside = x::term::draw_frame(grid, area, this->_texts.get("vaults"), this->_theme,
        this->_unicode ? x::term::Border::Rounded : x::term::Border::Ascii,
        this->_focus == xsynapse::tty::Pane::Tree ? "*" : "");

    this->_tree.draw(grid, inside, [this](const std::size_t i) {
        const xsynapse::tty::TreeRow& row = this->_rows[i];
        return x::term::ListRow{xsynapse::tty::row_text(row, this->_unicode), "",
            row.folder ? x::term::Tone::Accent : x::term::Tone::Normal};
    }, this->_theme);
}

void xsynapse::tty::Screen::draw_note_(x::term::Grid& grid, const x::term::Rect& area)
{
    const std::string title = this->_note ? this->_note->title : this->_texts.get("note");
    std::string note = this->_texts.get(this->_detail ? "full" : "brief");

    if (this->_focus == xsynapse::tty::Pane::Note) note += " *";
    const x::term::Rect inside = x::term::draw_frame(grid, area, title, this->_theme,
        this->_unicode ? x::term::Border::Rounded : x::term::Border::Ascii, note);

    if (!this->_note) {
        (void)x::term::draw_message(grid, inside, this->_texts.get("note.none"), x::term::Tone::Muted, this->_theme);
        return;
    }
    const std::vector<xsynapse::tty::Line> lines = xsynapse::tty::render_markdown(
        xsynapse::browse::preview_markdown(*this->_note, !this->_detail), inside.w, this->_unicode);

    this->_lineCount = lines.size();
    this->_page = static_cast<std::size_t>(std::max(1, inside.h));
    // A hit of the search: its section at the top
    if (this->_section) {
        const std::string head = std::to_string(*this->_section) + " ·";
        for (std::size_t i = 0; i < lines.size(); ++i) {
            if (!lines[i].bold || !lines[i].text.starts_with(head)) continue;
            this->_scroll = i;
            break;
        }
        this->_section.reset();
    }
    this->_scroll = std::min(this->_scroll, this->_lineCount > this->_page ? this->_lineCount - this->_page : 0);
    for (int y = 0; y < inside.h && this->_scroll + static_cast<std::size_t>(y) < lines.size(); ++y) {
        const xsynapse::tty::Line& line = lines[this->_scroll + static_cast<std::size_t>(y)];
        x::term::Style style = this->_theme.style(line.tone);
        if (line.bold) style = style.with(x::term::Attribute::Bold);
        (void)grid.text(inside.x, inside.y + y, line.text, style, inside.w);
    }
}

void xsynapse::tty::Screen::draw_side_(x::term::Grid& grid, const x::term::Rect& area)
{
    const bool focused = this->_focus == xsynapse::tty::Pane::Side;
    const std::string title = this->_graph
        ? this->_texts.get("around", {{"n", std::to_string(this->_depth)}}) : this->_texts.get("links");
    const x::term::Rect inside = x::term::draw_frame(grid, area, title, this->_theme,
        this->_unicode ? x::term::Border::Rounded : x::term::Border::Ascii, focused ? "*" : "");

    if (!this->_graph) {
        this->_side.draw(grid, inside, [this](const std::size_t i) {
            const xsynapse::tty::LinkRow& link = this->_links[i];
            std::string mark = this->_unicode ? "→ " : "> ";
            if (link.back) mark = this->_unicode ? "← " : "< ";
            return x::term::ListRow{mark + link.title, "", link.path.empty() ? x::term::Tone::Warn : x::term::Tone::Normal};
        }, this->_theme);
        return;
    }
    if (this->_near.tree.empty()) return;
    // The drawing above, the same notes as a tree below
    const x::term::Rect drawing{inside.x, inside.y, inside.w, inside.h * 3 / 5};
    const x::term::Rect list{inside.x, inside.y + drawing.h, inside.w, inside.h - drawing.h};
    this->_side.draw(grid, list, [this](const std::size_t i) {
        return x::term::ListRow{this->_near.tree[i].text, "", x::term::Tone::Normal};
    }, this->_theme);
    xsynapse::tty::draw_neighbourhood(grid, drawing, this->_near,
        this->_near.tree[this->_side.selected()].node, this->_theme, this->_unicode);
}
