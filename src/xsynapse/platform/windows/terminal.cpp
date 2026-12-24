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
#include <windows.h>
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

// xstyle: ignore-next CPP-SINGLE-STATEMENT (one implementation by platform)
void xsynapse::platform::utf8_console(void)
{
    (void)::SetConsoleOutputCP(CP_UTF8);
}

void xsynapse::platform::release_own_console(void)
{
    DWORD process = 0;

    if (::GetConsoleProcessList(&process, 1) == 1) (void)::FreeConsole();
}
