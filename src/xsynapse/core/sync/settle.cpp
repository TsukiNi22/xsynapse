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
##  @file settle.cpp

File Description:
##  Settling the files of one vault left in conflict: no text written on a side is lost
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/vault/places.hpp"
#include "xsynapse/core/sync/settle.hpp"
#include "xsynapse/core/note/format.hpp"
#include "xsynapse/core/sync/merge.hpp"
#include <x/app/paths/files.hpp>
#include <algorithm>
#include <optional>
#include <map>

static bool is_note(const xsynapse::sync::Merging& merging, const std::string& file)
{
    return file.starts_with(merging.prefix) && file.ends_with(".syn");
}

// Markers git left: both versions are in the text
static bool marked(std::string_view text)
{
    return (text.starts_with("<<<<<<< ") || text.find("\n<<<<<<< ") != std::string_view::npos)
        && text.find("\n>>>>>>> ") != std::string_view::npos;
}

// A free name next to `file`: "a.png" gives "a.theirs.png"
static std::string free_beside(const std::filesystem::path& root, const std::string& file, const std::string& mark)
{
    const std::filesystem::path path = xsynapse::vault::from_utf8(file);
    std::filesystem::path other;

    for (unsigned i = 1; other.empty() || std::filesystem::exists(root / other); ++i) {
        std::filesystem::path suffix = "." + mark + (i == 1 ? "" : "-" + std::to_string(i));
        suffix += path.extension();
        other = path;
        other.replace_extension(suffix);
    }
    return xsynapse::vault::utf8(other);
}

static std::string write_beside(const xsynapse::sync::Repo& repo, const std::string& file, const std::string& mark, const std::string& content)
{
    const std::string other = free_beside(repo.root(), file, mark);

    x::app::write_file(repo.root() / xsynapse::vault::from_utf8(other), content, x::app::Access::Shared);
    xsynapse::sync::stage(repo, other);
    return other;
}

// The note a detail kept outside belongs to, "" for another file
static std::string owner_of(const xsynapse::sync::Merging& merging, const std::string& file)
{
    const std::size_t parts = file.rfind(".parts/");
    const std::string store = merging.prefix + ".xsynapse/store/";

    if (parts != std::string::npos) return file.substr(0, parts) + ".syn";
    if (!file.starts_with(store)) return "";
    const std::string id = file.substr(store.size(), file.find('.', store.size()) - store.size());
    for (const std::string& path: merging.vault.notes()) {
        try {
            if (xsynapse::note::slug(merging.vault.load(path).id) == id) return merging.prefix + path;
        } catch (const utils::exception::IException&) {
            // A note in conflict cannot be read: it is in the list by itself
        }
    }
    return "";
}

// A file that is no note: ours under its name, theirs beside it
static void keep_both(const xsynapse::sync::Merging& merging, const std::string& file, xsynapse::sync::Pulled& pulled)
{
    const bool ours = xsynapse::sync::has_side(merging.repo, file, true);
    const bool theirs = xsynapse::sync::has_side(merging.repo, file, false);

    if (ours && theirs) {
        const std::optional<std::string> content = merging.repo.show(":3", file);
        if (!content) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "their version cannot be read");
        const std::string other = write_beside(merging.repo, file, "theirs", *content);
        pulled.notes.push_back(file + ": both versions kept, theirs in " + other);
    } else if (ours || theirs) {
        pulled.notes.push_back(file + ": deleted on one side, the changed version kept");
    }
    xsynapse::sync::take(merging.repo, file, ours);
}

// Two notes under one name: the second one gets a name of its own
static void put_beside(const xsynapse::sync::Merging& merging, const std::string& file, xsynapse::note::Note second,
    xsynapse::sync::Pulled& pulled)
{
    const std::optional<std::string> used = xsynapse::sync::path_of(merging, "HEAD", second.id);

    // Our side has it under another name: one id for one note
    if (used && *used != file) second.id = xsynapse::note::new_id();
    const std::string folder = xsynapse::vault::utf8(xsynapse::vault::from_utf8(file.substr(merging.prefix.size())).parent_path());
    const std::string beside = merging.prefix + merging.vault.pathFor(second, folder);

    xsynapse::sync::write_note(merging, second, beside);
    pulled.notes.push_back(file + ": two notes under one name, both kept, the second one is in " + beside);
}

// false: no side has the note, its details are not dealt with
static bool settle_note(const xsynapse::sync::Merging& merging, const std::string& file, const std::vector<std::string>& files,
    xsynapse::sync::Pulled& pulled)
{
    const xsynapse::sync::Versions versions = xsynapse::sync::versions_of(merging, file);

    // Neither side has it there any more: renamed on both
    if (!versions.ours && !versions.theirs) {
        xsynapse::sync::take(merging.repo, file, true);
        return false;
    }
    if (!versions.ours || !versions.theirs) {
        xsynapse::sync::write_note(merging, versions.ours ? *versions.ours : *versions.theirs, file);
        pulled.notes.push_back(file + ": deleted on one side, the changed version kept");
        return true;
    }
    if (versions.ours->id != versions.theirs->id) {
        put_beside(merging, file, *versions.theirs, pulled);
        xsynapse::sync::write_note(merging, *versions.ours, file);
        return true;
    }
    const std::string moved = versions.ourPath != file ? versions.ourPath : versions.theirPath != file ? versions.theirPath : "";
    // Renamed differently on both sides: each name keeps what its side wrote
    if (!moved.empty() && std::ranges::find(files, moved) != files.end()) {
        const bool here = versions.ourPath == file;
        xsynapse::note::Note note = here ? *versions.ours : *versions.theirs;
        if (!here) note.id = xsynapse::note::new_id();
        xsynapse::sync::write_note(merging, note, file);
        pulled.notes.push_back(file + ": renamed differently on both sides, both kept");
        return true;
    }
    const xsynapse::sync::Merged merged = xsynapse::sync::merge_notes(versions.base ? &*versions.base : nullptr,
        *versions.ours, *versions.theirs, merging.vault.config().conflicts == xsynapse::vault::Conflicts::Newest);
    // A rename git did not see: the merged note goes where the side put it
    const bool away = !moved.empty() && std::filesystem::exists(merging.repo.root() / xsynapse::vault::from_utf8(moved));

    xsynapse::sync::keep_version(merging, *versions.ours);
    if (!merged.older.empty()) xsynapse::sync::keep_version(merging, *versions.theirs);
    xsynapse::sync::write_note(merging, merged.note, away ? moved : file);
    if (away) {
        (void)merging.repo.check({"rm", "--quiet", "--force", "--ignore-unmatch", "--", file});
        (void)merging.repo.run({"rm", "-r", "--quiet", "--force", "--ignore-unmatch", "--", file.substr(0, file.size() - 4) + ".parts"});
    }
    pulled.merged.insert(pulled.merged.end(), merged.kept.begin(), merged.kept.end());
    for (const std::string& older: merged.older)
        pulled.notes.push_back(older + ": the newer text kept, the other one is in the history");
    return true;
}

void xsynapse::sync::settle(const xsynapse::sync::Merging& merging, const std::vector<std::string>& files, xsynapse::sync::Pulled& pulled)
{
    std::map<std::string, std::vector<std::string>> notes; // note, its details in conflict

    for (const std::string& file: files) {
        if (merging.vault.config().conflicts == xsynapse::vault::Conflicts::Ask) {
            // Readable while it waits: our version, theirs stays in git until the choice
            if (xsynapse::sync::has_side(merging.repo, file, true))
                (void)merging.repo.run({"checkout", "--ours", "--", file});
            continue;
        }
        if (is_note(merging, file)) {
            (void)notes[file];
            continue;
        }
        const std::string owner = owner_of(merging, file);
        if (!owner.empty()) {
            notes[owner].push_back(file);
            continue;
        }
        try {
            keep_both(merging, file, pulled);
        } catch (const utils::exception::IException& e) {
            pulled.notes.push_back(file + ": left in conflict, " + e.info());
        }
    }
    // Notes last: writing one writes its details again
    for (const auto &[note, parts]: notes) {
        try {
            const bool dealt = settle_note(merging, note, files, pulled);
            for (const std::string& part: parts) {
                if (dealt) xsynapse::sync::stage(merging.repo, part);
                else keep_both(merging, part, pulled);
            }
        } catch (const utils::exception::IException& e) {
            // In doubt nothing is chosen: the file stays with what git left in it
            pulled.notes.push_back(note + ": left in conflict, it cannot be merged: " + e.info());
        }
    }
}

// What git left in the file while it waits: our version, theirs when we deleted it
static std::optional<std::string> left_by_git(const xsynapse::sync::Repo& repo, const std::string& file)
{
    return repo.show(xsynapse::sync::has_side(repo, file, true) ? ":2" : ":3", file);
}

// true: the file was written since, and it is not git's own mix of the two
static bool edited_since(const std::optional<std::string>& working, const std::optional<std::string>& left)
{
    return working && left && *working != *left && !marked(*working);
}

std::vector<std::string> xsynapse::sync::take_file(const xsynapse::sync::Repo& repo, const std::string& file, const bool ours)
{
    const std::optional<std::string> working = x::app::read_file(repo.root() / xsynapse::vault::from_utf8(file));
    std::vector<std::string> said;

    if (edited_since(working, left_by_git(repo, file))) {
        if (ours && xsynapse::sync::has_side(repo, file, true)) {
            xsynapse::sync::stage(repo, file);
            return {file + ": kept as edited"};
        }
        said.push_back(file + ": what was edited is in " + write_beside(repo, file, "mine", *working));
    }
    xsynapse::sync::take(repo, file, ours);
    return said;
}

// The note as it is now, nullopt: not readable
static std::optional<xsynapse::note::Note> readable(const xsynapse::sync::Merging& merging, const std::string& file)
{
    try {
        return merging.vault.load(file.substr(merging.prefix.size()));
    } catch (const utils::exception::IException&) {
        return std::nullopt;
    }
}

static std::optional<xsynapse::sync::Versions> readable_versions(const xsynapse::sync::Merging& merging, const std::string& file)
{
    try {
        return xsynapse::sync::versions_of(merging, file);
    } catch (const utils::exception::IException&) {
        return std::nullopt;
    }
}

// The side asked has no note there: what was in the file goes to the trash
static std::vector<std::string> take_deletion(const xsynapse::sync::Merging& merging, const std::string& file, const bool ours,
    std::optional<xsynapse::note::Note> kept)
{
    std::vector<std::string> said;

    if (kept) {
        for (xsynapse::note::Section& section: kept->sections)
            section.place = xsynapse::note::Place::Inline;
        merging.vault.archive().discard(file.substr(merging.prefix.size()), xsynapse::note::serialize(*kept));
        said.push_back(file + ": deleted as that side did, a copy is in the trash");
        xsynapse::sync::take(merging.repo, file, ours);
        xsynapse::sync::stage_note(merging, file, kept->id);
        return said;
    }
    xsynapse::sync::take(merging.repo, file, ours);
    return said;
}

std::vector<std::string> xsynapse::sync::take_side(const xsynapse::sync::Merging& merging, const std::string& file, const bool ours)
{
    if (!is_note(merging, file)) {
        const std::string owner = owner_of(merging, file);
        if (owner.empty()) return xsynapse::sync::take_file(merging.repo, file, ours);
        const std::optional<xsynapse::note::Note> current = readable(merging, owner);
        if (current) xsynapse::sync::keep_version(merging, *current);
        xsynapse::sync::take(merging.repo, file, ours);
        return {};
    }
    const std::optional<std::string> working = x::app::read_file(merging.vault.file(file.substr(merging.prefix.size())));
    const bool edited = edited_since(working, left_by_git(merging.repo, file));
    const std::optional<xsynapse::note::Note> current = readable(merging, file);
    const bool there = xsynapse::sync::has_side(merging.repo, file, ours);

    if (current) xsynapse::sync::keep_version(merging, *current);
    // Throws with the reason: an edit that cannot be read is not written over
    else if (edited) (void)merging.vault.load(file.substr(merging.prefix.size()));
    if (edited && ours && there) {
        xsynapse::sync::stage_note(merging, file, current->id);
        return {file + ": kept as edited"};
    }
    const std::optional<xsynapse::sync::Versions> versions = readable_versions(merging, file);
    // Not readable: git's own version of that side, whole
    if (!versions) {
        xsynapse::sync::take(merging.repo, file, ours);
        xsynapse::sync::stage(merging.repo, file.substr(0, file.size() - 4) + ".parts");
        return {};
    }
    const std::optional<xsynapse::note::Note>& chosen = ours ? versions->ours : versions->theirs;
    const std::optional<xsynapse::note::Note>& other = ours ? versions->theirs : versions->ours;
    if (other) xsynapse::sync::keep_version(merging, *other);
    if (!there || !chosen) return take_deletion(merging, file, ours, current ? current : other);
    // Two notes, not two versions of one: the one asked takes the name, the other stays beside
    if (other && chosen->id != other->id) {
        xsynapse::sync::Pulled pulled;
        put_beside(merging, file, !ours && current ? *current : *other, pulled);
        xsynapse::sync::write_note(merging, *chosen, file);
        return pulled.notes;
    }
    // Theirs asked over an edit: the edit stays with it
    if (edited && versions->ours) {
        xsynapse::sync::Merged merged = xsynapse::sync::merge_notes(&*versions->ours, *current, *chosen);
        xsynapse::sync::write_note(merging, merged.note, file);
        merged.kept.push_back(file + ": what was edited while it waited is kept");
        return merged.kept;
    }
    xsynapse::sync::write_note(merging, *chosen, file);
    return {};
}
