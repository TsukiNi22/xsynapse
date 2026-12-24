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
##  @file merge.cpp

File Description:
##  Two versions of a note merged section by section
\**************************************************************/

#include "xsynapse/core/sync/merge.hpp"
#include <algorithm>

static bool same(const xsynapse::note::Section& first, const xsynapse::note::Section& second)
{
    return first.name == second.name && first.brief == second.brief && first.detail == second.detail;
}

static const xsynapse::note::Section* numbered(const std::vector<xsynapse::note::Section>& sections, const unsigned number)
{
    const auto it = std::ranges::find(sections, number, &xsynapse::note::Section::number);

    return it == sections.end() ? nullptr : &*it;
}

// The side that changed it, ours when both or none did
template<typename T>
static const T& chosen(const T* base, const T& ours, const T& theirs)
{
    return base != nullptr && ours == *base ? theirs : ours;
}

static void keep_theirs(xsynapse::sync::Merged& merged, const xsynapse::note::Section& theirs)
{
    xsynapse::note::Section copy = theirs;

    copy.number = merged.note.next++;
    copy.name += " (theirs)";
    merged.kept.push_back(merged.note.id + "." + std::to_string(copy.number) + " " + copy.name);
    merged.note.sections.push_back(std::move(copy));
}

xsynapse::sync::Merged xsynapse::sync::merge_notes(const xsynapse::note::Note* base, const xsynapse::note::Note& ours, const xsynapse::note::Note& theirs)
{
    static const std::vector<xsynapse::note::Section> NONE;
    const std::vector<xsynapse::note::Section>& before = base == nullptr ? NONE : base->sections;
    xsynapse::sync::Merged merged;

    merged.note = ours;
    merged.note.sections.clear();
    merged.note.title = chosen(base == nullptr ? nullptr : &base->title, ours.title, theirs.title);
    merged.note.tags = chosen(base == nullptr ? nullptr : &base->tags, ours.tags, theirs.tags);
    merged.note.aliases = chosen(base == nullptr ? nullptr : &base->aliases, ours.aliases, theirs.aliases);
    merged.note.next = std::max(ours.next, theirs.next);
    if (theirs.edited > ours.edited) {
        merged.note.edited = theirs.edited;
        merged.note.editedBy = theirs.editedBy;
    }

    for (const xsynapse::note::Section& mine: ours.sections) {
        const xsynapse::note::Section* other = numbered(theirs.sections, mine.number);
        const xsynapse::note::Section* old = numbered(before, mine.number);
        if (other == nullptr) {
            // Deleted there: gone when untouched here, else kept
            if (old == nullptr || !same(mine, *old)) merged.note.sections.push_back(mine);
        } else if (same(mine, *other) || (old != nullptr && same(*other, *old))) {
            merged.note.sections.push_back(mine);
        } else if (old != nullptr && same(mine, *old)) {
            merged.note.sections.push_back(*other);
        } else {
            merged.note.sections.push_back(mine);
            keep_theirs(merged, *other);
        }
    }
    for (const xsynapse::note::Section& other: theirs.sections) {
        if (numbered(ours.sections, other.number) != nullptr) continue;
        const xsynapse::note::Section* old = numbered(before, other.number);
        // Added there, or deleted here and changed there
        if (old == nullptr || !same(other, *old)) merged.note.sections.push_back(other);
    }
    return merged;
}
