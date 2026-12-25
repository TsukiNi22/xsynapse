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
##  @file main.cpp

File Description:
##  Entry point of xsynapse
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/platform/terminal.hpp"
#include "xsynapse/ui/cli/commands.hpp"
#include <x/app/paths/Paths.hpp>
#include <x/app/system.hpp>
#include <exception>
#include <iostream>

_cold int main(int argc, char* argv[])
{
    const std::vector<std::string> arguments(argv, argv + argc);
    const bool terminal = xsynapse::platform::output_is_terminal();

    x::app::utf8_console();
    try {
        xsynapse::cli::Context context{
            .arguments = xsynapse::cli::parse_arguments(arguments),
            .places = xsynapse::vault::default_places(),
            .home = xsynapse::setup::user_home(x::app::process_environment()),
            .program = xsynapse::vault::utf8(x::app::executable_path()),
            .input = std::cin,
            .output = std::cout,
            .terminal = terminal,
            .interactive = terminal && xsynapse::platform::input_is_terminal(),
        };
        return xsynapse::cli::run(context);
    } catch (const utils::exception::IException& e) {
        if (e.isNone() && e.getCode() == utils::exception::InternalCode::Exit) return OK;
        // An agent gets one short line, a person the whole report
        if (terminal) std::cerr << e.formated() << std::endl;
        else std::cerr << "error: " << e.what() << ": " << e.info() << std::endl;
        return KO;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << std::endl;
        return KO;
    }
}
