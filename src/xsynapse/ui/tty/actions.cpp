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
##  @file actions.cpp

File Description:
##  Notes made, renamed, moved, deleted and saved from the terminal interface
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/edit/operations.hpp"
#include "xsynapse/ui/tty/Screen.hpp"
#include <memory>

static xsynapse::index::Index& index_of(const xsynapse::agent::Service& service, std::string_view vault)
{
    for (const std::unique_ptr<xsynapse::index::Index>& index: service.indexes())
        if (index->vault().name() == vault) return *index;
    throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "vault " + std::string(vault));
}

void xsynapse::tty::Screen::ask_(const xsynapse::tty::Ask ask)
{
    const std::string title = this->_note ? this->_note->title : "";

    this->_ask = ask;
    switch (ask) {
        case xsynapse::tty::Ask::New:    this->_dialog = x::term::Dialog::input("Title of the new note"); break;
        case xsynapse::tty::Ask::Rename: this->_dialog = x::term::Dialog::input("New title", title); break;
        case xsynapse::tty::Ask::Move:
            this->_dialog = x::term::Dialog::input("Move to the folder", xsynapse::agent::folder_of(this->_path));
            break;
        case xsynapse::tty::Ask::Delete:
            this->_dialog = x::term::Dialog::confirm("Delete this note?", {title, "It goes to the trash."});
            break;
        default:
            this->_dialog = x::term::Dialog::text("Keys", {
                "ctrl+k, ctrl+p, /   search",
                "tab                 next panel",
                "enter               open",
                "backspace           note seen before",
                "f, space            brief or full",
                "e, ctrl+e           edit ($VISUAL, $EDITOR, nano, vi)",
                "n, alt+n            new note",
                "r  m  d             rename, move, delete",
                "g, ctrl+g           graph around the note",
                "+  -                depth of the graph",
                "q, ctrl+q           quit",
            });
            break;
    }
}

void xsynapse::tty::Screen::answer_(const x::term::Event& event)
{
    const x::term::Answer answer = this->_dialog->handle(event);

    if (answer == x::term::Answer::Open) return;
    const std::string value = this->_dialog->value();
    const xsynapse::tty::Ask ask = this->_ask;

    this->_dialog.reset();
    this->_ask = xsynapse::tty::Ask::Nothing;
    if (answer == x::term::Answer::Accepted) this->apply_(ask, value);
}

void xsynapse::tty::Screen::apply_(const xsynapse::tty::Ask ask, const std::string& value)
{
    if (ask == xsynapse::tty::Ask::Help) return;
    if (ask == xsynapse::tty::Ask::New) {
        std::string vault = this->_vault;
        if (this->_focus == xsynapse::tty::Pane::Tree && this->_tree.selected() < this->_rows.size())
            vault = this->_rows[this->_tree.selected()].vault;
        if (vault.empty() && !this->_service.indexes().empty()) vault = this->_service.indexes().front()->vault().name();
        xsynapse::index::Index& index = index_of(this->_service, vault);
        const std::string made = xsynapse::edit::create_note(this->_service.indexes(), index, value,
            this->current_folder_(), this->_actor.name);
        this->reload();
        this->show_(vault, made);
        this->select_(vault, made);
        this->report("created: " + made, x::term::Tone::Ok);
        return;
    }

    xsynapse::index::Index& index = index_of(this->_service, this->_vault);
    const std::string vault = this->_vault;
    if (ask == xsynapse::tty::Ask::Delete) {
        xsynapse::edit::delete_note(index, this->_path);
        this->_path.clear();
        this->_note.reset();
        this->_links.clear();
        this->_near = {};
        this->_side.resize(0);
        this->reload();
        this->report("in the trash", x::term::Tone::Ok);
        return;
    }
    const std::string moved = ask == xsynapse::tty::Ask::Rename
        ? xsynapse::edit::rename_note(index, this->_path, value, this->_actor.name)
        : xsynapse::edit::move_note(index, this->_path, value);
    this->_path = moved;
    this->reload();
    this->show_(vault, moved, false);
    this->select_(vault, moved);
    this->report(moved, x::term::Tone::Ok);
}

void xsynapse::tty::Screen::save(const xsynapse::tty::Edited& edited, std::string_view text)
{
    if (text == edited.source) {
        this->report("unchanged");
        return;
    }
    xsynapse::edit::save_source(index_of(this->_service, edited.vault), edited.path, text, edited.source, this->_actor.name);
    this->reload();
    this->report("saved", x::term::Tone::Ok);
}
