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
##  @file Archive.cpp

File Description:
##  History and trash on disk
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/vault/Archive.hpp"
#include "xsynapse/core/vault/places.hpp"
#include "xsynapse/core/note/Note.hpp"
#include <x/app/paths/files.hpp>
#include <algorithm>
#include <chrono>

// history/<vault>/<id>/<stamp>.syn and trash/<vault>/<stamp>/<path in the vault>
static std::string stamp_now(void)
{
    const std::chrono::milliseconds now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch());

    return std::to_string(now.count());
}

// A new name even for two writes in the same millisecond
static std::string free_stamp(const std::filesystem::path& folder, std::string_view suffix)
{
    std::string stamp = stamp_now();

    for (unsigned i = 1; std::filesystem::exists(folder / (stamp + std::string(suffix))); ++i)
        stamp = stamp_now() + "-" + std::to_string(i);
    return stamp;
}

static bool newer(const std::string& left, const std::string& right)
{
    // Same length for centuries: the text order is the time order
    return left > right;
}

void xsynapse::vault::Archive::keep(std::string_view id, std::string_view text) const
{
    const std::filesystem::path folder = this->_history / xsynapse::vault::from_utf8(xsynapse::note::slug(id));

    x::app::make_private_folder(folder);
    x::app::write_file(folder / (free_stamp(folder, ".syn") + ".syn"), text);

    const std::vector<xsynapse::vault::Version> versions = this->versions(id);
    for (std::size_t i = this->_kept; i < versions.size(); ++i)
        (void)std::filesystem::remove(versions[i].file);
}

std::vector<xsynapse::vault::Version> xsynapse::vault::Archive::versions(std::string_view id) const
{
    const std::filesystem::path folder = this->_history / xsynapse::vault::from_utf8(xsynapse::note::slug(id));
    std::vector<xsynapse::vault::Version> versions;
    std::error_code error;

    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(folder, error))
        if (entry.path().extension() == ".syn")
            versions.push_back({.stamp = xsynapse::vault::utf8(entry.path().stem()), .file = entry.path()});
    std::ranges::sort(versions, newer, &xsynapse::vault::Version::stamp);
    return versions;
}

void xsynapse::vault::Archive::discard(std::string_view relative, std::string_view text) const
{
    x::app::make_private_folder(this->_trash);
    const std::string entry = free_stamp(this->_trash, "");

    x::app::write_file(this->_trash / entry / xsynapse::vault::from_utf8(relative), text);
}

std::vector<xsynapse::vault::Trashed> xsynapse::vault::Archive::trashed(void) const
{
    std::vector<xsynapse::vault::Trashed> notes;
    std::error_code error;

    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(this->_trash, error)) {
        if (!entry.is_directory()) continue;
        for (const std::filesystem::directory_entry& file: std::filesystem::recursive_directory_iterator(entry.path())) {
            if (file.path().extension() != ".syn") continue;
            notes.push_back({
                .entry = xsynapse::vault::utf8(entry.path().filename()),
                .relative = xsynapse::vault::utf8(file.path().lexically_relative(entry.path())),
                .file = file.path(),
            });
        }
    }
    std::ranges::sort(notes, newer, &xsynapse::vault::Trashed::entry);
    return notes;
}

xsynapse::vault::Trashed xsynapse::vault::Archive::trashed(std::string_view entry) const
{
    for (xsynapse::vault::Trashed& note: this->trashed())
        if (note.entry == entry) return note;
    throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId,
        "not in the trash: " + std::string(entry));
}

void xsynapse::vault::Archive::forget(std::string_view entry) const
{
    // Only an entry listed: never a path built from the text given
    const xsynapse::vault::Trashed note = this->trashed(entry);

    (void)std::filesystem::remove_all(this->_trash / xsynapse::vault::from_utf8(note.entry));
}

std::size_t xsynapse::vault::Archive::empty(void) const
{
    const std::size_t count = this->trashed().size();

    (void)std::filesystem::remove_all(this->_trash);
    return count;
}

xsynapse::vault::Archive::Archive(const std::filesystem::path& data, std::string_view vault, const std::size_t kept)
: _history{data / "history" / xsynapse::vault::from_utf8(xsynapse::note::slug(vault))},
  _trash{data / "trash" / xsynapse::vault::from_utf8(xsynapse::note::slug(vault))}, _kept{kept}
{
    /* Nothing */
}
