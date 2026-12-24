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
##  @file browse.cpp

File Description:
##  What people walk through: folders, tags and the notes around one
\**************************************************************/

#include "xsynapse/core/browse/browse.hpp"
#include <functional>
#include <algorithm>
#include <optional>
#include <memory>
#include <map>
#include <set>

// The folder of this path under `top`, made with its parents when missing
static xsynapse::browse::Folder& folder_at(xsynapse::browse::Folder& top, std::string_view path)
{
    xsynapse::browse::Folder* current = &top;
    std::size_t start = 0;

    while (start < path.size()) {
        const std::size_t end = std::min(path.find('/', start), path.size());
        const std::string_view name = path.substr(start, end - start);
        auto it = std::ranges::find(current->folders, name, &xsynapse::browse::Folder::name);
        if (it == current->folders.end())
            it = current->folders.insert(current->folders.end(), {std::string(name), top.vault, std::string(path.substr(0, end)), {}, {}});
        current = &*it;
        start = end + 1;
    }
    return *current;
}

static void order(xsynapse::browse::Folder& folder)
{
    std::ranges::sort(folder.folders, {}, &xsynapse::browse::Folder::name);
    std::ranges::sort(folder.notes, {}, &xsynapse::index::NoteInfo::title);
    for (xsynapse::browse::Folder& child: folder.folders)
        order(child);
}

std::vector<xsynapse::browse::Folder> xsynapse::browse::tree_of(const xsynapse::index::Indexes& indexes)
{
    std::vector<xsynapse::browse::Folder> tree;

    for (const std::unique_ptr<xsynapse::index::Index>& index: indexes) {
        const std::string& name = index->vault().name();
        xsynapse::browse::Folder top{name, name, "", {}, {}};
        for (const std::string& folder: index->vault().folders())
            (void)folder_at(top, folder);
        for (xsynapse::index::NoteInfo& note: index->notes())
            folder_at(top, note.folder).notes.push_back(std::move(note));
        order(top);
        tree.push_back(std::move(top));
    }
    return tree;
}

std::vector<std::pair<std::string, std::size_t>> xsynapse::browse::tags_of(const xsynapse::index::Indexes& indexes)
{
    std::map<std::string, std::size_t> counts;

    for (const std::unique_ptr<xsynapse::index::Index>& index: indexes)
        for (const xsynapse::index::NoteInfo& note: index->notes())
            for (const std::string& tag: note.tags)
                ++counts[tag];
    std::vector<std::pair<std::string, std::size_t>> tags(counts.begin(), counts.end());
    // Same number: by name, the order of the map is kept
    std::ranges::stable_sort(tags, std::greater<>{}, &std::pair<std::string, std::size_t>::second);
    return tags;
}

xsynapse::browse::Around xsynapse::browse::around(const xsynapse::index::Index& index, std::string_view path)
{
    xsynapse::browse::Around result;
    std::set<std::pair<std::string, std::string>> seen; // <path or target, anchor>

    for (const xsynapse::index::Link& link: index.links(path)) {
        if (!seen.emplace(link.path.empty() ? link.target : link.path, link.anchor).second) continue;
        const std::optional<xsynapse::index::NoteInfo> note = link.path.empty() ? std::nullopt : index.note(link.path);
        result.links.push_back({note ? link.path : "", note ? note->title : link.target, link.anchor, link.section});
    }
    seen.clear();
    for (const xsynapse::index::Link& link: index.backlinks(path)) {
        if (!seen.emplace(link.source, "").second) continue;
        const std::optional<xsynapse::index::NoteInfo> note = index.note(link.source);
        if (note) result.backlinks.push_back({link.source, note->title, link.anchor, link.section});
    }
    return result;
}
