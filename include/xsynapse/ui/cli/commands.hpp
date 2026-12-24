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
##  @file commands.hpp

File Description:
##  The commands of the command line
\**************************************************************/

#ifndef COMMANDS_H
    #define COMMANDS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "../../core/settings/Settings.hpp" // xsynapse::settings::Settings
    #include "../../core/agent/Service.hpp"     // xsynapse::agent::Service, Actor
    #include "../../core/setup/agents.hpp"      // xsynapse::setup::Home
    #include "../../core/vault/places.hpp"      // xsynapse::vault::Places
    #include "Arguments.hpp"                    // xsynapse::cli::Arguments
    #include <string_view>                      // std::string_view
    #include <istream>                          // std::istream
    #include <ostream>                          // std::ostream
    #include <utility>                          // std::pair
    #include <string>                           // std::string
    #include <vector>                           // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::cli { // namespace start

// What a command works with: the real places and streams, or the ones of a test
struct Context {
    xsynapse::cli::Arguments arguments;
    xsynapse::vault::Places places;
    xsynapse::setup::Home home;
    std::string program;      // path of xsynapse, written in the settings of the agents
    std::istream& input;
    std::ostream& output;
    bool terminal = false;    // the output is read by a person
    bool interactive = false; // a question may be asked
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// The exit code. Errors are thrown
int run(xsynapse::cli::Context& context);

/* shared */
// Without --as the user of this computer, with every right; else an agent and its rights
_nodiscard xsynapse::agent::Actor actor_of(const xsynapse::cli::Context& context);
// Throws UnauthorizedCall
void require(const xsynapse::agent::Actor& actor, const xsynapse::access::Level needed,
    std::string_view vault = "", std::string_view folder = "");
_nodiscard bool confirm(xsynapse::cli::Context& context, std::string_view question); // --yes, or "y" typed
// The word `index` after the command. Throws InvalidArgument: missing, `what` names it
_nodiscard const std::string& target(const xsynapse::cli::Context& context, const std::size_t index, std::string_view what);
_nodiscard std::string joined(const std::vector<std::string>& words, const std::size_t from, const char between);
// Throws InvalidArgument: no level of this name
_nodiscard xsynapse::access::Level level_named(const std::string& name);
// "vault" or "vault/folder", the folder "" when there is none
_nodiscard std::pair<std::string, std::string> vault_folder(std::string_view in);

// The model server of the settings given to the service, why not told in the output
void use_vectors(xsynapse::cli::Context& context, xsynapse::agent::Service& service, std::ostream& warnings);

/* notes */
int find_command(xsynapse::cli::Context& context);
int read_command(xsynapse::cli::Context& context);
int write_command(xsynapse::cli::Context& context);
int links_command(xsynapse::cli::Context& context);
int list_command(xsynapse::cli::Context& context);

/* vaults */
int vault_command(xsynapse::cli::Context& context);
int history_command(xsynapse::cli::Context& context);
int trash_command(xsynapse::cli::Context& context);
int delete_command(xsynapse::cli::Context& context);
int rename_command(xsynapse::cli::Context& context);
int move_command(xsynapse::cli::Context& context);
int index_command(xsynapse::cli::Context& context);
/* carried in and out */
int import_command(xsynapse::cli::Context& context);
int export_command(xsynapse::cli::Context& context);
int sync_command(xsynapse::cli::Context& context);
// "vault clone <url> <folder>": the vaults found registered under a name asked
void clone_vaults(xsynapse::cli::Context& context, const xsynapse::vault::Library& library);

/* system */
int settings_command(xsynapse::cli::Context& context);
int setup_command(xsynapse::cli::Context& context);
int doctor_command(xsynapse::cli::Context& context);
int mcp_command(xsynapse::cli::Context& context);

/* web */
int serve_command(xsynapse::cli::Context& context);  // this computer only
int share_command(xsynapse::cli::Context& context);  // opened to paired devices
int device_command(xsynapse::cli::Context& context); // devices, keys and ceilings
int rights_command(xsynapse::cli::Context& context);

/* interfaces */
int gui_command(xsynapse::cli::Context& context); // throws InvalidArgument: built without the window
int tty_command(xsynapse::cli::Context& context); // throws InvalidArgument: asked for an agent

} // namespace end

#endif /* COMMANDS_H */
