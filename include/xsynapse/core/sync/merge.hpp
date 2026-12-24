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
##  @file merge.hpp

File Description:
##  Two versions of a note merged section by section
\**************************************************************/

#ifndef MERGE_H
    #define MERGE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "../note/Note.hpp" // xsynapse::note::Note
    #include <string>           // std::string
    #include <vector>           // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::sync { // namespace start

struct Merged {
    xsynapse::note::Note note;
    std::vector<std::string> kept; // sections and titles kept twice, to be settled by someone
    std::vector<std::string> older; // newest wins: what stays in the history only
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

/*
 * `base`: the version both come from, nullptr when there is none.
 * A section changed on both sides stays twice, the other title becomes an alias: nothing written
 * is lost. `newest`: a section changed on both sides keeps the text of the last edit only
*/
_nodiscard xsynapse::sync::Merged merge_notes(const xsynapse::note::Note* base, const xsynapse::note::Note& ours, const xsynapse::note::Note& theirs,
    const bool newest = false);

} // namespace end

#endif /* MERGE_H */
