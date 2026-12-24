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
##  @file markdown.hpp

File Description:
##  One Markdown note read as sections, and written back
\**************************************************************/

#ifndef MARKDOWN_H
    #define MARKDOWN_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "../note/Note.hpp" // xsynapse::note::Note, Section
    #include <string_view>      // std::string_view
    #include <string>           // std::string
    #include <vector>           // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::obsidian { // namespace start

struct Page {
    std::vector<std::string> tags;
    std::vector<std::string> aliases;
    std::vector<xsynapse::note::Section> sections; // not numbered
};

// What an agent reads first and the rest
struct Parts {
    std::string brief;
    std::string detail;
    bool cut = false; // decided here, to be rewritten by someone
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// The first "key: value" lines or the first sentence
_nodiscard xsynapse::obsidian::Parts split_brief(std::string_view body);
/*
 * Front matter: tags and aliases, its other lines in a section "properties".
 * Sections start at "#" and "##", "<!-- detail -->" splits one
*/
_nodiscard xsynapse::obsidian::Page read_markdown(std::string_view text);
_nodiscard std::string write_markdown(const xsynapse::note::Note& note);

} // namespace end

#endif /* MARKDOWN_H */
