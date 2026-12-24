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
##  @file conflicts.cpp

File Description:
##  A merge left open: the sides of a file, what is staged, the versions of a note
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/sync/conflicts.hpp"
#include "xsynapse/core/vault/packing.hpp"
#include "xsynapse/core/vault/places.hpp"
#include "xsynapse/core/note/format.hpp"
#include <algorithm>
#include <cctype>
#include <set>

static std::string store_of(const xsynapse::sync::Merging& merging, const std::string& id)
{
    return merging.prefix + ".xsynapse/store/" + xsynapse::note::slug(id) + ".";
}

// A note as a revision has it, its details with it
static std::optional<xsynapse::note::Note> note_at(const xsynapse::sync::Merging& merging, std::string_view revision, const std::string& file)
{
    const std::optional<std::string> text = merging.repo.show(revision, file);

    if (!text) return std::nullopt;
    xsynapse::note::Note note = xsynapse::note::parse(*text);
    const std::string parts = file.substr(0, file.size() - 4) + ".parts/";
    for (xsynapse::note::Section& section: note.sections) {
        if (section.place == xsynapse::note::Place::Inline) continue;
        const bool packed = section.place == xsynapse::note::Place::Packed;
        const std::string part = packed
            ? store_of(merging, note.id) + std::to_string(section.number) + ".zst"
            : parts + std::to_string(section.number);
        const std::optional<std::string> content = merging.repo.show(revision, part);
        if (!content)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "a detail is missing: " + part);
        section.detail = packed ? xsynapse::vault::unpack(*content) : xsynapse::note::trim_body(*content);
    }
    return note;
}

std::vector<std::string> xsynapse::sync::unmerged_of(const xsynapse::sync::Repo& repo)
{
    return xsynapse::sync::split_zero(repo.check({"diff", "--name-only", "--diff-filter=U", "-z"}));
}

bool xsynapse::sync::has_side(const xsynapse::sync::Repo& repo, const std::string& file, const bool ours)
{
    // "<mode> <object> <stage>\t<file>": 2 is ours, 3 theirs
    return repo.check({"ls-files", "--unmerged", "-z", "--", file}).find(ours ? " 2\t" : " 3\t") != std::string::npos;
}

void xsynapse::sync::take(const xsynapse::sync::Repo& repo, const std::string& file, const bool ours)
{
    if (repo.check({"ls-files", "--unmerged", "-z", "--", file}).empty()) return;
    // Only a side known to have no version removes: a failed checkout must not
    if (!xsynapse::sync::has_side(repo, file, ours)) {
        (void)repo.check({"rm", "--quiet", "--force", "--ignore-unmatch", "--", file});
        return;
    }
    (void)repo.check({"checkout", ours ? "--ours" : "--theirs", "--", file});
    (void)repo.check({"add", "--", file});
}

void xsynapse::sync::stage(const xsynapse::sync::Repo& repo, const std::string& path)
{
    // Refused for a path that is nowhere. The commit fails when something stays unsettled
    (void)repo.run({"add", "--all", "--", path});
}

std::optional<std::string> xsynapse::sync::vault_of(const xsynapse::sync::Repo& repo, const std::string& file)
{
    std::filesystem::path folder = xsynapse::vault::from_utf8(file).parent_path();

    while (true) {
        if (xsynapse::vault::is_vault(repo.root() / folder))
            return folder.empty() ? "" : xsynapse::vault::utf8(folder) + "/";
        // The top of the repository has been looked at
        if (folder.empty()) return std::nullopt;
        folder = folder.parent_path();
    }
}

std::optional<std::string> xsynapse::sync::path_of(const xsynapse::sync::Merging& merging, std::string_view revision, const std::string& id)
{
    // The id goes into a pattern
    if (id.empty() || !std::ranges::all_of(id, [](const unsigned char c) {return std::isalnum(c) != 0;})) return std::nullopt;
    const xsynapse::sync::Done done = merging.repo.run({"grep", "--files-with-matches", "-z", "-G", "-e", "^id " + id + "[[:space:]]*$",
        std::string(revision), "--", merging.prefix.empty() ? "." : merging.prefix});

    // 1: nothing matches. Anything else must not pass for "deleted"
    if (done.code == 1) return std::nullopt;
    if (done.code != 0) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "git grep failed:\n" + done.output);
    for (const std::string& match: xsynapse::sync::split_zero(done.output)) {
        const std::string file = match.substr(match.find(':') + 1);
        if (!file.ends_with(".syn")) continue;
        // A line of a text may look like the one of the header
        const std::optional<std::string> text = merging.repo.show(revision, file);
        if (text && xsynapse::note::parse(*text).id == id) return file;
    }
    return std::nullopt;
}

// The same note under another name on that side
static void find_elsewhere(const xsynapse::sync::Merging& merging, std::string_view revision, const std::string& id,
    std::optional<xsynapse::note::Note>& note, std::string& path)
{
    const std::optional<std::string> renamed = xsynapse::sync::path_of(merging, revision, id);

    if (!renamed) return;
    note = note_at(merging, revision, *renamed);
    path = *renamed;
}

xsynapse::sync::Versions xsynapse::sync::versions_of(const xsynapse::sync::Merging& merging, const std::string& file)
{
    const std::string found = merging.repo.check({"merge-base", "HEAD", "MERGE_HEAD"});
    const std::string start = found.substr(0, found.find('\n'));
    xsynapse::sync::Versions versions{
        .ours = note_at(merging, "HEAD", file),
        .theirs = note_at(merging, "MERGE_HEAD", file),
        .base = note_at(merging, start, file),
        .ourPath = file,
        .theirPath = file,
    };

    // Two notes under one name are no versions of one another
    if (versions.ours && versions.theirs && versions.ours->id != versions.theirs->id) {
        versions.base.reset();
        return versions;
    }
    if (!versions.ours && !versions.theirs) return versions;
    const std::string id = versions.ours ? versions.ours->id : versions.theirs->id;
    std::string unused;
    if (!versions.ours) find_elsewhere(merging, "HEAD", id, versions.ours, versions.ourPath);
    if (!versions.theirs) find_elsewhere(merging, "MERGE_HEAD", id, versions.theirs, versions.theirPath);
    if (!versions.base || versions.base->id != id) {
        versions.base.reset();
        find_elsewhere(merging, start, id, versions.base, unused);
    }
    return versions;
}

void xsynapse::sync::stage_note(const xsynapse::sync::Merging& merging, const std::string& file, const std::string& id)
{
    xsynapse::sync::stage(merging.repo, file);
    xsynapse::sync::stage(merging.repo, file.substr(0, file.size() - 4) + ".parts");
    // Only the packed details of this note: another one may still be in conflict
    const std::string start = store_of(merging, id);
    const std::vector<std::string> packed = xsynapse::sync::split_zero(merging.repo.check(
        {"ls-files", "-z", "--cached", "--others", "--", merging.prefix + ".xsynapse/store"}));
    for (const std::string& part: std::set<std::string>(packed.begin(), packed.end()))
        if (part.starts_with(start)) xsynapse::sync::stage(merging.repo, part);
}

void xsynapse::sync::write_note(const xsynapse::sync::Merging& merging, xsynapse::note::Note note, const std::string& file)
{
    merging.vault.replace(note, file.substr(merging.prefix.size()));
    xsynapse::sync::stage_note(merging, file, note.id);
}

void xsynapse::sync::keep_version(const xsynapse::sync::Merging& merging, xsynapse::note::Note note)
{
    for (xsynapse::note::Section& section: note.sections)
        section.place = xsynapse::note::Place::Inline;
    merging.vault.archive().keep(note.id, xsynapse::note::serialize(note));
}
