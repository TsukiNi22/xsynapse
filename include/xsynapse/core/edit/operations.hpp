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
##  @file operations.hpp

File Description:
##  The changes people make to notes, the same for every interface
\**************************************************************/

#ifndef OPERATIONS_H
    #define OPERATIONS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>     // _nodiscard
    #include "../index/Index.hpp"  // xsynapse::index::Index, Indexes
    #include <string_view>         // std::string_view
    #include <string>              // std::string

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::edit { // namespace start

// A note that was found
struct Found {
    xsynapse::index::Index* index = nullptr;
    std::string path; // in the vault
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// By id, title or alias, in `vault` or in the first one that has it. Throws UnknownId
_nodiscard xsynapse::edit::Found locate(const xsynapse::index::Indexes& indexes, std::string_view note, std::string_view vault = "");
// Unique across the vaults: a ref never needs the name of one
_nodiscard std::string free_id(const xsynapse::index::Indexes& indexes);

// An empty note, its path given back. Throws InvalidArgument: no title
std::string create_note(const xsynapse::index::Indexes& indexes, xsynapse::index::Index& index,
    std::string_view title, std::string_view folder, std::string_view author);

// The text of a note as edited by people: every detail inside
_nodiscard std::string note_source(const xsynapse::index::Index& index, std::string_view path);
/*
 * `loaded`: what note_source() gave to the editor.
 * Sent again after it was done, it succeeds.
 * Throws Override: changed on disk since, Parser (also: a line that would be lost),
 * InvalidArgument: the id changed
*/
void save_source(xsynapse::index::Index& index, std::string_view path, std::string_view text,
    std::string_view loaded, std::string_view author);

// The new path. The old title stays an alias: links still reach the note
std::string rename_note(xsynapse::index::Index& index, std::string_view path, std::string_view title, std::string_view author);
std::string move_note(xsynapse::index::Index& index, std::string_view path, std::string_view folder); // the new path
void delete_note(xsynapse::index::Index& index, std::string_view path); // to the trash
std::string restore_trashed(xsynapse::index::Index& index, std::string_view entry); // the path
// A version of the history made current, the one replaced kept. Throws UnknownId
void restore_version(xsynapse::index::Index& index, std::string_view path, std::string_view stamp, std::string_view author);

} // namespace end

#endif /* OPERATIONS_H */
