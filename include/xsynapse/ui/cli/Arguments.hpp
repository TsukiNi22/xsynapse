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
##  @file Arguments.hpp

File Description:
##  The command line: the command, its words and its flags
\**************************************************************/

#ifndef ARGUMENTS_H
    #define ARGUMENTS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include <x/app/cli/common.hpp> // x::app::Common
    #include <string_view>          // std::string_view
    #include <cstddef>              // std::size_t
    #include <cstdint>              // std::uint16_t
    #include <string>               // std::string
    #include <vector>               // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::cli { // namespace start

struct Arguments {
    std::string command;              // empty: the interface
    std::vector<std::string> targets; // the words after the command
    std::string mode;                 // of a search
    std::string in;                   // vault or folder
    std::string ref;                  // of a write
    std::string text;                 // of a write
    std::string vault;
    std::string actor;                // of an agent: its name, and its rights
    std::string storage;              // of a new vault
    std::size_t most = 0;             // hits, 0: the setting
    unsigned depth = 1;               // of links
    std::uint16_t port = 0;           // 0: the setting
    bool yes = false;
    bool again = false;               // read what was already given
    bool human = false;
    x::app::Common common;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// `argv`: the program first. Throws the errors of the parser, NoneException (Exit) after the help
_nodiscard xsynapse::cli::Arguments parse_arguments(const std::vector<std::string>& argv);
// The script of a shell. Throws InvalidArgument: unknown shell
_nodiscard std::string completion_text(std::string_view shell);

} // namespace end

#endif /* ARGUMENTS_H */
