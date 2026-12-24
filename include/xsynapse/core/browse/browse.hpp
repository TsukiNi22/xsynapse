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
##  @file browse.hpp

File Description:
##  What people walk through: folders, tags and the notes around one
\**************************************************************/

#ifndef BROWSE_H
    #define BROWSE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>    // _nodiscard
    #include "../index/Index.hpp" // xsynapse::index::Indexes, NoteInfo
    #include <string_view>        // std::string_view
    #include <cstddef>            // std::size_t
    #include <utility>            // std::pair
    #include <string>             // std::string
    #include <vector>             // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::browse { // namespace start

struct Folder {
    std::string name; // the last part, the name of the vault at the top
    std::string vault;
    std::string path; // in the vault, "" at the top
    std::vector<xsynapse::browse::Folder> folders; // by name
    std::vector<xsynapse::index::NoteInfo> notes;  // by title
};

// A note linked to the one shown, or a link that reaches nothing
struct Neighbour {
    std::string path;  // "": no note of this name
    std::string title; // as written when there is none
    std::string anchor;
    unsigned section = 0; // where the link is written
};

struct Around {
    std::vector<xsynapse::browse::Neighbour> links;
    std::vector<xsynapse::browse::Neighbour> backlinks;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// One folder by vault, empty folders included
_nodiscard std::vector<xsynapse::browse::Folder> tree_of(const xsynapse::index::Indexes& indexes);
// Every tag with its number of notes, the most used first
_nodiscard std::vector<std::pair<std::string, std::size_t>> tags_of(const xsynapse::index::Indexes& indexes);
_nodiscard xsynapse::browse::Around around(const xsynapse::index::Index& index, std::string_view path);

} // namespace end

#endif /* BROWSE_H */
