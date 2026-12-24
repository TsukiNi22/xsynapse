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
##  @file terminal.hpp

File Description:
##  Whether a person is at the other end of the standard streams
\**************************************************************/

#ifndef TERMINAL_H
    #define TERMINAL_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xsynapse::platform { // namespace start

_nodiscard bool input_is_terminal(void);
_nodiscard bool output_is_terminal(void);

// Windows only, nothing elsewhere
void utf8_console(void); // what the program prints is UTF-8: the console reads it as such
void release_own_console(void); // a window started from a shortcut: the console opened for it alone is closed

} // namespace end

#endif /* TERMINAL_H */
