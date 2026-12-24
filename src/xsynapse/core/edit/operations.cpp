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
    if (whole_text(current) != loaded)
        refuse(utils::exception::InternalCode::Override, std::string(path) + " changed since it was opened: open it again");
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
