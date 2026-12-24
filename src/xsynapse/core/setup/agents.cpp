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
        return {.home = home, .config = from_environment("APPDATA", home / "AppData" / "Roaming"),
            .codex = from_environment("CODEX_HOME", home / ".codex")};
    #else
        return {.home = home, .config = from_environment("XDG_CONFIG_HOME", home / ".config"),
            .codex = from_environment("CODEX_HOME", home / ".codex")};
    #endif
}

// Installed: its folder is there, or its program in the PATH
static xsynapse::setup::Agent found(xsynapse::setup::Agent agent, const std::filesystem::path& folder, const char* program)
{
    std::error_code error;

    agent.present = std::filesystem::is_directory(folder, error)
        || (program != nullptr && x::app::find_program(program).has_value());
    return agent;
}

static void add_command_line(std::vector<xsynapse::setup::Agent>& list, const xsynapse::setup::Home& home)
{
    const std::filesystem::path claude = home.home / ".claude";
    const std::filesystem::path codex = home.codex.empty() ? home.home / ".codex" : home.codex;
    const std::filesystem::path gemini = home.home / ".gemini";
    const std::filesystem::path opencode = home.config / "opencode";

    // xcluster runs Claude Code: its sessions are covered by this entry
    list.push_back(found({.id = "claude", .label = "Claude Code (and xcluster)", .method = xsynapse::setup::Method::Command,
        .file = home.home / ".claude.json", .key = "mcpServers", .rule = claude / "CLAUDE.md"}, claude, "claude"));
    list.push_back(found({.id = "codex", .label = "Codex CLI", .method = xsynapse::setup::Method::Toml,
        .file = codex / "config.toml", .key = "mcp_servers", .rule = codex / "AGENTS.md"}, codex, "codex"));
    list.push_back(found({.id = "gemini", .label = "Gemini CLI", .method = xsynapse::setup::Method::Json,
        .file = gemini / "settings.json", .key = "mcpServers", .rule = gemini / "GEMINI.md"}, gemini, "gemini"));
    list.push_back(found({.id = "opencode", .label = "opencode", .method = xsynapse::setup::Method::Json,
        .file = opencode / "opencode.json", .key = "mcp", .shape = xsynapse::setup::Shape::OpenCode,
        .rule = opencode / "AGENTS.md"}, opencode, "opencode"));
    list.push_back(found({.id = "goose", .label = "Goose", .method = xsynapse::setup::Method::Manual,
        .file = home.config / "goose" / "config.yaml", .key = "extensions"}, home.config / "goose", "goose"));
    list.push_back(found({.id = "continue", .label = "Continue", .method = xsynapse::setup::Method::File,
        .file = home.home / ".continue" / "mcpServers" / "xsynapse.yaml"}, home.home / ".continue", nullptr));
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

    list.push_back(found({.id = "cursor", .label = "Cursor", .method = xsynapse::setup::Method::Json,
        .file = cursor / "mcp.json", .key = "mcpServers"}, cursor, "cursor"));
    list.push_back(found({.id = "claude-desktop", .label = "Claude Desktop", .method = xsynapse::setup::Method::Json,
        .file = desktop / "claude_desktop_config.json", .key = "mcpServers"}, desktop, nullptr));
    list.push_back(found({.id = "vscode", .label = "VS Code", .method = xsynapse::setup::Method::Json,
        .file = code / "mcp.json", .key = "servers", .shape = xsynapse::setup::Shape::Typed}, code, "code"));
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
    add_editors(list, home);
    return list;
}
