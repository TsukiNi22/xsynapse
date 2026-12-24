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
#include "xsynapse/ui/cli/commands.hpp"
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

        return xsynapse::gui::run(context.program, context.places, note);
    #else
        (void)context;
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "built without the window (cmake -DXSYNAPSE_GUI=ON)");
    #endif
}
