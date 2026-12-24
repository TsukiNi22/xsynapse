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
##  @file terminal.cpp

File Description:
##  Terminal detection on Linux
\**************************************************************/

#include "xsynapse/platform/terminal.hpp"
#include <unistd.h>

// xstyle: ignore-next CPP-SINGLE-STATEMENT (one implementation by platform)
bool xsynapse::platform::input_is_terminal(void)
{
    return ::isatty(STDIN_FILENO) == 1;
}

// xstyle: ignore-next CPP-SINGLE-STATEMENT (one implementation by platform)
bool xsynapse::platform::output_is_terminal(void)
{
    return ::isatty(STDOUT_FILENO) == 1;
}

void xsynapse::platform::utf8_console(void)
{ /* Nothing */ }

void xsynapse::platform::release_own_console(void)
{ /* Nothing */ }
