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
    #include "../../core/agent/Service.hpp" // xsynapse::agent::Service
    #include "../../core/vault/places.hpp"  // xsynapse::vault::Places
    #include <x/app/environment.hpp>        // x::app::Environment
    #include <string>                       // std::string
    #include <vector>                       // std::vector

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xsynapse::tty { // namespace start

// Until quit. `note`: opened at the start, "" for none. Throws CliTTY without a terminal
int run(const xsynapse::vault::Places& places, const std::string& note, std::ostream& warnings);
// The editor of the person with its arguments: VISUAL, then EDITOR, then the one of the system
_nodiscard std::vector<std::string> editor_command(const x::app::Environment& environment, const bool windows);

} // namespace end

#endif /* TTY_RUN_H */
