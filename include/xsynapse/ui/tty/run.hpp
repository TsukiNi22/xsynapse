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
##  @file run.hpp

File Description:
##  The terminal interface from start to quit
\**************************************************************/

#ifndef TTY_RUN_H
    #define TTY_RUN_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../../core/vault/places.hpp"  // xsynapse::vault::Places
    #include <x/app/environment.hpp>        // x::app::Environment
    #include <string_view>                  // std::string_view
    #include <functional>                   // std::function
    #include <string>                       // std::string
    #include <vector>                       // std::vector

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xsynapse::tty { // namespace start

// Until quit. `note`: opened at the start, "" for none. Throws CliTTY without a terminal
int run(const xsynapse::vault::Places& places, const std::string& note, std::ostream& warnings);
// The editor of the person with its arguments: VISUAL, then EDITOR, then nano when `installed`, vi last.
// Quotes keep blanks in an argument, nothing else is read as a shell would
_nodiscard std::vector<std::string> editor_command(const x::app::Environment& environment,
    const std::function<bool(std::string_view)>& installed, const bool windows);

} // namespace end

#endif /* TTY_RUN_H */
