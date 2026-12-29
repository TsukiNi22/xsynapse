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
##  @file format.hpp

File Description:
##  The .syn text of a note (docs/dev/FORMAT.md)
\**************************************************************/

#ifndef FORMAT_H
    #define FORMAT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "Note.hpp"         // xsynapse::note::Note
    #include <string_view>      // std::string_view
    #include <string>           // std::string

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xsynapse::note { // namespace start

/*
 * A detail kept outside the file comes back empty with its Place: the vault reads it.
 * Unknown header keys are ignored. Throws Parser with the line number
*/
_nodiscard xsynapse::note::Note parse(std::string_view text);
// A detail whose Place is not Inline is not written, only its marker
_nodiscard std::string serialize(const xsynapse::note::Note& note);
// A body line that would read as a marker gets a leading '\'
_nodiscard std::string escape_body(std::string_view body);
_nodiscard std::string unescape_line(std::string_view line);
// Trailing empty lines and '\r' removed
_nodiscard std::string trim_body(std::string_view body);
// The first `most` bytes of an UTF-8 text at most, never half a character
_nodiscard std::string_view cut_text(std::string_view text, const std::size_t most);

} // namespace end

#endif /* FORMAT_H */
