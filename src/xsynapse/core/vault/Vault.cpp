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
##  @file Vault.cpp

File Description:
##  The files of a vault
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/vault/packing.hpp"
#include "xsynapse/core/vault/Vault.hpp"
#include "xsynapse/core/note/format.hpp"
#include <x/app/paths/files.hpp>
#include <algorithm>
#include <optional>
#include <set>

static constexpr std::size_t PART_LIMIT = 4096; // bytes of a detail kept in the note
static constexpr std::string_view IGNORED = "# large details of the notes are kept, only the leftovers are ignored\n*.tmp\n";

bool xsynapse::vault::is_vault(const std::filesystem::path& root)
{
    std::error_code error;

    return std::filesystem::is_regular_file(xsynapse::vault::config_file(root), error);
}

void xsynapse::vault::create_vault(const std::filesystem::path& root, const xsynapse::vault::VaultConfig& config)
{
    std::filesystem::create_directories(root / ".xsynapse");
    if (xsynapse::vault::is_vault(root)) return;
    xsynapse::vault::save_config(root, config);
    x::app::write_file(root / ".xsynapse" / ".gitignore", IGNORED, x::app::Access::Shared);
}

xsynapse::vault::Vault::Vault(const std::filesystem::path& root, const xsynapse::vault::Places& places)
: _root{root}, _config{}, _archive{places.data, "unnamed"}, _index{}, _places{places}
{
    if (!xsynapse::vault::is_vault(root))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "no vault there: " + xsynapse::vault::utf8(root));
    this->_config = xsynapse::vault::load_config(root);
    if (this->_config.name.empty()) this->_config.name = xsynapse::vault::utf8(root.filename());

    const std::string key = xsynapse::note::slug(this->_config.name);
    this->_archive = xsynapse::vault::Archive(places.data, key);
    this->_index = places.cache / xsynapse::vault::from_utf8(key) / "index.db";
}

void xsynapse::vault::Vault::setConfig(const xsynapse::vault::VaultConfig& config)
{
    xsynapse::vault::save_config(this->_root, config);
    this->_config = config;
}

std::filesystem::path xsynapse::vault::Vault::file(std::string_view relative) const
{
    const std::filesystem::path path = this->_root / xsynapse::vault::from_utf8(relative);
    std::error_code error;

    (void)xsynapse::vault::inside(this->_root, xsynapse::vault::from_utf8(relative));
    // A link committed in a repository must not make another file read or replaced
    if (std::filesystem::is_symlink(path, error))
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnauthorizedCall,
            "a link is not a note: " + std::string(relative));
    return path;
}

static bool skipped_folder(const std::filesystem::path& folder, const int depth)
{
    const std::string name = xsynapse::vault::utf8(folder.filename());

    return name.starts_with('.') || name.ends_with(".parts") || (depth == 0 && name == "files");
}

// Every folder and note of the vault, what is hidden or a link left out
template<typename Fn>
static void walk(const std::filesystem::path& root, Fn each)
{
    std::filesystem::recursive_directory_iterator it(root, std::filesystem::directory_options::skip_permission_denied);

    for (; it != std::filesystem::recursive_directory_iterator(); ++it) {
        if (it->is_symlink()) continue;
        if (it->is_directory() && skipped_folder(it->path(), it.depth())) {
            it.disable_recursion_pending();
            continue;
        }
        each(*it);
    }
}

std::vector<std::string> xsynapse::vault::Vault::notes(void) const
{
    std::vector<std::string> notes;

    walk(this->_root, [&](const std::filesystem::directory_entry& entry) {
        if (entry.is_regular_file() && entry.path().extension() == ".syn")
            notes.push_back(xsynapse::vault::utf8(entry.path().lexically_relative(this->_root)));
    });
    std::ranges::sort(notes);
    return notes;
}

std::vector<std::string> xsynapse::vault::Vault::folders(void) const
{
    std::vector<std::string> folders;

    walk(this->_root, [&](const std::filesystem::directory_entry& entry) {
        if (entry.is_directory())
            folders.push_back(xsynapse::vault::utf8(entry.path().lexically_relative(this->_root)));
    });
    std::ranges::sort(folders);
    return folders;
}

std::filesystem::path xsynapse::vault::Vault::partsFolder_(const std::filesystem::path& file) const
{
    std::filesystem::path folder = file;

    folder.replace_extension(".parts");
    return folder;
}

std::string xsynapse::vault::Vault::read_part_(const xsynapse::note::Note& note, const xsynapse::note::Section& section, const std::filesystem::path& file) const
{
    const bool packed = section.place == xsynapse::note::Place::Packed;
    const std::filesystem::path part = packed ? this->packedFile_(note.id, section.number)
        : this->partsFolder_(file) / std::to_string(section.number);
    std::error_code error;

    (void)xsynapse::vault::inside(this->_root, part.lexically_relative(this->_root));
    if (std::filesystem::is_symlink(part, error))
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnauthorizedCall,
            "a link is not a detail: " + xsynapse::vault::utf8(part.filename()));

    const std::optional<std::string> content = x::app::read_file(part);
    // Never read as empty: the next save would lose it
    if (!content)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read,
            "detail of " + note.id + "." + std::to_string(section.number) + " is missing: " + xsynapse::vault::utf8(part));
    return packed ? xsynapse::vault::unpack(*content) : xsynapse::note::trim_body(*content);
}

xsynapse::note::Note xsynapse::vault::Vault::load(std::string_view relative) const
{
    const std::filesystem::path file = this->file(relative);
    const std::optional<std::string> content = x::app::read_file(file);

    if (!content)
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId,
            "no note there: " + std::string(relative));
    xsynapse::note::Note note = xsynapse::note::parse(*content);
    for (xsynapse::note::Section& section: note.sections)
        if (section.place != xsynapse::note::Place::Inline)
            section.detail = this->read_part_(note, section, file);
    return note;
}

void xsynapse::vault::Vault::writeParts_(const xsynapse::note::Note& note, const std::filesystem::path& file) const
{
    for (const xsynapse::note::Section& section: note.sections) {
        if (section.place == xsynapse::note::Place::Inline) continue;
        const bool packed = section.place == xsynapse::note::Place::Packed;
        const std::filesystem::path part = packed ? this->packedFile_(note.id, section.number)
            : this->partsFolder_(file) / std::to_string(section.number);
        std::error_code error;

        if (std::filesystem::is_symlink(part, error) || std::filesystem::is_symlink(part.parent_path(), error))
            throw utils::exception::ErrorException(utils::exception::InternalCode::UnauthorizedCall,
                "a link is in the way: " + xsynapse::vault::utf8(part));
        x::app::write_file(part, packed ? xsynapse::vault::pack(section.detail) : section.detail + "\n");
    }
}

void xsynapse::vault::Vault::removeParts_(const xsynapse::note::Note& note, const std::filesystem::path& file) const
{
    std::set<std::filesystem::path> used;
    std::set<std::filesystem::path> found;
    std::error_code error;

    for (const xsynapse::note::Section& section: note.sections) {
        if (section.place == xsynapse::note::Place::File)
            used.insert(this->partsFolder_(file) / std::to_string(section.number));
        else if (section.place == xsynapse::note::Place::Packed)
            used.insert(this->packedFile_(note.id, section.number));
    }
    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(this->partsFolder_(file), error))
        found.insert(entry.path());
    const std::string prefix = xsynapse::note::slug(note.id) + ".";
    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(this->_root / ".xsynapse" / "store", error))
        if (xsynapse::vault::utf8(entry.path().filename()).starts_with(prefix)) found.insert(entry.path());

    for (const std::filesystem::path& part: found)
        if (!used.contains(part)) (void)std::filesystem::remove(part, error);
    if (std::filesystem::is_empty(this->partsFolder_(file), error)) (void)std::filesystem::remove(this->partsFolder_(file), error);
}

void xsynapse::vault::Vault::place_(xsynapse::note::Note& note) const
{
    const xsynapse::note::Place away = this->_config.storage == xsynapse::vault::Storage::Packed
        ? xsynapse::note::Place::Packed : xsynapse::note::Place::File;

    for (xsynapse::note::Section& section: note.sections)
        section.place = section.detail.size() > PART_LIMIT ? away : xsynapse::note::Place::Inline;
}

void xsynapse::vault::Vault::replace(xsynapse::note::Note& note, std::string_view relative) const
{
    const std::filesystem::path file = this->file(relative);

    this->place_(note);
    this->writeParts_(note, file);
    x::app::write_file(file, xsynapse::note::serialize(note));
    this->removeParts_(note, file);
}

void xsynapse::vault::Vault::save(xsynapse::note::Note& note, std::string_view relative) const
{
    const std::filesystem::path file = this->file(relative);

    this->place_(note);
    // The version replaced is kept whole, its details inside
    std::error_code error;
    bool changed = true;
    if (std::filesystem::exists(file, error)) {
        xsynapse::note::Note old = this->load(relative);
        for (xsynapse::note::Section& section: old.sections)
            section.place = xsynapse::note::Place::Inline;
        xsynapse::note::Note fresh = note;
        for (xsynapse::note::Section& section: fresh.sections)
            section.place = xsynapse::note::Place::Inline;
        const std::string before = xsynapse::note::serialize(old);
        changed = before != xsynapse::note::serialize(fresh);
        if (changed) this->_archive.keep(old.id, before);
    }

    // Parts first: a note never points at a detail not written yet
    this->writeParts_(note, file);
    const std::string content = xsynapse::note::serialize(note);
    // Written again when only a big detail changed: its date tells the index to read the note
    if (changed || x::app::read_file(file) != content) x::app::write_file(file, content);
    this->removeParts_(note, file);
}

void xsynapse::vault::Vault::removeFiles_(const std::string& relative, const std::string& id) const
{
    const std::filesystem::path file = this->file(relative);
    std::error_code error;

    (void)std::filesystem::remove(file);
    (void)std::filesystem::remove_all(this->partsFolder_(file), error);
    const std::string prefix = xsynapse::note::slug(id) + ".";
    std::vector<std::filesystem::path> packed;
    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(this->_root / ".xsynapse" / "store", error))
        if (xsynapse::vault::utf8(entry.path().filename()).starts_with(prefix)) packed.push_back(entry.path());
    for (const std::filesystem::path& part: packed)
        (void)std::filesystem::remove(part, error);
}

void xsynapse::vault::Vault::remove(std::string_view relative) const
{
    xsynapse::note::Note note = this->load(relative);
    const std::string id = note.id;

    for (xsynapse::note::Section& section: note.sections)
        section.place = xsynapse::note::Place::Inline;
    this->_archive.discard(relative, xsynapse::note::serialize(note));
    this->removeFiles_(std::string(relative), id);
}

void xsynapse::vault::Vault::move(std::string_view from, std::string_view to) const
{
    std::error_code error;

    if (from == to) return;
    if (std::filesystem::exists(this->file(to), error))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Override,
            "a note is already there: " + std::string(to));
    xsynapse::note::Note note = this->load(from);
    // Written at its new place before the old one is removed: never lost in between
    this->save(note, to);
    std::filesystem::path old = this->file(from);
    (void)std::filesystem::remove(old);
    (void)std::filesystem::remove_all(this->partsFolder_(old), error);
}

std::string xsynapse::vault::Vault::restore(std::string_view entry) const
{
    const xsynapse::vault::Trashed trashed = this->_archive.trashed(entry);
    const std::optional<std::string> content = x::app::read_file(trashed.file);

    if (!content)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "trash unreadable: " + trashed.relative);
    xsynapse::note::Note note = xsynapse::note::parse(*content);
    const std::filesystem::path place = xsynapse::vault::from_utf8(trashed.relative);
    std::error_code error;
    // The place may have been taken since
    const std::string relative = std::filesystem::exists(this->file(trashed.relative), error)
        ? this->pathFor(note, xsynapse::vault::utf8(place.parent_path())) : trashed.relative;

    this->save(note, relative);
    this->_archive.forget(entry);
    return relative;
}

std::string xsynapse::vault::Vault::pathFor(const xsynapse::note::Note& note, std::string_view folder) const
{
    const std::string prefix = folder.empty() ? "" : xsynapse::vault::safe_folder(folder) + "/";
    std::string name = xsynapse::note::slug(note.title);
    std::error_code error;

    // Below the usual limit of a file name, cut between two characters
    if (name.size() > 80) {
        std::size_t end = 80;
        while (end > 0 && (static_cast<unsigned char>(name[end]) & 0xc0) == 0x80)
            --end;
        name.resize(end);
    }
    std::string relative = prefix + name + ".syn";
    if (std::filesystem::exists(this->file(relative), error)) relative = prefix + name + "-" + note.id + ".syn";
    return relative;
}
