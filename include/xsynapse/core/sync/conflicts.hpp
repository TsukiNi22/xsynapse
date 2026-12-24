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
##  @file conflicts.hpp

File Description:
##  A merge left open: the sides of a file, what is staged, the versions of a note
\**************************************************************/
#ifndef CONFLICTS_H
    #define CONFLICTS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>    // _nodiscard
    #include "../vault/Vault.hpp" // xsynapse::vault::Vault
    #include "../note/Note.hpp"   // xsynapse::note::Note
    #include "Repo.hpp"           // xsynapse::sync::Repo
    #include <string_view>        // std::string_view
    #include <optional>           // std::optional
    #include <string>             // std::string
    #include <vector>             // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::sync { // namespace start

// One vault of one repository while a merge is open
struct Merging {
    const xsynapse::vault::Vault& vault;
    xsynapse::sync::Repo repo;
    std::string prefix; // of the vault in the repository, "" or "a/b/"
};

// A note as each side has it: found by its id when a side renamed it
struct Versions {
    std::optional<xsynapse::note::Note> ours;
    std::optional<xsynapse::note::Note> theirs;
    std::optional<xsynapse::note::Note> base;
    std::string ourPath;   // where each side has it, in the repository
    std::string theirPath;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

/* files */
_nodiscard std::vector<std::string> unmerged_of(const xsynapse::sync::Repo& repo);
_nodiscard bool has_side(const xsynapse::sync::Repo& repo, const std::string& file, const bool ours);
// The version of that side on disk and staged, removed when that side deleted it. Settled already: nothing
void take(const xsynapse::sync::Repo& repo, const std::string& file, const bool ours);
// What is on disk goes to the merge, a path that is nowhere is left
void stage(const xsynapse::sync::Repo& repo, const std::string& path);
// The vault a file is in, as a prefix. nullopt: in none
_nodiscard std::optional<std::string> vault_of(const xsynapse::sync::Repo& repo, const std::string& file);
/* notes */
_nodiscard std::optional<std::string> path_of(const xsynapse::sync::Merging& merging, std::string_view revision, const std::string& id);
// Throws Read: a detail is missing, Parser: a version is not a note
_nodiscard xsynapse::sync::Versions versions_of(const xsynapse::sync::Merging& merging, const std::string& file);
// The note file and the details of the note, as they are on disk
void stage_note(const xsynapse::sync::Merging& merging, const std::string& file, const std::string& id);
// Written over `file` with its details, then staged
void write_note(const xsynapse::sync::Merging& merging, xsynapse::note::Note note, const std::string& file);
// Into the local history of the vault, its details inside
void keep_version(const xsynapse::sync::Merging& merging, xsynapse::note::Note note);

} // namespace end

#endif /* CONFLICTS_H */
