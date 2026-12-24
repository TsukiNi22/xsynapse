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
##  @file commands.cpp

File Description:
##  Dispatch of the commands, and what they share
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/access/rights.hpp"
#include "xsynapse/ui/cli/commands.hpp"
#include "xsynapse/core/version.hpp"
#include <functional>
#include <map>

using Command = int (*)(xsynapse::cli::Context&);

int xsynapse::cli::run(xsynapse::cli::Context& context)
{
    static const std::map<std::string, Command, std::less<>> COMMANDS = {
        {"find", xsynapse::cli::find_command}, {"read", xsynapse::cli::read_command}, {"write", xsynapse::cli::write_command},
        {"links", xsynapse::cli::links_command}, {"list", xsynapse::cli::list_command}, {"vault", xsynapse::cli::vault_command},
        {"history", xsynapse::cli::history_command}, {"trash", xsynapse::cli::trash_command},
        {"delete", xsynapse::cli::delete_command}, {"rename", xsynapse::cli::rename_command},
        {"move", xsynapse::cli::move_command}, {"index", xsynapse::cli::index_command},
        {"import", xsynapse::cli::import_command}, {"export", xsynapse::cli::export_command},
        {"sync", xsynapse::cli::sync_command},
        {"settings", xsynapse::cli::settings_command}, {"setup", xsynapse::cli::setup_command},
        {"doctor", xsynapse::cli::doctor_command}, {"mcp", xsynapse::cli::mcp_command},
        {"gui", xsynapse::cli::gui_command}, {"tty", xsynapse::cli::tty_command}, {"serve", xsynapse::cli::serve_command},
        {"share", xsynapse::cli::share_command}, {"device", xsynapse::cli::device_command},
        {"rights", xsynapse::cli::rights_command},
    };
    const xsynapse::cli::Arguments& arguments = context.arguments;

    if (arguments.common.version) {
        context.output << "xsynapse " << XSYNAPSE_VERSION << '\n';
        return OK;
    }
    if (!arguments.common.completion.empty() || arguments.command == "completion") {
        context.output << xsynapse::cli::completion_text(arguments.common.completion.empty()
            ? xsynapse::cli::target(context, 0, "shell") : arguments.common.completion);
        return OK;
    }
    if (arguments.common.doctor) return xsynapse::cli::doctor_command(context);
    if (arguments.common.interface == x::app::Interface::Gui) return xsynapse::cli::gui_command(context);
    if (arguments.common.interface == x::app::Interface::Web) return xsynapse::cli::serve_command(context);
    if (arguments.common.interface == x::app::Interface::Tty) return xsynapse::cli::tty_command(context);
    // Alone: what can be done
    if (arguments.command.empty()) return xsynapse::cli::list_command(context);
    const auto it = COMMANDS.find(arguments.command);
    if (it == COMMANDS.end())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "unknown command: " + arguments.command + " (see --help)");
    return it->second(context);
}

xsynapse::agent::Actor xsynapse::cli::actor_of(const xsynapse::cli::Context& context)
{
    if (context.arguments.actor.empty()) {
        const std::string author = xsynapse::settings::load_settings(context.places.config).author;
        return {.name = author};
    }
    xsynapse::access::Rights rights(context.places.config);
    rights.load();
    return {context.arguments.actor,
        xsynapse::access::lower(rights.agent(), rights.ceiling(xsynapse::access::Way::Local))};
}

void xsynapse::cli::require(const xsynapse::agent::Actor& actor, const xsynapse::access::Level needed,
    std::string_view vault, std::string_view folder)
{
    // Without a vault the action is about the computer: the level has to hold on every vault
    const bool allowed = vault.empty()
        ? xsynapse::access::lowest_level(actor.grant) >= needed
        : xsynapse::access::allows(actor.grant, needed, vault, folder);

    if (!allowed)
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnauthorizedCall,
            "not allowed for " + actor.name + ": needs the right to " + std::string(xsynapse::access::level_name(needed)));
}

xsynapse::access::Level xsynapse::cli::level_named(const std::string& name)
{
    const std::optional<xsynapse::access::Level> level = xsynapse::access::level_from(name);

    if (!level)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "unknown level: " + name + " (none, read, add, edit, admin)");
    return *level;
}

std::pair<std::string, std::string> xsynapse::cli::vault_folder(std::string_view in)
{
    const std::size_t slash = in.find('/');

    if (slash == std::string_view::npos) return {std::string(in), ""};
    return {std::string(in.substr(0, slash)), std::string(in.substr(slash + 1))};
}

bool xsynapse::cli::confirm(xsynapse::cli::Context& context, std::string_view question)
{
    std::string answer;

    if (context.arguments.yes) return true;
    if (!context.interactive) {
        context.output << question << ": not done, add --yes to agree\n";
        return false;
    }
    context.output << question << " [y/N] " << std::flush;
    return static_cast<bool>(std::getline(context.input, answer)) && (answer == "y" || answer == "Y" || answer == "yes");
}

const std::string& xsynapse::cli::target(const xsynapse::cli::Context& context, const std::size_t index, std::string_view what)
{
    if (index >= context.arguments.targets.size())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            context.arguments.command + ": " + std::string(what) + " missing");
    return context.arguments.targets[index];
}

std::string xsynapse::cli::joined(const std::vector<std::string>& words, const std::size_t from, const char between)
{
    std::string text;

    for (std::size_t i = from; i < words.size(); ++i) {
        if (!text.empty()) text += between;
        text += words[i];
    }
    return text;
}
