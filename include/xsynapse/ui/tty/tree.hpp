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
##  @file tree.hpp

File Description:
##  The vaults, folders and notes as the rows of a list, folders opened and closed
\**************************************************************/

#ifndef TREE_H
    #define TREE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../../core/browse/browse.hpp" // xsynapse::browse::Folder
    #include <string>                       // std::string
    #include <vector>                       // std::vector
    #include <set>                          // std::set

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::tty { // namespace start

struct TreeRow {
    std::string vault;
    std::string path; // of the note, or of the folder in its vault
    std::string label;
    unsigned depth = 0;
    bool folder = false;
    bool open = false;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// `closed`: graph::key_of(vault, folder) of the folders shut
_nodiscard std::vector<xsynapse::tty::TreeRow> tree_rows(const std::vector<xsynapse::browse::Folder>& vaults,
    const std::set<std::string>& closed);
// Indented, a folder marked open or closed
_nodiscard std::string row_text(const xsynapse::tty::TreeRow& row, const bool unicode);

} // namespace end

#endif /* TREE_H */
