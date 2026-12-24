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
##  @file folders.hpp

File Description:
##  Where programs keep their settings, which differs between systems
\**************************************************************/

#ifndef FOLDERS_H
    #define FOLDERS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>       // _nodiscard
    #include <x/app/environment.hpp> // x::app::Environment
    #include <filesystem>            // std::filesystem::path

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xsynapse::platform { // namespace start

// %APPDATA% on Windows, $XDG_CONFIG_HOME or ~/.config elsewhere
_nodiscard std::filesystem::path config_folder(const std::filesystem::path& home, const x::app::Environment& environment);
// opencode reads ~/.config on every system
_nodiscard std::filesystem::path opencode_folder(const std::filesystem::path& home, const std::filesystem::path& config);
// Of Goose: its folder in the one of the settings, then its file in it
_nodiscard std::filesystem::path goose_folder(const std::filesystem::path& config);
_nodiscard std::filesystem::path goose_file(const std::filesystem::path& folder);

} // namespace end

#endif /* FOLDERS_H */
