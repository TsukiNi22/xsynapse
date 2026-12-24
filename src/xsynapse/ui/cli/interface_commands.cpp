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
##  @file interface_commands.cpp

File Description:
##  The other interfaces, opened from the command line
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/platform/terminal.hpp"
#include "xsynapse/ui/cli/commands.hpp"
#include "xsynapse/ui/tty/run.hpp"
#include <iostream>
#ifdef XSYNAPSE_GUI
    #include "xsynapse/ui/gui/gui.hpp"
#endif

int xsynapse::cli::gui_command(xsynapse::cli::Context& context)
{
    #ifdef XSYNAPSE_GUI
        // "xsynapse gui k3f9" and "xsynapse k3f9 --gui" open the same note
        const std::vector<std::string>& targets = context.arguments.targets;
        const std::string& command = context.arguments.command;
        const std::string note = command == "gui" || command.empty() ? xsynapse::cli::joined(targets, 0, ' ') : command;

        xsynapse::platform::release_own_console();
        return xsynapse::gui::run(context.program, context.places, note);
    #else
        (void)context;
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "built without the window (cmake -DXSYNAPSE_GUI=ON)");
    #endif
}

int xsynapse::cli::tty_command(xsynapse::cli::Context& context)
{
    // It has every right: an agent goes through the commands, which check its own
    if (!context.arguments.actor.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "the terminal interface is for people: no --as");
    const std::vector<std::string>& targets = context.arguments.targets;
    const std::string& command = context.arguments.command;
    const std::string note = command == "tty" || command.empty() ? xsynapse::cli::joined(targets, 0, ' ') : command;

    return xsynapse::tty::run(context.places, note, std::cerr);
}
