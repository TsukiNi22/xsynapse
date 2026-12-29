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
##  @file operations.cpp

File Description:
##  Creation, edition, renaming, removal and restoration of notes
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/edit/operations.hpp"
#include "xsynapse/core/vault/places.hpp"
#include "xsynapse/core/note/format.hpp"
#include "xsynapse/core/note/Note.hpp"
#include <x/app/paths/files.hpp>
#include <algorithm>
#include <optional>
#include <memory>
#include <array>

static void refuse(const utils::exception::InternalCode code, const std::string& reason)
{
    throw utils::exception::ErrorException(code, reason);
}

// Every detail inside the text
static std::string whole_text(xsynapse::note::Note note)
{
    for (xsynapse::note::Section& section: note.sections)
        section.place = xsynapse::note::Place::Inline;
    return xsynapse::note::serialize(note);
}

// parse() skips what it does not know before the first section: an edit must not lose it
static void refuse_lost_lines(std::string_view text)
{
    static constexpr std::array<std::string_view, 8> KEYS = {"id", "title", "tags", "aliases", "made", "edit", "source", "next"};
    std::size_t number = 1;

    for (std::size_t start = text.find('\n'); start != std::string_view::npos; start = text.find('\n', start)) {
        const std::string_view rest = text.substr(++start);
        const std::string_view line = rest.substr(0, rest.find('\n'));
        ++number;
        if (line.starts_with("@@ ")) return; // the sections begin
        if (line.find_first_not_of(" \t\r") == std::string_view::npos) continue;
        const std::size_t space = line.find(' ');
        if (space == std::string_view::npos || std::ranges::find(KEYS, line.substr(0, space)) == KEYS.end())
            refuse(utils::exception::InternalCode::Parser, "line " + std::to_string(number)
                + " would be lost: text goes under a section line (\"@@ 1 name\")");
    }
}

// The same save sent again, its answer lost: the note already holds this text
static bool holds(const xsynapse::note::Note& current, std::string_view text)
{
    try {
        xsynapse::note::Note sent = xsynapse::note::parse(text);
        sent.next = std::max(sent.next, current.next);
        sent.edited = current.edited;
        sent.editedBy = current.editedBy;
        return whole_text(sent) == whole_text(current);
    } catch (const utils::exception::IException&) {
        return false; // not a note: the conflict is told
    }
}

static std::string folder_part(std::string_view path)
{
    return path.rfind('/') == std::string_view::npos ? std::string() : std::string(path.substr(0, path.rfind('/')));
}

static void stamp(xsynapse::note::Note& note, std::string_view author)
{
    note.edited = xsynapse::note::now_stamp();
    note.editedBy = std::string(author);
}

xsynapse::edit::Found xsynapse::edit::locate(const xsynapse::index::Indexes& indexes, std::string_view note, std::string_view vault)
{
    const std::string wanted = vault.empty() ? std::string() : xsynapse::note::slug(vault); // "": every vault

    for (const std::unique_ptr<xsynapse::index::Index>& index: indexes) {
        if (!wanted.empty() && xsynapse::note::slug(index->vault().name()) != wanted) continue;
        std::optional<std::string> path = index->pathOf(note);
        if (!path) path = index->resolve(note);
        if (path) return {index.get(), *path};
    }
    throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "no note " + std::string(note));
}

std::string xsynapse::edit::free_id(const xsynapse::index::Indexes& indexes)
{
    while (true) {
        const std::string id = xsynapse::note::new_id();
        // Stops on an id no vault holds
        if (std::ranges::none_of(indexes, [&](const std::unique_ptr<xsynapse::index::Index>& index) {return index->pathOf(id).has_value();}))
            return id;
    }
}

std::string xsynapse::edit::create_note(const xsynapse::index::Indexes& indexes, xsynapse::index::Index& index,
    std::string_view title, std::string_view folder, std::string_view author)
{
    const xsynapse::vault::Vault& vault = index.vault();
    xsynapse::note::Note note;

    if (!xsynapse::note::has_name(title)) refuse(utils::exception::InternalCode::InvalidArgument, "a note has a title");
    note.id = xsynapse::edit::free_id(indexes);
    note.title = std::string(title);
    stamp(note, author);
    note.made = note.edited;
    note.madeBy = note.editedBy;
    const std::string path = vault.pathFor(note, folder.empty() ? "" : xsynapse::vault::safe_folder(folder));
    vault.save(note, path);
    index.update(path);
    return path;
}

// xstyle: ignore-next CPP-SINGLE-STATEMENT (needs the helper of this file)
std::string xsynapse::edit::note_source(const xsynapse::index::Index& index, std::string_view path)
{
    return whole_text(index.vault().load(path));
}

void xsynapse::edit::save_source(xsynapse::index::Index& index, std::string_view path, std::string_view text,
    std::string_view loaded, std::string_view author)
{
    const xsynapse::vault::Vault& vault = index.vault();
    const xsynapse::note::Note current = vault.load(path);

    if (text == loaded) return;
    if (whole_text(current) != loaded) {
        if (holds(current, text)) {
            index.update(path);
            return;
        }
        refuse(utils::exception::InternalCode::Override, std::string(path) + " changed since it was opened: open it again");
    }
    refuse_lost_lines(text);
    xsynapse::note::Note note = xsynapse::note::parse(text);
    if (note.id != current.id) refuse(utils::exception::InternalCode::InvalidArgument, "the id of a note never changes: " + current.id);
    // A section number is never given twice
    note.next = std::max(note.next, current.next);
    stamp(note, author);
    vault.save(note, path);
    index.update(path);
}

std::string xsynapse::edit::rename_note(xsynapse::index::Index& index, std::string_view path,
    std::string_view title, std::string_view author)
{
    const xsynapse::vault::Vault& vault = index.vault();
    xsynapse::note::Note note = vault.load(path);
    std::string place(path);

    if (!xsynapse::note::has_name(title)) refuse(utils::exception::InternalCode::InvalidArgument, "a note has a title");
    if (note.title == title) return place;
    const bool moved = xsynapse::note::slug(note.title) != xsynapse::note::slug(title);
    if (std::ranges::find(note.aliases, note.title) == note.aliases.end()) note.aliases.push_back(note.title);
    note.title = std::string(title);
    stamp(note, author);
    vault.save(note, path);
    // The file follows the title
    if (moved) {
        place = vault.pathFor(note, folder_part(path));
        vault.move(path, place);
        index.erase(path);
    }
    index.update(place);
    return place;
}

std::string xsynapse::edit::move_note(xsynapse::index::Index& index, std::string_view path, std::string_view folder)
{
    const xsynapse::vault::Vault& vault = index.vault();
    const std::string target = folder.empty() || folder == "/" ? std::string() : xsynapse::vault::safe_folder(folder);
    const std::string from(path);

    if (folder_part(path) == target) return from;
    const std::string place = vault.pathFor(vault.load(path), target);
    vault.move(from, place);
    index.erase(from);
    index.update(place);
    return place;
}

void xsynapse::edit::delete_note(xsynapse::index::Index& index, std::string_view path)
{
    const std::string from(path);

    index.vault().remove(from);
    index.erase(from);
}

std::string xsynapse::edit::restore_trashed(xsynapse::index::Index& index, std::string_view entry)
{
    const std::string path = index.vault().restore(entry);

    index.update(path);
    return path;
}

void xsynapse::edit::restore_version(xsynapse::index::Index& index, std::string_view path,
    std::string_view stamp_name, std::string_view author)
{
    const xsynapse::vault::Vault& vault = index.vault();
    const xsynapse::note::Note current = vault.load(path);

    for (const xsynapse::vault::Version& version: vault.archive().versions(current.id)) {
        if (version.stamp != stamp_name) continue;
        const std::optional<std::string> text = x::app::read_file(version.file);
        if (!text) refuse(utils::exception::InternalCode::Read, "version unreadable: " + version.stamp);
        xsynapse::note::Note note = xsynapse::note::parse(*text);
        note.next = std::max(note.next, current.next);
        stamp(note, author);
        vault.save(note, path);
        index.update(path);
        return;
    }
    refuse(utils::exception::InternalCode::UnknownId, "no version " + std::string(stamp_name) + " of " + current.id);
}
