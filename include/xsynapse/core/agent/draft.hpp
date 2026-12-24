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
##  @file draft.hpp

File Description:
##  The short text an agent or a person writes, turned into sections
\**************************************************************/

#ifndef DRAFT_H
    #define DRAFT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <string>           // std::string
    #include <vector>           // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::agent { // namespace start

struct Part {
    std::string name; // "": not named
    std::string brief;
    std::string detail;
};

struct Draft {
    std::string title; // "": none given
    std::vector<std::string> tags;
    std::vector<xsynapse::agent::Part> parts;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

/*
 * "# Title #tag", then sections "== name": brief lines, "++", detail lines.
 * Markers inside fenced code are text. Throws InvalidArgument: nothing written
*/
_nodiscard xsynapse::agent::Draft parse_draft(std::string_view text);

} // namespace end

#endif /* DRAFT_H */
