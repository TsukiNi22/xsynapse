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
##  @file agent_commands.cpp

File Description:
##  find, read, write, links and list: what agents do, also by hand
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/meaning/meaning.hpp"
#include "xsynapse/ui/cli/commands.hpp"
#include <nlohmann/json.hpp>
#include <iostream>
#include <iterator>

static xsynapse::agent::Service service_of(const xsynapse::cli::Context& context)
{
    return xsynapse::agent::Service(xsynapse::vault::Library(context.places));
}

void xsynapse::cli::use_vectors(xsynapse::cli::Context& context, xsynapse::agent::Service& service, std::ostream& warnings)
{
    const xsynapse::settings::Settings settings = xsynapse::settings::load_settings(context.places.config);

    try {service.setEmbedder(xsynapse::meaning::embedder_of(settings.vectors, context.places.cache));}
    catch (const utils::exception::IException& error) {warnings << "! " << error.info() << '\n';}
}

static std::string hits_json(const xsynapse::search::Results& results)
{
    nlohmann::json hits = nlohmann::json::array();

    for (const xsynapse::search::Hit& hit: results.hits) {
        hits.push_back({{"ref", hit.id + "." + std::to_string(hit.number)}, {"title", hit.title}, {"section", hit.section},
            {"summary", hit.summary}, {"vault", hit.vault}, {"path", hit.path}, {"score", hit.score}});
    }
    return nlohmann::json({{"mode", xsynapse::search::mode_name(results.used)}, {"hits", hits},
        {"warnings", results.warnings}}).dump(2) + "\n";
}

static std::string hits_text(const xsynapse::search::Results& results)
{
    std::string text;

    for (const std::string& warning: results.warnings)
        text += "! " + warning + "\n";
    if (results.hits.empty()) return text + "nothing found\n";
    for (const xsynapse::search::Hit& hit: results.hits)
        text += hit.title + " > " + hit.section + "  [" + hit.id + "." + std::to_string(hit.number) + "]\n    " + hit.summary + "\n";
    return text;
}

int xsynapse::cli::find_command(xsynapse::cli::Context& context)
{
    const xsynapse::cli::Arguments& arguments = context.arguments;
    const xsynapse::settings::Settings settings = xsynapse::settings::load_settings(context.places.config);
    xsynapse::agent::Service service = service_of(context);
    xsynapse::agent::FindRequest request;

    request.query = xsynapse::cli::joined(arguments.targets, 0, ' ');
    request.mode = arguments.mode.empty() ? settings.mode : arguments.mode;
    request.in = arguments.in.empty() ? arguments.vault : arguments.in;
    request.most = arguments.most == 0 ? settings.hits : arguments.most;
    if (request.query.empty()) (void)xsynapse::cli::target(context, 0, "words");
    xsynapse::cli::use_vectors(context, service, std::cerr); // the output may be JSON

    const xsynapse::search::Results results = service.search(xsynapse::cli::actor_of(context), request);
    if (arguments.common.json) context.output << hits_json(results);
    else if (arguments.human || context.terminal) context.output << hits_text(results);
    else context.output << xsynapse::agent::render_hits(results);
    return results.hits.empty() ? 1 : OK;
}

int xsynapse::cli::read_command(xsynapse::cli::Context& context)
{
    xsynapse::agent::Service service = service_of(context);
    xsynapse::agent::Session session; // one call: nothing was read before

    (void)xsynapse::cli::target(context, 0, "ref");
    context.output << service.read(session, xsynapse::cli::actor_of(context),
        xsynapse::cli::joined(context.arguments.targets, 0, ','), context.arguments.again);
    return OK;
}

int xsynapse::cli::write_command(xsynapse::cli::Context& context)
{
    const xsynapse::cli::Arguments& arguments = context.arguments;
    xsynapse::agent::Service service = service_of(context);
    xsynapse::agent::Session session;
    xsynapse::agent::WriteRequest request;

    request.ref = arguments.ref;
    request.in = arguments.in.empty() ? arguments.vault : arguments.in;
    request.text = arguments.text.empty() ? xsynapse::cli::joined(arguments.targets, 0, ' ') : arguments.text;
    if (request.text.empty() || request.text == "-")
        request.text = std::string(std::istreambuf_iterator<char>(context.input), std::istreambuf_iterator<char>());
    context.output << service.write(session, xsynapse::cli::actor_of(context), request);
    return OK;
}

int xsynapse::cli::links_command(xsynapse::cli::Context& context)
{
    xsynapse::agent::Service service = service_of(context);

    context.output << service.links(xsynapse::cli::actor_of(context), xsynapse::cli::target(context, 0, "note"),
        context.arguments.depth);
    return OK;
}

int xsynapse::cli::list_command(xsynapse::cli::Context& context)
{
    xsynapse::agent::Service service = service_of(context);
    const std::string in = context.arguments.targets.empty()
        ? (context.arguments.in.empty() ? context.arguments.vault : context.arguments.in) : context.arguments.targets.front();

    context.output << service.list(xsynapse::cli::actor_of(context), in);
    return OK;
}
