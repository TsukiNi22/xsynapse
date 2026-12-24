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
##  @file agents.hpp

File Description:
##  Declaration of the MCP server in the agents of this computer, undone the same way
\**************************************************************/

#ifndef AGENTS_H
    #define AGENTS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>       // _nodiscard
    #include <x/app/environment.hpp> // x::app::Environment
    #include <string_view>           // std::string_view
    #include <filesystem>            // std::filesystem::path
    #include <optional>              // std::optional
    #include <string>                // std::string
    #include <vector>                // std::vector

    //----------------------------------------------------------------//
    /* ENUM */

namespace xsynapse::setup { // namespace start

// How the server is declared
enum class Method {
    Json,    // an object in a JSON file
    Toml,    // a block between marks in a TOML file
    Command, // by the program of the agent
    Manual,  // the text to paste is shown
};

// Shape of the entry, in a JSON file or in the text to paste
enum class Shape {
    Standard, // {"command", "args"}
    Copilot,  // {"type": "stdio", "command", "args", "tools"}
    OpenCode, // {"type": "local", "command": [...], "enabled"}
    Goose,    // YAML of its extensions
    Continue, // YAML of its servers
};

    //----------------------------------------------------------------//
    /* STRUCT */

// Folders the files of the agents are in: of the user, or of a test
struct Home {
    std::filesystem::path home;
    std::filesystem::path config; // ~/.config, or %APPDATA%
    std::filesystem::path codex{}; // "": home/.codex
    std::filesystem::path copilot{}; // "": home/.copilot
};

struct Agent {
    std::string id;
    std::string label;
    xsynapse::setup::Method method = xsynapse::setup::Method::Manual;
    std::filesystem::path file; // of the MCP servers
    std::string key;            // of the object of the servers
    xsynapse::setup::Shape shape = xsynapse::setup::Shape::Standard;
    std::filesystem::path rule = {}; // instructions read by the agent, empty: none
    bool present = false;       // found on this computer
};

// A file as it is and as it will be, "" for no file
struct Change {
    std::filesystem::path file;
    std::string before;
    std::string after;
};

struct Plan {
    std::vector<xsynapse::setup::Change> changes;
    std::vector<std::string> command; // program then arguments, empty: none
    std::string manual;               // what the user has to do, "": nothing
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// Of the user of this computer, moved by the variables of `environment`
_nodiscard xsynapse::setup::Home user_home(const x::app::Environment& environment);
_nodiscard std::vector<xsynapse::setup::Agent> agents(const xsynapse::setup::Home& home);

// `program`: of xsynapse. Nothing is written. Empty plan: already as wanted
_nodiscard xsynapse::setup::Plan plan_install(const xsynapse::setup::Agent& agent, const std::string& program);
_nodiscard xsynapse::setup::Plan plan_remove(const xsynapse::setup::Agent& agent);

// Writes the changes, the file replaced kept beside as "<name>.xsynapse-backup". Throws Write
void apply(const xsynapse::setup::Plan& plan);

// The rule of at most five lines, with its marks
_nodiscard const std::string& rule_text(void);

} // namespace end

#endif /* AGENTS_H */
