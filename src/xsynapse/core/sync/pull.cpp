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
##  @file pull.cpp

File Description:
##  What the repository of the user has, brought in and its conflicts settled
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/vault/packing.hpp"
#include "xsynapse/core/vault/places.hpp"
#include "xsynapse/core/note/format.hpp"
#include "xsynapse/core/sync/merge.hpp"
#include "xsynapse/core/sync/Repo.hpp"
#include "xsynapse/core/sync/sync.hpp"
#include <x/app/paths/files.hpp>
#include <algorithm>
#include <set>

// One vault of one repository while a merge is open
struct Merging {
    const xsynapse::vault::Vault& vault;
    xsynapse::sync::Repo repo;
    std::string prefix; // of the vault in the repository, "" or "a/b/"
};

static Merging merging_of(const xsynapse::vault::Vault& vault)
{
    std::optional<xsynapse::sync::Repo> repo = xsynapse::sync::Repo::of(vault.root());

    if (!repo)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            vault.name() + " is in no repository (xsynapse sync init)");
    const std::string scope = repo->relative(vault.root());
    return {vault, std::move(*repo), scope.empty() ? "" : scope + "/"};
}

// A note as a revision has it, its details with it
static std::optional<xsynapse::note::Note> note_at(const Merging& merging, std::string_view revision, const std::string& file)
{
    const std::optional<std::string> text = merging.repo.show(revision, file);

    if (!text) return std::nullopt;
    xsynapse::note::Note note = xsynapse::note::parse(*text);
    const std::string parts = file.substr(0, file.size() - 4) + ".parts/";
    for (xsynapse::note::Section& section: note.sections) {
        if (section.place == xsynapse::note::Place::Inline) continue;
        const bool packed = section.place == xsynapse::note::Place::Packed;
        const std::string part = packed
            ? merging.prefix + ".xsynapse/store/" + xsynapse::note::slug(note.id) + "." + std::to_string(section.number) + ".zst"
            : parts + std::to_string(section.number);
        const std::optional<std::string> content = merging.repo.show(revision, part);
        if (!content)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "a detail is missing: " + part);
        section.detail = packed ? xsynapse::vault::unpack(*content) : xsynapse::note::trim_body(*content);
    }
    return note;
}

// The version of one side on disk and staged, removed when that side has none
static void take(const Merging& merging, const std::string& file, const bool ours)
{
    if (merging.repo.run({"checkout", ours ? "--ours" : "--theirs", "--", file}).code != 0) {
        (void)merging.repo.check({"rm", "--quiet", "--force", "--ignore-unmatch", "--", file});
        return;
    }
    (void)merging.repo.check({"add", "--", file});
}

static void merge_note(const Merging& merging, const std::string& file, xsynapse::sync::Pulled& pulled)
{
    const std::optional<xsynapse::note::Note> ours = note_at(merging, "HEAD", file);
    const std::optional<xsynapse::note::Note> theirs = note_at(merging, "MERGE_HEAD", file);

    // Deleted on one side, changed on the other: the text is kept
    if (!ours || !theirs) {
        take(merging, file, ours.has_value());
        pulled.notes.push_back(file + ": deleted on one side, the changed version kept");
        return;
    }
    const std::string start = merging.repo.check({"merge-base", "HEAD", "MERGE_HEAD"});
    const std::optional<xsynapse::note::Note> base = note_at(merging, start.substr(0, start.find('\n')), file);
    xsynapse::sync::Merged merged = xsynapse::sync::merge_notes(base ? &*base : nullptr, *ours, *theirs);
    // A readable file first: save reads the one it replaces. Fails when git merged it already
    (void)merging.repo.run({"checkout", "--ours", "--", file});
    merging.vault.save(merged.note, file.substr(merging.prefix.size()));
    pulled.merged.insert(pulled.merged.end(), merged.kept.begin(), merged.kept.end());
}

static bool newer_is_ours(const Merging& merging, const std::string& file)
{
    const std::optional<xsynapse::note::Note> ours = note_at(merging, "HEAD", file);
    const std::optional<xsynapse::note::Note> theirs = note_at(merging, "MERGE_HEAD", file);

    if (!ours || !theirs) return ours.has_value();
    return ours->edited >= theirs->edited;
}

static bool is_note(const Merging& merging, const std::string& file)
{
    return file.starts_with(merging.prefix) && file.ends_with(".syn");
}

// A file that is no note: ours kept, theirs beside it
static void keep_both(const Merging& merging, const std::string& file, xsynapse::sync::Pulled& pulled)
{
    const std::string relative = file.starts_with(merging.prefix) ? file.substr(merging.prefix.size()) : "";

    if (relative.starts_with("files/")) {
        const std::optional<std::string> theirs = merging.repo.show("MERGE_HEAD", file);
        const std::filesystem::path path = merging.repo.root() / xsynapse::vault::from_utf8(file);
        std::filesystem::path other = path;
        other.replace_extension(".theirs" + path.extension().string());
        if (theirs) x::app::write_file(other, *theirs, x::app::Access::Shared);
        if (theirs) pulled.notes.push_back(file + ": both versions kept");
    }
    take(merging, file, true);
}

// The note a detail kept outside belongs to, "" for another file
static std::string owner_of(const Merging& merging, const std::string& file)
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

static void settle(const Merging& merging, const std::vector<std::string>& files, xsynapse::sync::Pulled& pulled)
{
    const xsynapse::vault::Conflicts policy = merging.vault.config().conflicts;
    std::set<std::string> notes;

    for (const std::string& file: files) {
        if (policy == xsynapse::vault::Conflicts::Ask) {
            // Readable while it waits: our version, still marked as a conflict
            (void)merging.repo.run({"checkout", "--ours", "--", file});
            pulled.conflicts.push_back(file);
            continue;
        }
        if (is_note(merging, file)) {
            notes.insert(file);
            continue;
        }
        const std::string owner = owner_of(merging, file);
        if (owner.empty()) {
            keep_both(merging, file, pulled);
            continue;
        }
        // A detail changed twice: its note is merged even when git managed its file
        notes.insert(owner);
        take(merging, file, policy != xsynapse::vault::Conflicts::Newest || newer_is_ours(merging, owner));
    }
    // Notes last: saving one writes its parts again
    for (const std::string& note: notes) {
        if (policy != xsynapse::vault::Conflicts::Newest) merge_note(merging, note, pulled);
        else if (std::ranges::find(files, note) != files.end()) take(merging, note, newer_is_ours(merging, note));
    }
}

static void finish(const Merging& merging)
{
    const std::string scope = merging.prefix.empty() ? "." : merging.prefix;

    (void)merging.repo.check({"add", "--all", "--", scope});
    (void)merging.repo.check({"commit", "--no-edit"});
}

xsynapse::sync::Pulled xsynapse::sync::pull(const xsynapse::vault::Vault& vault)
{
    const Merging merging = merging_of(vault);
    xsynapse::sync::Pulled pulled;

    if (merging.repo.merging())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Override,
            "a merge waits for its conflicts to be settled (xsynapse sync resolve)");
    // What is not committed could not be merged
    (void)xsynapse::sync::commit(vault);
    (void)merging.repo.check({"fetch"});
    const std::string before = merging.repo.check({"rev-parse", "HEAD"});
    const xsynapse::sync::Done done = merging.repo.run({"merge", "--no-edit", "@{u}"});
    if (done.code != 0) {
        const std::vector<std::string> files = xsynapse::sync::split_zero(
            merging.repo.check({"diff", "--name-only", "--diff-filter=U", "-z"}));
        if (files.empty())
            throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "git merge failed:\n" + done.output);
        settle(merging, files, pulled);
        if (pulled.conflicts.empty()) finish(merging);
    }
    pulled.updated = merging.repo.check({"rev-parse", "HEAD"}) != before;
    return pulled;
}

void xsynapse::sync::resolve(const xsynapse::vault::Vault& vault, const std::string& file, const bool ours)
{
    const Merging merging = merging_of(vault);
    const std::vector<std::string> files = xsynapse::sync::split_zero(
        merging.repo.check({"diff", "--name-only", "--diff-filter=U", "-z"}));

    if (std::ranges::find(files, file) == files.end())
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "no conflict on " + file);
    take(merging, file, ours);
    if (files.size() == 1) finish(merging);
}
