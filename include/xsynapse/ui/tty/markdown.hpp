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
##  The preview of a note as lines of a terminal
\**************************************************************/

#ifndef MARKDOWN_H
    #define MARKDOWN_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>   // _nodiscard
    #include <x/design/tone.hpp> // x::design::Tone
    #include <string_view>       // std::string_view
    #include <string>            // std::string
    #include <vector>            // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::tty { // namespace start

struct Line {
    std::string text;
    x::design::Tone tone = x::design::Tone::Normal;
    bool bold = false;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// Wrapped at `width` cells. Headings stand out, code is kept as written, a link shows its text
_nodiscard std::vector<xsynapse::tty::Line> render_markdown(std::string_view markdown, const int width, const bool unicode);
// The marks of bold, code and links taken off
_nodiscard std::string plain_inline(std::string_view text);

} // namespace end

#endif /* MARKDOWN_H */
