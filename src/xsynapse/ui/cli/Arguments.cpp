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
##  @file Arguments.cpp

File Description:
##  The flags, and the words of the command wherever they are
\**************************************************************/

#define _Attribute
#define _Exception
#define _Arguments
#include <utils/utils.hpp>
#include "xsynapse/ui/cli/Arguments.hpp"
#include <x/app/cli/completion.hpp>
#include <algorithm>
#include <optional>
#include <array>

// Flags followed by a value: their value is never a word of the command
static constexpr std::array<std::string_view, 13> VALUE_FLAGS = {
    "--mode", "--in", "-n", "--max", "--ref", "--vault", "--text", "--depth", "-p", "--port", "--completion", "--as", "--storage",
};
static constexpr std::string_view SHORT_FLAGS = "nptgVyh";

static const char* const DESCRIPTION =
    "Knowledge vault of linked notes, for people and for AI agents: what is read costs few tokens.\n"
    "Commands:\n"
    "  xsynapse find <words>             the best sections (--mode, --in, -n)\n"
    "  xsynapse read <ref>...            a note or its sections: k3f9, k3f9.2, k3f9.1-3 (--again)\n"
    "  xsynapse write [text|-]           \"# Title #tag\", \"== section\", \"key: value\", \"++\" (--ref, --in, --text)\n"
    "  xsynapse links <note>             links and backlinks (--depth)\n"
    "  xsynapse list [vault/folder]      vaults, folders and notes\n"
    "  xsynapse vault [list|add <name> <folder>|default <name>|forget <name>|set <name> <key> <value>]\n"
    "  xsynapse vault clone <url> <folder>  a repository and the vaults it holds\n"
    "  xsynapse import <folder> [--in f] an Obsidian vault, only read (--vault)\n"
    "  xsynapse export <folder>          as a Markdown vault (--vault)\n"
    "  xsynapse sync [status|init [folder]|remote <url>|commit|pull|push]\n"
    "  xsynapse sync [resolve <path> ours|theirs|ignore <folder>|annex <folder> [url]]\n"
    "  xsynapse history <note> [restore <version>]\n"
    "  xsynapse trash [list|restore <entry>|empty]\n"
    "  xsynapse delete <note>            to the trash\n"
    "  xsynapse rename <note> <title>    the old title stays an alias\n"
    "  xsynapse move <note> <folder>\n"
    "  xsynapse index [rebuild]\n"
    "  xsynapse settings [key [value]]\n"
    "  xsynapse setup [agents|remove] [agent...]  declare xsynapse in the AI agents of this computer\n"
    "  xsynapse setup vectors [small|gpu|tiny|off] search by meaning with a local model\n"
    "  xsynapse mcp [--as <name>] [--in <vault[/folder]>]\n"
    "                                    MCP server on stdio, bound to one vault with --in\n"
    "  xsynapse gui [note]               the window (--gui): notes, links, graph in 2D and 3D\n"
    "  xsynapse tty [note]               the terminal interface (--tty): tree, note, links, graph\n"
    "  xsynapse serve                    the web interface on this computer (--web, -p)\n"
    "  xsynapse share <way> [host]       to paired devices: lan, tailscale, upnp, bore, cloudflared, ngrok, manual\n"
    "  xsynapse device [list|add <name> [level]|revoke <name>|rights <name> <level>|ceiling <way> <level>]\n"
    "  xsynapse rights [list|grant <vault> <level> [folder...]|revoke <vault>|reset <vault>|default <level>]\n"
    "                                    what the agents of this computer may do\n"
    "  xsynapse doctor                   what is there and what is missing\n"
    "  xsynapse completion <bash|zsh|fish>";

static void setup_parser(utils::arguments::ArgParser& parser)
{
    parser.setDefaultUsage();
    parser.setFlag("mode", {"", "", "mode", ""}, {{"mode", true, utils::arguments::defaultTrueParsingHook}}, "auto, exact, grep, fuzzy, rank, meaning or all (find)");
    parser.setFlag("in", {"", "", "in", ""}, {{"where", true, utils::arguments::defaultTrueParsingHook}}, "Vault, folder or vault/folder, several separated by ','");
    parser.setFlag("max", {"n", "", "max", ""}, {{"number", true, utils::arguments::defaultSizetParsingHook}}, "Most hits (find)");
    parser.setFlag("ref", {"", "", "ref", ""}, {{"ref", true, utils::arguments::defaultTrueParsingHook}}, "Note or section changed (write)");
    parser.setFlag("text", {"", "", "text", ""}, {{"text", true, utils::arguments::defaultTrueParsingHook}}, "What is written (write), else the words or the input");
    parser.setFlag("vault", {"", "", "vault", "XSYNAPSE_VAULT"}, {{"name", true, utils::arguments::defaultTrueParsingHook}}, "Only this vault");
    parser.setFlag("depth", {"", "", "depth", ""}, {{"levels", true, utils::arguments::defaultSizetParsingHook}}, "Links followed (links, default: 1)");
    parser.setFlag("storage", {"", "", "storage", ""}, {{"kind", true, utils::arguments::defaultTrueParsingHook}}, "files or packed (vault add)");
    parser.setFlag("as", {"", "", "as", "XSYNAPSE_AS"}, {{"name", true, utils::arguments::defaultTrueParsingHook}}, "Name of an agent: signs what it writes, with the rights of the agents");
    parser.setFlag("port", {"p", "", "port", "XSYNAPSE_PORT"}, {{"port", true, utils::arguments::defaultSizetParsingHook}}, "Port of the web server");
    parser.setFlag("yes", {"y", "", "yes", ""}, {}, "Don't ask before acting");
    parser.setFlag("again", {"", "", "again", ""}, {}, "Give again what was already read (read)");
    parser.setFlag("human", {"", "", "human", ""}, {}, "Output for a person even out of a terminal");
    x::app::add_common_flags(parser, x::app::CommonFlag::Tty | x::app::CommonFlag::Gui | x::app::CommonFlag::Web
        | x::app::CommonFlag::Json | x::app::CommonFlag::Doctor | x::app::CommonFlag::Completion | x::app::CommonFlag::Version);
}

// "-bar" is a word excluded from a search, "- item" a list of a note: neither is a flag
static bool is_flag(const std::string& word)
{
    if (word.size() < 2 || word.front() != '-' || word.find_first_of(" \n") != std::string::npos) return false;
    return word[1] == '-' || (word.size() == 2 && SHORT_FLAGS.find(word[1]) != std::string_view::npos);
}

static unsigned long number_of(const std::string& value, const unsigned long most)
{
    const unsigned long number = std::stoul(value);

    if (number > most) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "too big: " + value);
    return number;
}

static void assign(xsynapse::cli::Arguments& arguments, const std::string& id, const std::string& value)
{
    if (id == "mode") arguments.mode = value;
    else if (id == "in") arguments.in = value;
    else if (id == "ref") arguments.ref = value;
    else if (id == "text") arguments.text = value;
    else if (id == "vault") arguments.vault = value;
    else if (id == "as") arguments.actor = value;
    else if (id == "storage") arguments.storage = value;
    else if (id == "max") arguments.most = number_of(value, 100);
    else if (id == "depth") arguments.depth = static_cast<unsigned>(number_of(value, 5));
    else if (id == "port") arguments.port = static_cast<std::uint16_t>(number_of(value, 65535));
    else if (id == "yes") arguments.yes = true;
    else if (id == "again") arguments.again = true;
    else if (id == "human") arguments.human = true;
}

xsynapse::cli::Arguments xsynapse::cli::parse_arguments(const std::vector<std::string>& argv)
{
    utils::arguments::ArgParser parser("xsynapse", DESCRIPTION);
    std::vector<std::string> flags = {argv.empty() ? "xsynapse" : argv.front()};
    std::vector<std::string> words;
    xsynapse::cli::Arguments arguments;
    bool literal = false; // after "--"

    // The words of the command are anywhere, the parser only sees the flags
    for (std::size_t i = 1; i < argv.size(); ++i) {
        const std::string& word = argv[i];
        const bool value = std::ranges::find(VALUE_FLAGS, flags.back()) != VALUE_FLAGS.end();
        if (!literal && !value && word == "--") literal = true;
        else if (value || (!literal && is_flag(word))) flags.push_back(word);
        else words.push_back(word);
    }
    if (!words.empty()) {
        arguments.command = words.front();
        arguments.targets.assign(words.begin() + 1, words.end());
    }

    setup_parser(parser);
    const utils::arguments::ParsedUsages usages = parser.parse(flags);
    for (const auto &[id, _, values]: usages.front().arguments)
        assign(arguments, id, values.empty() ? "" : values.front());
    arguments.common = x::app::read_common(usages);
    return arguments;
}

std::string xsynapse::cli::completion_text(std::string_view shell)
{
    utils::arguments::ArgParser parser("xsynapse", DESCRIPTION);
    const std::optional<x::app::Shell> named = x::app::shell_named(shell);
    const std::vector<std::string> commands = {
        "find", "read", "write", "links", "list", "vault", "history", "trash", "delete", "rename", "move",
        "index", "import", "export", "sync", "settings", "setup", "mcp", "gui", "tty", "serve", "share", "device", "rights", "doctor",
        "completion",
    };

    if (!named)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "unknown shell (bash, zsh, fish): " + std::string(shell));
    setup_parser(parser);
    return x::app::completion_script(*named, parser, {.program = "xsynapse", .commands = commands, .values = {}});
}
