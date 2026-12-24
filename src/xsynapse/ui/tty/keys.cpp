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
##  @file keys.cpp

File Description:
##  Keys of the terminal interface, the shortcuts of the window and the pages
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/edit/operations.hpp"
#include "xsynapse/core/browse/browse.hpp"
#include "xsynapse/core/graph/graph.hpp"
#include "xsynapse/ui/tty/Screen.hpp"
#include <algorithm>

static constexpr unsigned DEEPEST = 4; // links from the note in the graph

void xsynapse::tty::Screen::handle(const x::term::Event& event)
{
    // An error is told at the bottom, the interface goes on
    try {
        if (this->_dialog) {
            this->answer_(event);
        } else if (this->_finder) {
            bool closed = false;
            const std::optional<xsynapse::search::Hit> hit = this->_finder->handle(event, closed);
            if (closed) {
                this->_finder.reset();
                this->_seeker.cancel();
            }
            if (!hit) return;
            this->show_(hit->vault, hit->path);
            this->select_(hit->vault, hit->path);
            this->_detail = true;
            this->_section = hit->number;
            this->_focus = xsynapse::tty::Pane::Note;
        } else {
            this->key_(event);
        }
    } catch (const utils::exception::IException& error) {
        this->report(error.info(), x::term::Tone::Danger);
    }
}

void xsynapse::tty::Screen::key_(const x::term::Event& event)
{
    const x::term::Key* key = std::get_if<x::term::Key>(&event);

    if (key) this->report("");
    if (x::term::is_key(event, "q") || x::term::is_key(event, "ctrl+q") || x::term::is_key(event, "ctrl+c")) {
        this->_done = true;
    } else if (x::term::is_key(event, "ctrl+k") || x::term::is_key(event, "ctrl+p") || x::term::is_key(event, "/")) {
        this->_finder.emplace();
    } else if (x::term::is_key(event, "alt+n") || x::term::is_key(event, "n")) {
        this->ask_(xsynapse::tty::Ask::New);
    } else if (x::term::is_key(event, "?")) {
        this->ask_(xsynapse::tty::Ask::Help);
    } else if (x::term::is_key(event, "tab")) {
        this->_focus = static_cast<xsynapse::tty::Pane>((static_cast<int>(this->_focus) + 1) % 3);
    } else if (x::term::is_key(event, "shift+tab")) {
        this->_focus = static_cast<xsynapse::tty::Pane>((static_cast<int>(this->_focus) + 2) % 3);
    } else if (x::term::is_key(event, "ctrl+g") || x::term::is_key(event, "g")) {
        this->_graph = !this->_graph;
        if (!this->_path.empty()) this->around_();
    } else if (this->_graph && (x::term::is_key(event, "+") || x::term::is_key(event, "-"))) {
        this->_depth = x::term::is_key(event, "+") ? std::min(DEEPEST, this->_depth + 1) : std::max(1u, this->_depth - 1);
        if (!this->_path.empty()) this->around_();
    } else if (x::term::is_key(event, "f") || x::term::is_key(event, "space")) {
        this->_detail = !this->_detail;
    } else if (x::term::is_key(event, "backspace") || x::term::is_key(event, "alt+left")) {
        this->back_();
    } else if (this->_note && (x::term::is_key(event, "ctrl+e") || x::term::is_key(event, "e"))) {
        for (const std::unique_ptr<xsynapse::index::Index>& index: this->_service.indexes()) {
            if (index->vault().name() != this->_vault) continue;
            this->_edit = xsynapse::tty::Edited{this->_vault, this->_path, xsynapse::edit::note_source(*index, this->_path)};
        }
    } else if (this->_note && x::term::is_key(event, "r")) {
        this->ask_(xsynapse::tty::Ask::Rename);
    } else if (this->_note && x::term::is_key(event, "m")) {
        this->ask_(xsynapse::tty::Ask::Move);
    } else if (this->_note && (x::term::is_key(event, "d") || x::term::is_key(event, "delete"))) {
        this->ask_(xsynapse::tty::Ask::Delete);
    } else {
        this->pane_key_(event);
    }
}

void xsynapse::tty::Screen::pane_key_(const x::term::Event& event)
{
    const bool enter = x::term::is_key(event, "enter");

    if (this->_focus == xsynapse::tty::Pane::Note) {
        const x::term::Mouse* mouse = std::get_if<x::term::Mouse>(&event);
        const std::size_t last = this->_lineCount > this->_page ? this->_lineCount - this->_page : 0;
        if (x::term::is_key(event, "up") || (mouse && mouse->button == x::term::MouseButton::WheelUp))
            this->_scroll -= std::min<std::size_t>(this->_scroll, 1);
        else if (x::term::is_key(event, "down") || (mouse && mouse->button == x::term::MouseButton::WheelDown))
            this->_scroll = std::min(last, this->_scroll + 1);
        else if (x::term::is_key(event, "pageup")) this->_scroll -= std::min(this->_scroll, this->_page);
        else if (x::term::is_key(event, "pagedown")) this->_scroll = std::min(last, this->_scroll + this->_page);
        else if (x::term::is_key(event, "home")) this->_scroll = 0;
        else if (x::term::is_key(event, "end")) this->_scroll = last;
        return;
    }
    if (this->_focus == xsynapse::tty::Pane::Side) {
        if (!enter) {
            (void)this->_side.handle(event);
            return;
        }
        if (this->_side.count() == 0) return;
        if (this->_graph) {
            const xsynapse::graph::Node node = this->_near.graph.nodes[this->_near.tree[this->_side.selected()].node];
            this->show_(node.vault, node.path);
            this->select_(node.vault, node.path);
            return;
        }
        const xsynapse::tty::LinkRow link = this->_links[this->_side.selected()];
        if (link.path.empty()) {
            this->report("no note called " + link.title, x::term::Tone::Warn);
            return;
        }
        const std::string vault = this->_vault;
        this->show_(vault, link.path);
        this->select_(vault, link.path);
        return;
    }

    if (this->_tree.selected() >= this->_rows.size()) return;
    const xsynapse::tty::TreeRow row = this->_rows[this->_tree.selected()];
    const std::string folder = xsynapse::graph::key_of(row.vault, row.path);
    // Left and right shut and open a folder, enter does both
    const bool shut = row.folder && row.open && (enter || x::term::is_key(event, "left"));
    const bool open = row.folder && !row.open && (enter || x::term::is_key(event, "right"));
    if (shut || open) {
        if (shut) this->_closed.insert(folder);
        else this->_closed.erase(folder);
        this->_rows = xsynapse::tty::tree_rows(xsynapse::browse::tree_of(this->_service.indexes()), this->_closed);
        this->_tree.resize(this->_rows.size());
        return;
    }
    if (!row.folder && (enter || x::term::is_key(event, "right"))) {
        this->show_(row.vault, row.path);
        this->_focus = xsynapse::tty::Pane::Note;
        return;
    }
    (void)this->_tree.handle(event);
    // The note under the selection is shown as it moves
    if (this->_tree.selected() < this->_rows.size() && !this->_rows[this->_tree.selected()].folder) {
        const xsynapse::tty::TreeRow& at = this->_rows[this->_tree.selected()];
        this->show_(at.vault, at.path, false);
    }
}
