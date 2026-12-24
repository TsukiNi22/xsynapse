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
##  @file agents.cpp

File Description:
##  The agents known and where they read their settings
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsynapse/core/setup/agents.hpp"
#include <x/app/doctor/Doctor.hpp>
#include <x/app/paths/Paths.hpp>
#include <cstdlib>

static std::filesystem::path from_environment(const char* name, const std::filesystem::path& fallback)
{
    const char* value = std::getenv(name);

    return value == nullptr || *value == '\0' ? fallback : std::filesystem::path(value);
}

xsynapse::setup::Home xsynapse::setup::user_home(void)
{
    const std::filesystem::path home = x::app::home_folder();

    #ifdef _WIN32
        const std::filesystem::path config = from_environment("APPDATA", home / "AppData" / "Roaming");
    #else
        const std::filesystem::path config = from_environment("XDG_CONFIG_HOME", home / ".config");
    #endif
    return {.home = home, .config = config, .codex = from_environment("CODEX_HOME", home / ".codex"),
        .copilot = from_environment("COPILOT_HOME", home / ".copilot")};
}

// Installed: its folder is there, or its program in the PATH
static xsynapse::setup::Agent found(xsynapse::setup::Agent agent, const std::filesystem::path& folder, const char* program)
{
    std::error_code error;

    agent.present = std::filesystem::is_directory(folder, error)
        || (program != nullptr && x::app::find_program(program).has_value());
    return agent;
}

// opencode reads ~/.config on every system; its file may be the one that takes comments
static void add_opencode(std::vector<xsynapse::setup::Agent>& list, const xsynapse::setup::Home& home)
{
    #ifdef _WIN32
        const std::filesystem::path folder = home.home / ".config" / "opencode";
    #else
        const std::filesystem::path folder = home.config / "opencode";
    #endif
    std::filesystem::path file = folder / "opencode.json";
    std::error_code error;

    if (!std::filesystem::exists(file, error) && std::filesystem::exists(folder / "opencode.jsonc", error))
        file = folder / "opencode.jsonc";
    list.push_back(found({.id = "opencode", .label = "opencode", .method = xsynapse::setup::Method::Json,
        .file = file, .key = "mcp", .shape = xsynapse::setup::Shape::OpenCode, .rule = folder / "AGENTS.md"},
        folder, "opencode"));
}

// Settings in YAML, rewritten by no one here: the text to paste is shown
static void add_manual(std::vector<xsynapse::setup::Agent>& list, const xsynapse::setup::Home& home)
{
    #ifdef _WIN32
        const std::filesystem::path goose = home.config / "Block" / "goose";
        const std::filesystem::path extensions = goose / "config" / "config.yaml";
    #else
        const std::filesystem::path goose = home.config / "goose";
        const std::filesystem::path extensions = goose / "config.yaml";
    #endif
    const std::filesystem::path continued = home.home / ".continue";

    list.push_back(found({.id = "goose", .label = "Goose", .method = xsynapse::setup::Method::Manual,
        .file = extensions, .key = "extensions", .shape = xsynapse::setup::Shape::Goose}, goose, "goose"));
    list.push_back(found({.id = "continue", .label = "Continue", .method = xsynapse::setup::Method::Manual,
        .file = continued / "config.yaml", .key = "mcpServers", .shape = xsynapse::setup::Shape::Continue},
        continued, nullptr));
}

static void add_command_line(std::vector<xsynapse::setup::Agent>& list, const xsynapse::setup::Home& home)
{
    const std::filesystem::path claude = home.home / ".claude";
    const std::filesystem::path codex = home.codex.empty() ? home.home / ".codex" : home.codex;
    const std::filesystem::path gemini = home.home / ".gemini";

    // xcluster runs Claude Code: its sessions are covered by this entry
    list.push_back(found({.id = "claude", .label = "Claude Code (and xcluster)", .method = xsynapse::setup::Method::Command,
        .file = home.home / ".claude.json", .key = "mcpServers", .rule = claude / "CLAUDE.md"}, claude, "claude"));
    list.push_back(found({.id = "codex", .label = "Codex CLI", .method = xsynapse::setup::Method::Toml,
        .file = codex / "config.toml", .key = "mcp_servers", .rule = codex / "AGENTS.md"}, codex, "codex"));
    list.push_back(found({.id = "gemini", .label = "Gemini CLI", .method = xsynapse::setup::Method::Json,
        .file = gemini / "settings.json", .key = "mcpServers", .rule = gemini / "GEMINI.md"}, gemini, "gemini"));
}

static void add_editors(std::vector<xsynapse::setup::Agent>& list, const xsynapse::setup::Home& home)
{
    const std::filesystem::path cursor = home.home / ".cursor";
    const std::filesystem::path desktop = home.config / "Claude";
    const std::filesystem::path code = home.config / "Code" / "User";
    const std::filesystem::path cline = code / "globalStorage" / "saoudrizwan.claude-dev";
    const std::filesystem::path windsurf = home.home / ".codeium" / "windsurf";
    const std::filesystem::path zed = home.config / "zed";
    const std::filesystem::path studio = home.home / ".lmstudio";
    const std::filesystem::path copilot = home.copilot.empty() ? home.home / ".copilot" : home.copilot;

    list.push_back(found({.id = "cursor", .label = "Cursor", .method = xsynapse::setup::Method::Json,
        .file = cursor / "mcp.json", .key = "mcpServers"}, cursor, "cursor"));
    list.push_back(found({.id = "claude-desktop", .label = "Claude Desktop", .method = xsynapse::setup::Method::Json,
        .file = desktop / "claude_desktop_config.json", .key = "mcpServers"}, desktop, nullptr));
    // Its Copilot agent reads this file; the mcp.json of the profile is deprecated
    list.push_back(found({.id = "vscode", .label = "VS Code (Copilot)", .method = xsynapse::setup::Method::Json,
        .file = copilot / "mcp-config.json", .key = "mcpServers", .shape = xsynapse::setup::Shape::Copilot}, code, "code"));
    list.push_back(found({.id = "windsurf", .label = "Windsurf", .method = xsynapse::setup::Method::Json,
        .file = windsurf / "mcp_config.json", .key = "mcpServers",
        .rule = windsurf / "memories" / "global_rules.md"}, windsurf, "windsurf"));
    list.push_back(found({.id = "zed", .label = "Zed", .method = xsynapse::setup::Method::Json,
        .file = zed / "settings.json", .key = "context_servers"}, zed, "zed"));
    list.push_back(found({.id = "cline", .label = "Cline", .method = xsynapse::setup::Method::Json,
        .file = cline / "settings" / "cline_mcp_settings.json", .key = "mcpServers",
        .rule = home.home / "Documents" / "Cline" / "Rules" / "xsynapse.md"}, cline, nullptr));
    list.push_back(found({.id = "lmstudio", .label = "LM Studio", .method = xsynapse::setup::Method::Json,
        .file = studio / "mcp.json", .key = "mcpServers"}, studio, "lms"));
}

std::vector<xsynapse::setup::Agent> xsynapse::setup::agents(const xsynapse::setup::Home& home)
{
    std::vector<xsynapse::setup::Agent> list;

    add_command_line(list, home);
    add_opencode(list, home);
    add_manual(list, home);
    add_editors(list, home);
    return list;
}
