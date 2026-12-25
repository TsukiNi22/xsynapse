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
##  Terminal detection on Windows
\**************************************************************/

#include "xsynapse/platform/terminal.hpp"
#include <cstdio>
#include <io.h>

// xstyle: ignore-next CPP-SINGLE-STATEMENT (one implementation by platform)
bool xsynapse::platform::input_is_terminal(void)
{
    return ::_isatty(::_fileno(stdin)) != 0;
}

// xstyle: ignore-next CPP-SINGLE-STATEMENT (one implementation by platform)
bool xsynapse::platform::output_is_terminal(void)
{
    return ::_isatty(::_fileno(stdout)) != 0;
}
