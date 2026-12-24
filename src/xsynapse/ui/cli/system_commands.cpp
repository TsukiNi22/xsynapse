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
##  @file system_commands.cpp

File Description:
##  Settings, agents of this computer, MCP server and checks
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/meaning/profiles.hpp"
#include "xsynapse/core/meaning/meaning.hpp"
#include "xsynapse/core/access/rights.hpp"
#include "xsynapse/ui/cli/commands.hpp"
#include "xsynapse/core/mcp/tools.hpp"
#include <x/app/process/Command.hpp>
#include <x/app/doctor/Doctor.hpp>
#include <x/mcp/Server.hpp>
#include <filesystem>
#include <algorithm>
#include <iostream>
#include <sstream>
#include <chrono>

static std::vector<std::string> lines_of(const std::string& text)
{
    std::vector<std::string> lines;
    std::istringstream stream(text);
    std::string line;

    while (std::getline(stream, line))
        lines.push_back(line);
    return lines;
}

// Only the part that changes, what is before and after it being the same
static void show_change(std::ostream& output, const xsynapse::setup::Change& change)
{
    const std::vector<std::string> before = lines_of(change.before);
    const std::vector<std::string> after = lines_of(change.after);
    std::size_t head = 0;
    std::size_t tail = 0;

    while (head < before.size() && head < after.size() && before[head] == after[head])
        ++head;
    while (tail < before.size() - head && tail < after.size() - head
        && before[before.size() - 1 - tail] == after[after.size() - 1 - tail])
        ++tail;
    output << xsynapse::vault::utf8(change.file) << (change.before.empty() ? " (new)\n" : "\n");
    for (std::size_t i = head; i < before.size() - tail; ++i)
        output << "  - " << before[i] << '\n';
    for (std::size_t i = head; i < after.size() - tail; ++i)
        output << "  + " << after[i] << '\n';
}

// To be pasted in a shell: an argument with a blank is quoted
static std::string command_line(const std::vector<std::string>& command)
{
    std::string line;

    for (const std::string& argument: command) {
        if (!line.empty()) line += ' ';
        line += argument.find(' ') == std::string::npos ? argument : '"' + argument + '"';
    }
    return line;
}

static bool run_plan(xsynapse::cli::Context& context, const xsynapse::setup::Agent& agent, const xsynapse::setup::Plan& plan)
{
    if (plan.changes.empty() && plan.command.empty() && plan.manual.empty()) {
        context.output << agent.label << ": nothing to change\n";
        return true;
    }
    context.output << "== " << agent.label << '\n';
    if (!plan.command.empty()) context.output << "$ " << command_line(plan.command) << '\n';
    for (const xsynapse::setup::Change& change: plan.changes)
        show_change(context.output, change);
    if (!plan.manual.empty()) context.output << "by hand: " << plan.manual << '\n';
    if (plan.changes.empty() && plan.command.empty()) return true;
    if (!xsynapse::cli::confirm(context, "Apply to " + agent.label + "?")) return false;

    // An agent installed as a script (claude.cmd of npm on Windows) is not a program that can be started
    if (!plan.command.empty() && !x::app::find_program(plan.command.front())) {
        xsynapse::setup::apply(plan);
        context.output << "not in the PATH: " << plan.command.front() << ", run by hand: " << command_line(plan.command) << '\n';
        return false;
    }
    if (!plan.command.empty()) {
        const std::vector<std::string> arguments(plan.command.begin() + 1, plan.command.end());
        const x::app::CommandResult result = x::app::run_command(plan.command.front(), arguments, {.timeout = std::chrono::seconds(60)});
        if (result.code != 0)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Write,
                agent.label + ": " + plan.command.front() + " failed: " + result.output);
    }
    xsynapse::setup::apply(plan);
    context.output << "done\n";
    return true;
}

// "configured", "available"...
static std::string_view state_of(const xsynapse::setup::Agent& agent, const std::string& program)
{
    if (!agent.present) return "not found";
    if (agent.method == xsynapse::setup::Method::Manual) return "by hand";
    const xsynapse::setup::Plan plan = xsynapse::setup::plan_install(agent, program);
    return plan.changes.empty() && plan.command.empty() && plan.manual.empty() ? "configured" : "available";
}

// Downloads the model when it is missing and agreed
static bool pull_model(xsynapse::cli::Context& context, const xsynapse::meaning::Profile& profile)
{
    if (!x::app::find_program("ollama")) {
        context.output << "ollama not found: install it, then `ollama pull " << profile.model << "` and run this again\n";
        return false;
    }
    const x::app::CommandResult listed = x::app::run_command("ollama", {"list"});
    if (listed.code == 0 && listed.output.find(profile.model) != std::string::npos) return true;
    if (!xsynapse::cli::confirm(context, "Download " + profile.model + " (" + profile.size + ")?")) return false;
    const x::app::CommandResult pulled = x::app::run_command("ollama", {"pull", profile.model}, {.timeout = std::chrono::minutes(30)});
    if (pulled.code != 0)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "ollama pull failed: " + pulled.output);
    return true;
}

static int setup_vectors(xsynapse::cli::Context& context)
{
    xsynapse::settings::Settings settings = xsynapse::settings::load_settings(context.places.config);
    const std::string wanted = context.arguments.targets.size() > 1 ? context.arguments.targets[1] : "";

    if (wanted == "off") {
        settings.vectors.enabled = false;
        xsynapse::settings::save_settings(context.places.config, settings);
        context.output << "search by meaning off\n";
        return OK;
    }
    const xsynapse::meaning::Profile& profile = wanted.empty()
        ? xsynapse::meaning::recommended(xsynapse::meaning::free_video_memory()) : xsynapse::meaning::profile_named(wanted);
    context.output << "profile: " << profile.name << "\nmodel: " << profile.model << "\nsize: " << profile.size
        << "\nlicence: " << profile.licence << "\nsource: " << profile.source << "\nserver: " << settings.vectors.url << '\n';
    if (settings.vectors.api == "ollama") {
        if (!pull_model(context, profile)) return 1;
    } else {
        context.output << "your server has to serve this model\n";
    }
    settings.vectors.enabled = true;
    settings.vectors.model = profile.model;
    settings.vectors.dimensions = profile.dimensions;
    xsynapse::settings::save_settings(context.places.config, settings);
    context.output << "search by meaning on: `xsynapse index` makes the vectors\n";
    return OK;
}

int xsynapse::cli::setup_command(xsynapse::cli::Context& context)
{
    const std::vector<std::string>& targets = context.arguments.targets;
    const std::string action = targets.empty() ? "list" : targets.front();
    const std::vector<xsynapse::setup::Agent> agents = xsynapse::setup::agents(context.home);
    bool done = true;

    xsynapse::cli::require(xsynapse::cli::actor_of(context), xsynapse::access::Level::Admin);
    if (action == "vectors") return setup_vectors(context);
    if (action == "list") {
        for (const xsynapse::setup::Agent& agent: agents)
            context.output << agent.id << "  " << agent.label << "  " << state_of(agent, context.program) << '\n';
        context.output << "xsynapse setup agents [id...] declares xsynapse, setup remove [id...] undoes it\n";
        return OK;
    }
    if (action != "agents" && action != "remove")
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "setup: list, agents, remove or vectors");

    for (std::size_t i = 1; i < targets.size(); ++i)
        if (std::ranges::none_of(agents, [&](const xsynapse::setup::Agent& agent) {return agent.id == targets[i];}))
            throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "no agent " + targets[i]);
    for (const xsynapse::setup::Agent& agent: agents) {
        // Without names: every agent found on this computer
        const bool chosen = targets.size() == 1 ? agent.present : std::ranges::find(targets, agent.id) != targets.end();
        if (!chosen) continue;
        const xsynapse::setup::Plan plan = action == "remove"
            ? xsynapse::setup::plan_remove(agent) : xsynapse::setup::plan_install(agent, context.program);
        if (!run_plan(context, agent, plan)) done = false;
    }
    return done ? OK : 1;
}

int xsynapse::cli::settings_command(xsynapse::cli::Context& context)
{
    const std::vector<std::string>& targets = context.arguments.targets;
    xsynapse::settings::Settings settings = xsynapse::settings::load_settings(context.places.config);

    xsynapse::cli::require(xsynapse::cli::actor_of(context), xsynapse::access::Level::Admin);
    if (targets.empty()) {
        for (const std::string& key: xsynapse::settings::setting_keys())
            context.output << key << " = " << xsynapse::settings::setting(settings, key) << '\n';
        return OK;
    }
    if (targets.size() == 1) {
        context.output << xsynapse::settings::setting(settings, targets.front()) << '\n';
        return OK;
    }
    xsynapse::settings::set_setting(settings, targets.front(), xsynapse::cli::joined(targets, 1, ' '));
    xsynapse::settings::save_settings(context.places.config, settings);
    return OK;
}

static x::app::CheckResult check_vaults(const xsynapse::vault::Places& places)
{
    const xsynapse::vault::Library library(places);
    const std::size_t listed = library.entries().size();
    std::size_t unreadable = 0;
    std::size_t opened = 0;

    for (const xsynapse::vault::Vault& vault: library.openAll()) {
        xsynapse::index::Index index(vault);
        unreadable += index.refresh().broken.size();
        ++opened;
    }
    if (listed == 0) return {x::app::Health::Warning, "none", "xsynapse vault add <name> <folder>"};
    if (opened != listed) return {x::app::Health::Warning, std::to_string(listed - opened) + " missing", "xsynapse vault list"};
    if (unreadable > 0) return {x::app::Health::Warning, std::to_string(unreadable) + " notes unreadable", "xsynapse index"};
    return {x::app::Health::Ok, std::to_string(listed) + " opened", ""};
}

static x::app::CheckResult check_vectors(const xsynapse::vault::Places& places)
{
    const xsynapse::settings::Vectors settings = xsynapse::settings::load_settings(places.config).vectors;

    if (!settings.enabled) return {x::app::Health::Ok, "off", ""};
    try {
        const std::shared_ptr<xsynapse::meaning::IEmbedder> embedder = xsynapse::meaning::embedder_of(settings, places.cache);
        if (!embedder) return {x::app::Health::Warning, "no model", "xsynapse setup vectors"};
        (void)embedder->embed({"ping"});
    } catch (const utils::exception::IException& error) {
        return {x::app::Health::Warning, error.info(), "xsynapse setup vectors"};
    }
    return {x::app::Health::Ok, settings.model, ""};
}

static x::app::CheckResult check_program(const char* name, const char* use)
{
    const std::optional<std::filesystem::path> found = x::app::find_program(name);

    if (!found) return {x::app::Health::Warning, "not in the PATH", std::string("needed to ") + use};
    return {x::app::Health::Ok, found->string(), ""};
}

int xsynapse::cli::doctor_command(xsynapse::cli::Context& context)
{
    x::app::Doctor doctor;

    doctor.add("vaults", [&] {return check_vaults(context.places);})
        .add("vectors", [&] {return check_vectors(context.places);})
        .add("git", [] {return check_program("git", "sync with a repository");})
        .add("curl", [] {return check_program("curl", "search by meaning");});
    const std::vector<x::app::Finding> findings = doctor.run();
    if (context.arguments.common.json) context.output << x::app::report_json(findings).dump(2) << '\n';
    else context.output << x::app::report_text(findings);
    return x::app::healthy(findings) ? OK : 1;
}

// What an agent of this computer holds now, held to `vault` when the server is bound to one
static xsynapse::access::Grant local_agent(const std::filesystem::path& config, const std::string& vault, const std::string& folder)
{
    xsynapse::access::Rights rights(config);

    rights.load();
    const xsynapse::access::Grant grant = xsynapse::access::lower(rights.agent(), rights.ceiling(xsynapse::access::Way::Local));
    if (vault.empty()) return grant;
    return xsynapse::access::narrowed(grant, vault, folder).value_or(xsynapse::access::Grant{});
}

int xsynapse::cli::mcp_command(xsynapse::cli::Context& context)
{
    const std::string& in = context.arguments.in.empty() ? context.arguments.vault : context.arguments.in;
    xsynapse::agent::Service service{xsynapse::vault::Library(context.places)};
    auto [vault, folder] = xsynapse::cli::vault_folder(in);

    if (!vault.empty()) vault = service.library().open(vault).name();
    if (!folder.empty()) folder = xsynapse::vault::safe_folder(folder);
    const xsynapse::access::Grant grant = local_agent(context.places.config, vault, folder);
    if (!vault.empty() && xsynapse::access::highest_level(grant) == xsynapse::access::Level::None)
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnauthorizedCall,
            "agents have no right on " + in + " (see xsynapse rights)");
    const std::string name = context.arguments.actor.empty() ? "agent" : context.arguments.actor;
    // Nothing but the protocol goes to the output
    xsynapse::cli::use_vectors(context, service, std::cerr);
    xsynapse::mcp::Client client{.service = service, .actor = {name, grant}};
    client.rights = [config = context.places.config, vault, folder]() {return local_agent(config, vault, folder);};
    x::mcp::Registry registry;
    xsynapse::mcp::add_tools(registry, client);
    x::mcp::Server server(xsynapse::mcp::server_info(), registry, xsynapse::mcp::policy_of(grant));
    return server.serve(context.input, context.output);
}
