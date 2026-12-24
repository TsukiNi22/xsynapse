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
##  @file places.hpp

File Description:
##  Folders of the application and paths that must stay inside a vault
\**************************************************************/

#ifndef PLACES_H
    #define PLACES_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <string>           // std::string

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::vault { // namespace start

struct Places {
    std::filesystem::path config; // vault list, rights, devices, model server
    std::filesystem::path data; // history and trash
    std::filesystem::path cache; // indexes, rebuildable
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

_nodiscard xsynapse::vault::Places default_places(void);
/*
 * Folder of a note given by a user or an agent: "a/b", "" for the root.
 * Throws InvalidArgument: absolute, "..", hidden or reserved part
*/
_nodiscard std::string safe_folder(std::string_view folder);
/*
 * `root / relative`, links followed. Throws UnauthorizedCall when it leaves the root:
 * a cloned repository may hold links to anything
*/
_nodiscard std::filesystem::path inside(const std::filesystem::path& root, const std::filesystem::path& relative);
_nodiscard std::string utf8(const std::filesystem::path& path); // '/' on every system
_nodiscard inline std::filesystem::path from_utf8(std::string_view text) {return std::filesystem::path(std::u8string(text.begin(), text.end()));};

} // namespace end

#endif /* PLACES_H */
