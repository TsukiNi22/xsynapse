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
##  @file preview.hpp

File Description:
##  The two layers of a note as Markdown, shown while it is written
\**************************************************************/

#ifndef PREVIEW_H
    #define PREVIEW_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "../note/Note.hpp" // xsynapse::note::Note
    #include <string_view>      // std::string_view
    #include <string>           // std::string

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xsynapse::browse { // namespace start

inline constexpr std::string_view LINK_SCHEME = "xsynapse:"; // of the [[links]] in a preview

// "[[target.section|text]]" as a Markdown link, code blocks left as they are
_nodiscard std::string markdown_links(std::string_view body);
// `brief_only`: what an agent gets first, without the details
_nodiscard std::string preview_markdown(const xsynapse::note::Note& note, const bool brief_only = false);

} // namespace end

#endif /* PREVIEW_H */
