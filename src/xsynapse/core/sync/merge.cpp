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

// The same text, the name maybe marked as theirs
static bool holds(const std::vector<xsynapse::note::Section>& sections, const xsynapse::note::Section& section)
{
    return std::ranges::any_of(sections, [&](const xsynapse::note::Section& other) {
        return other.brief == section.brief && other.detail == section.detail
            && (other.name == section.name || other.name == section.name + " (theirs)");
    });
}

static bool listed(const std::vector<std::string>& words, const std::string& word)
{
    return std::ranges::find(words, word) != words.end();
}

// What a side added is in, what a side removed is out
static std::vector<std::string> merged_words(const std::vector<std::string>* base, const std::vector<std::string>& ours,
    const std::vector<std::string>& theirs)
{
    std::vector<std::string> words;

    for (const std::string& word: ours)
        if (listed(theirs, word) || base == nullptr || !listed(*base, word)) words.push_back(word);
    for (const std::string& word: theirs)
        if (!listed(words, word) && (base == nullptr || !listed(*base, word))) words.push_back(word);
    return words;
}

static void merge_title(xsynapse::sync::Merged& merged, const xsynapse::note::Note* base, const xsynapse::note::Note& ours,
    const xsynapse::note::Note& theirs, const bool theirsFirst)
{
    merged.note.title = ours.title;
    if (ours.title == theirs.title || (base != nullptr && theirs.title == base->title)) return;
    if (base != nullptr && ours.title == base->title) {
        merged.note.title = theirs.title;
        return;
    }
    // Changed on both sides: the other one still finds the note
    if (theirsFirst) merged.note.title = theirs.title;
    const std::string& other = theirsFirst ? ours.title : theirs.title;
    if (!listed(merged.note.aliases, other)) merged.note.aliases.push_back(other);
    merged.kept.push_back(merged.note.id + " \"" + other + "\" kept as an alias");
}

static void keep_copy(xsynapse::sync::Merged& merged, const xsynapse::note::Section& section, std::string_view mark)
{
    xsynapse::note::Section copy = section;

    copy.number = merged.note.next++;
    copy.name += mark;
    merged.kept.push_back(merged.note.id + "." + std::to_string(copy.number) + " " + copy.name);
    merged.note.sections.push_back(std::move(copy));
}

xsynapse::sync::Merged xsynapse::sync::merge_notes(const xsynapse::note::Note* base, const xsynapse::note::Note& ours,
    const xsynapse::note::Note& theirs, const bool newest)
{
    static const std::vector<xsynapse::note::Section> NONE;
    const std::vector<xsynapse::note::Section>& before = base == nullptr ? NONE : base->sections;
    const bool theirsNewer = theirs.edited > ours.edited;
    std::vector<const xsynapse::note::Section*> replaced; // newest wins: left out on purpose
    xsynapse::sync::Merged merged;

    merged.note = ours;
    merged.note.sections.clear();
    merged.note.tags = merged_words(base == nullptr ? nullptr : &base->tags, ours.tags, theirs.tags);
    merged.note.aliases = merged_words(base == nullptr ? nullptr : &base->aliases, ours.aliases, theirs.aliases);
    merge_title(merged, base, ours, theirs, newest && theirsNewer);
    merged.note.next = std::max(ours.next, theirs.next);
    if (theirsNewer) {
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
        } else if (newest && old != nullptr) {
            // Two sections added under one number are no version of one another: both stay
            merged.note.sections.push_back(theirsNewer ? *other : mine);
            replaced.push_back(theirsNewer ? &mine : other);
            merged.older.push_back(merged.note.id + "." + std::to_string(mine.number) + " " + mine.name);
        } else {
            merged.note.sections.push_back(mine);
            keep_copy(merged, *other, " (theirs)");
        }
    }
    for (const xsynapse::note::Section& other: theirs.sections) {
        if (numbered(ours.sections, other.number) != nullptr) continue;
        const xsynapse::note::Section* old = numbered(before, other.number);
        // Added there, or deleted here and changed there
        if (old == nullptr || !same(other, *old)) merged.note.sections.push_back(other);
    }
    // Whatever the numbers were (two sections under one): no text written by a side is missing
    for (const xsynapse::note::Note* side: {&ours, &theirs}) {
        for (const xsynapse::note::Section& section: side->sections) {
            if (std::ranges::find(replaced, &section) != replaced.end()) continue;
            if (holds(before, section) || holds(merged.note.sections, section)) continue;
            keep_copy(merged, section, side == &theirs ? " (theirs)" : " (ours)");
        }
    }
    return merged;
}
