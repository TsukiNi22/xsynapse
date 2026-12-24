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
##  @file references.hpp

File Description:
##  References to notes and sections, links and tags written in the bodies
\**************************************************************/

#ifndef REFERENCES_H
    #define REFERENCES_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <string>           // std::string
    #include <vector>           // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::note { // namespace start

struct Ref {
    std::string note; // id
    std::vector<std::string> sections; // numbers or names, empty: the whole note
    bool append = false; // "k3f9.1+": add to the section instead of replacing it
};

struct Link {
    std::string target; // title, alias or id
    std::string section; // after '#' or '.', empty: the note
    std::string text; // shown instead of the target
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

/*
 * "k3f9", "k3f9.2", "k3f9.check", "k3f9.1-3", "k3f9.1,k3f9.4,a8c2": one entry by note, in order.
 * Throws InvalidArgument
*/
_nodiscard std::vector<xsynapse::note::Ref> parse_refs(std::string_view text);
_nodiscard std::vector<xsynapse::note::Link> links_of(std::string_view body); // [[...]], code blocks skipped
_nodiscard std::vector<std::string> tags_of(std::string_view body); // #tag, code and headings skipped

} // namespace end

#endif /* REFERENCES_H */
