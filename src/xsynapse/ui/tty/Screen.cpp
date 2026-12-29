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
##  @file Screen.cpp

File Description:
##  What the terminal interface shows: the tree, one note and what is around it
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/edit/operations.hpp"
#include "xsynapse/core/browse/browse.hpp"
#include "xsynapse/core/graph/graph.hpp"
#include "xsynapse/ui/tty/Screen.hpp"
#include "xsynapse/ui/tty/texts.hpp"
#include <algorithm>
#include <memory>

static constexpr std::size_t MOST_PAST = 64;
static constexpr std::size_t SETTLE = 300; // steps of the graph around at most

_cold xsynapse::tty::Screen::Screen(xsynapse::agent::Service& service, const xsynapse::agent::Actor& actor,
    const x::term::Theme& theme, const bool unicode, const x::design::Language language)
: _service{service}, _actor{actor}, _theme{theme}, _unicode{unicode}, _texts{language}, _seeker{service.library().places()},
_builder{service.library().places()}
{
    xsynapse::tty::add_texts(this->_texts);
    this->reload();
}

_cold void xsynapse::tty::Screen::reload(void)
{
    this->_service.sync();
    // The tree reads every note: the builder makes it
    this->_builder.ask("tree", [this](const xsynapse::index::Indexes& indexes) -> xsynapse::agent::Show {
        return [this, vaults = xsynapse::browse::tree_of(indexes)](void) {this->grow_(vaults);};
    });
    if (this->_path.empty()) return;
    // Gone meanwhile: nothing is shown
    try {this->show_(this->_vault, this->_path, false);}
    catch (const utils::exception::IException&) {
        this->_vault.clear();
        this->_path.clear();
        this->_note.reset();
        this->_links.clear();
        this->_near = {};
        this->_side.resize(0);
    }
}

void xsynapse::tty::Screen::rows_(void)
{
    this->_rows = xsynapse::tty::tree_rows(this->_vaults, this->_closed);
    this->_tree.resize(this->_rows.size());
}

void xsynapse::tty::Screen::grow_(std::vector<xsynapse::browse::Folder> vaults)
{
    this->_vaults = std::move(vaults);
    this->rows_();
    if (const std::optional<std::pair<std::string, std::string>> wanted = std::exchange(this->_reveal, std::nullopt))
        this->select_(wanted->first, wanted->second);
}

bool xsynapse::tty::Screen::reach(std::string_view note)
{
    try {
        const xsynapse::edit::Found found = xsynapse::edit::locate(this->_service.indexes(), note);
        this->open(found.index->vault().name(), found.path);
    } catch (const utils::exception::IException&) {
        return false;
    }
    return true;
}

void xsynapse::tty::Screen::open(std::string_view vault, std::string_view path)
{
    this->show_(vault, path);
    this->select_(vault, path);
    this->_focus = xsynapse::tty::Pane::Note;
}

void xsynapse::tty::Screen::show_(std::string_view vault, std::string_view path, const bool keep)
{
    const std::string name(vault);
    const std::string place(path);

    for (const std::unique_ptr<xsynapse::index::Index>& index: this->_service.indexes()) {
        if (index->vault().name() != name) continue;
        xsynapse::note::Note note = index->vault().load(place);
        const bool other = name != this->_vault || place != this->_path;

        if (keep && other && !this->_path.empty()) {
            this->_past.emplace_back(this->_vault, this->_path);
            if (this->_past.size() > MOST_PAST) this->_past.erase(this->_past.begin());
        }
        this->_vault = name;
        this->_path = place;
        this->_note = std::move(note);
        if (other) {
            this->_scroll = 0;
            this->_near = {};
        }
        this->around_();
        return;
    }
    throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "vault " + name);
}

void xsynapse::tty::Screen::around_(void)
{
    this->_links.clear();
    for (const std::unique_ptr<xsynapse::index::Index>& index: this->_service.indexes()) {
        if (index->vault().name() != this->_vault) continue;
        const xsynapse::browse::Around around = xsynapse::browse::around(*index, this->_path);
        for (const xsynapse::browse::Neighbour& link: around.links)
            this->_links.push_back({link.path, link.title, false});
        for (const xsynapse::browse::Neighbour& link: around.backlinks)
            this->_links.push_back({link.path, link.title, true});
    }
    if (!this->_graph) {
        this->_builder.drop("near");
        this->_near = {};
        this->_side.resize(this->_links.size());
        return;
    }
    // The graph shown stays until the new one of the same note is built
    this->_side.resize(this->_near.tree.size());
    this->_builder.ask("near", [this, vault = this->_vault, path = this->_path, depth = this->_depth,
            unicode = this->_unicode](const xsynapse::index::Indexes& indexes) -> xsynapse::agent::Show {
        const xsynapse::tty::Neighbourhood near = xsynapse::tty::neighbourhood(indexes, vault, path, depth, unicode);
        return [this, vault, path, near](void) {
            // Another note, or the graph put away, meanwhile
            if (!this->_graph || vault != this->_vault || path != this->_path) return;
            this->_near = near;
            this->_solver.reset(xsynapse::graph::Layout(this->_near.graph, 2));
            this->_solver.advance(SETTLE);
            this->_side.resize(this->_near.tree.size());
        };
    });
}

bool xsynapse::tty::Screen::poll(const xsynapse::tty::Finder::Clock::time_point now)
{
    bool fresh = this->_finder && this->_finder->refresh(this->_seeker, this->_actor, now);

    fresh = this->_builder.deliver() || fresh;
    const std::string error = this->_builder.takeError();
    if (!error.empty()) this->report(error, x::term::Tone::Warn);

    // The graph around may have been dropped since its steps were asked
    if (this->_solver.update() && this->_solver.positions().size() == this->_near.graph.nodes.size()) {
        this->_near.positions = this->_solver.positions();
        this->_near.radius = this->_solver.radius();
        fresh = true;
    }
    return fresh;
}

void xsynapse::tty::Screen::back_(void)
{
    while (!this->_past.empty()) {
        const std::pair<std::string, std::string> last = this->_past.back();
        this->_past.pop_back();
        // A note deleted meanwhile is skipped
        try {
            this->show_(last.first, last.second, false);
            this->select_(last.first, last.second);
            return;
        } catch (const utils::exception::IException&) {
            continue;
        }
    }
    this->report(this->_texts.get("back.none"));
}

void xsynapse::tty::Screen::select_(std::string_view vault, std::string_view path)
{
    bool opened = false;
    std::string_view folder = path;

    // Every folder above is opened
    while (folder.rfind('/') != std::string_view::npos) {
        folder = folder.substr(0, folder.rfind('/'));
        opened = this->_closed.erase(xsynapse::graph::key_of(vault, folder)) > 0 || opened;
    }
    opened = this->_closed.erase(xsynapse::graph::key_of(vault, "")) > 0 || opened;
    if (opened) this->rows_();
    const auto it = std::find_if(this->_rows.begin(), this->_rows.end(),
        [&vault, &path](const xsynapse::tty::TreeRow& row) {return !row.folder && row.vault == vault && row.path == path;});
    if (it != this->_rows.end()) {
        this->_reveal.reset();
        this->_tree.select(static_cast<std::size_t>(it - this->_rows.begin()));
    } else
        // Not in the tree built yet: a note just made, or the first one
        this->_reveal = {std::string(vault), std::string(path)};
}

std::string xsynapse::tty::Screen::current_folder_(void) const
{
    if (this->_focus == xsynapse::tty::Pane::Tree && this->_tree.selected() < this->_rows.size()) {
        const xsynapse::tty::TreeRow& row = this->_rows[this->_tree.selected()];
        return row.folder ? row.path : xsynapse::agent::folder_of(row.path);
    }
    return xsynapse::agent::folder_of(this->_path);
}
