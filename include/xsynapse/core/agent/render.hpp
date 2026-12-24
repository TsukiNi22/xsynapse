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
##  @file render.hpp

File Description:
##  Compact answers: every line costs the reader
\**************************************************************/

#ifndef RENDER_H
    #define RENDER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../search/search.hpp"         // xsynapse::search::Results
    #include "../note/Note.hpp"             // xsynapse::note::Note, Section
    #include "Session.hpp"                  // xsynapse::agent::Session
    #include <string_view>                  // std::string_view
    #include <string>                       // std::string
    #include <vector>                       // std::vector

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xsynapse::agent { // namespace start

// "ref title > section | summary", one line by hit
_nodiscard std::string render_hits(const xsynapse::search::Results& results);

// "# title  id #tags"
_nodiscard std::string render_header(const xsynapse::note::Note& note);

// What of the section the session does not have yet, everything when `again`
_nodiscard std::string render_section(const xsynapse::note::Note& note, const xsynapse::note::Section& section,
    xsynapse::agent::Session& session, const bool again);

// Refs and first line of each section, for a note too long to be given at once
_nodiscard std::string render_outline(const xsynapse::note::Note& note);

// First line of a text, cut at `length` bytes on a character
_nodiscard std::string first_line(std::string_view text, const std::size_t length = 90);

} // namespace end

#endif /* RENDER_H */
