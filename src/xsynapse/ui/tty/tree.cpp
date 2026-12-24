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
##  @file tree.cpp

File Description:
##  The rows of the tree: a folder, what is below it when open, then its notes
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/graph/graph.hpp"
#include "xsynapse/ui/tty/tree.hpp"

static void add_folder(const xsynapse::browse::Folder& folder, const std::set<std::string>& closed,
    const unsigned depth, std::vector<xsynapse::tty::TreeRow>& rows)
{
    const bool open = !closed.contains(xsynapse::graph::key_of(folder.vault, folder.path));

    rows.push_back({.vault = folder.vault, .path = folder.path, .label = folder.name, .depth = depth,
        .folder = true, .open = open});
    if (!open) return;
    for (const xsynapse::browse::Folder& below: folder.folders)
        add_folder(below, closed, depth + 1, rows);
    for (const xsynapse::index::NoteInfo& note: folder.notes)
        rows.push_back({.vault = folder.vault, .path = note.path, .label = note.title, .depth = depth + 1});
}

std::vector<xsynapse::tty::TreeRow> xsynapse::tty::tree_rows(const std::vector<xsynapse::browse::Folder>& vaults,
    const std::set<std::string>& closed)
{
    std::vector<xsynapse::tty::TreeRow> rows;

    for (const xsynapse::browse::Folder& vault: vaults)
        add_folder(vault, closed, 0, rows);
    return rows;
}

std::string xsynapse::tty::row_text(const xsynapse::tty::TreeRow& row, const bool unicode)
{
    const std::string indent(2 * static_cast<std::size_t>(row.depth), ' ');

    if (!row.folder) return indent + "  " + row.label;
    if (unicode) return indent + (row.open ? "▾ " : "▸ ") + row.label;
    return indent + (row.open ? "- " : "+ ") + row.label;
}
