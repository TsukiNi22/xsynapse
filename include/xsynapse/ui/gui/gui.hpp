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
##  @file gui.hpp

File Description:
##  The window of xsynapse
\**************************************************************/

#ifndef GUI_H
    #define GUI_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../../core/vault/places.hpp" // xsynapse::vault::Places
    #include <string>                      // std::string

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xsynapse::gui { // namespace start

// Until the window is closed, the exit code. `note`: opened at start, by id or title
int run(const std::string& program, const xsynapse::vault::Places& places, const std::string& note = "");

} // namespace end

#endif /* GUI_H */
