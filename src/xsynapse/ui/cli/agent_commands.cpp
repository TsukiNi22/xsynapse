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
#include "xsynapse/core/note/Note.hpp"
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

// The documented fields of --json: docs/dev/XCLUSTER.md
static void add_section(nlohmann::json& sections, const xsynapse::note::Note& note, const xsynapse::note::Section& section)
{
    sections.push_back({{"ref", note.id + "." + std::to_string(section.number)}, {"name", section.name},
        {"summary", section.brief}, {"detail", section.detail}});
}

static std::string read_json(const std::vector<xsynapse::agent::Fetched>& fetched)
{
    nlohmann::json notes = nlohmann::json::array();
    nlohmann::json missing = nlohmann::json::array();

    for (const xsynapse::agent::Fetched& entry: fetched) {
        const xsynapse::note::Note& note = entry.note;
        nlohmann::json sections = nlohmann::json::array();
        if (entry.keys.empty()) {
            for (const xsynapse::note::Section& section: note.sections)
                add_section(sections, note, section);
        }
        for (const std::string& key: entry.keys) {
            const xsynapse::note::Section* section = xsynapse::note::find_section(note, key);
            if (section == nullptr) missing.push_back(note.id + "." + key);
            else add_section(sections, note, *section);
        }
        notes.push_back({{"ref", note.id}, {"title", note.title}, {"vault", entry.vault}, {"folder", entry.folder},
            {"tags", note.tags}, {"sections", sections}});
    }
    return nlohmann::json({{"notes", notes}, {"missing", missing}}).dump(2) + "\n";
}

static std::string ties_json(const xsynapse::agent::Ties& result)
{
    nlohmann::json links = nlohmann::json::array();
    nlohmann::json missing = nlohmann::json::array();

    for (const xsynapse::agent::Tie& tie: result.ties) {
        if (tie.ref.empty()) {
            missing.push_back({{"target", tie.title}, {"from", tie.from}});
            continue;
        }
        links.push_back({{"ref", tie.ref}, {"title", tie.title}, {"way", tie.out ? "out" : "in"}, {"depth", tie.depth},
            {"from", tie.from}});
    }
    return nlohmann::json({{"ref", result.note.id}, {"title", result.note.title}, {"links", links}, {"missing", missing}})
        .dump(2) + "\n";
}

static std::string counts_json(const std::vector<xsynapse::agent::Counts>& counts)
{
    nlohmann::json vaults = nlohmann::json::array();

    for (const xsynapse::agent::Counts& entry: counts) {
        nlohmann::json folders = nlohmann::json::array();
        for (const auto &[folder, count]: entry.folders)
            folders.push_back({{"folder", folder}, {"notes", count}});
        vaults.push_back({{"name", entry.vault}, {"notes", entry.notes}, {"folders", folders}});
    }
    return nlohmann::json({{"vaults", vaults}}).dump(2) + "\n";
}

static std::string listing_json(const xsynapse::agent::Listing& listing)
{
    nlohmann::json notes = nlohmann::json::array();

    for (const xsynapse::agent::Listed& entry: listing.notes) {
        const xsynapse::index::NoteInfo& note = entry.note;
        notes.push_back({{"ref", note.id}, {"title", note.title}, {"vault", entry.vault}, {"folder", note.folder},
            {"sections", note.sections}, {"tags", note.tags}, {"edited", note.edited}, {"editedBy", note.editedBy},
            {"imported", note.imported}, {"autoSummaries", note.automatic}});
    }
    return nlohmann::json({{"notes", notes}, {"more", listing.more}}).dump(2) + "\n";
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
    const std::string refs = xsynapse::cli::joined(context.arguments.targets, 0, ',');
    const xsynapse::agent::Actor actor = xsynapse::cli::actor_of(context);

    if (context.arguments.common.json) context.output << read_json(service.fetch(actor, refs));
    else context.output << service.read(session, actor, refs, context.arguments.again);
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

    const std::string& note = xsynapse::cli::target(context, 0, "note");
    const xsynapse::agent::Actor actor = xsynapse::cli::actor_of(context);

    if (context.arguments.common.json) context.output << ties_json(service.ties(actor, note, context.arguments.depth));
    else context.output << service.links(actor, note, context.arguments.depth);
    return OK;
}

int xsynapse::cli::list_command(xsynapse::cli::Context& context)
{
    xsynapse::agent::Service service = service_of(context);
    const std::string in = context.arguments.targets.empty()
        ? (context.arguments.in.empty() ? context.arguments.vault : context.arguments.in) : context.arguments.targets.front();

    const xsynapse::agent::Actor actor = xsynapse::cli::actor_of(context);

    if (!context.arguments.common.json) context.output << service.list(actor, in);
    else if (in.empty()) context.output << counts_json(service.counts(actor));
    else context.output << listing_json(service.notes(actor, in));
    return OK;
}
