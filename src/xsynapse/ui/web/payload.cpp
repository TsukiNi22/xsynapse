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
##  @file payload.cpp

File Description:
##  Notes, hits and graph as the JSON of the page
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/edit/operations.hpp"
#include "xsynapse/core/browse/preview.hpp"
#include "xsynapse/core/browse/browse.hpp"
#include "xsynapse/core/graph/Layout.hpp"
#include "xsynapse/ui/web/payload.hpp"
#include <functional>
#include <optional>
#include <vector>
#include <map>

static constexpr std::size_t LAYOUT_STEPS = 300; // the loop of the server waits for them

static bool readable(const xsynapse::agent::Actor& actor, std::string_view vault, std::string_view path)
{
    return xsynapse::access::allows(actor.grant, xsynapse::access::Level::Read, vault, xsynapse::agent::folder_of(path));
}

// nullopt: nothing in it may be seen
static std::optional<x::app::Value> folder_value(const xsynapse::browse::Folder& folder, const xsynapse::agent::Actor& actor,
    std::map<std::string, std::size_t>& tags)
{
    const bool open = xsynapse::access::allows(actor.grant, xsynapse::access::Level::Read, folder.vault, folder.path);
    x::app::Value folders = x::app::Value::array();
    x::app::Value notes = x::app::Value::array();

    for (const xsynapse::browse::Folder& child: folder.folders) {
        const std::optional<x::app::Value> value = folder_value(child, actor, tags);
        if (value) folders.push_back(*value);
    }
    if (open) {
        for (const xsynapse::index::NoteInfo& note: folder.notes) {
            notes.push_back({{"path", note.path}, {"title", note.title}});
            for (const std::string& tag: note.tags)
                ++tags[tag];
        }
    }
    if (!open && folders.empty()) return std::nullopt;
    return x::app::Value{{"name", folder.name}, {"vault", folder.vault}, {"path", folder.path},
        {"folders", folders}, {"notes", notes}};
}

x::app::Value xsynapse::web::tree_value(const xsynapse::index::Indexes& indexes, const xsynapse::agent::Actor& actor)
{
    std::map<std::string, std::size_t> counts;
    x::app::Value vaults = x::app::Value::array();
    x::app::Value tags = x::app::Value::array();

    for (const xsynapse::browse::Folder& folder: xsynapse::browse::tree_of(indexes)) {
        if (!xsynapse::access::covers_vault(actor.grant, folder.vault)) continue;
        const std::optional<x::app::Value> value = folder_value(folder, actor, counts);
        if (value) vaults.push_back(*value);
    }
    for (const auto &[tag, count]: counts)
        tags.push_back({{"tag", tag}, {"notes", count}});
    return {{"vaults", vaults}, {"tags", tags}};
}

static x::app::Value neighbours_value(const std::vector<xsynapse::browse::Neighbour>& neighbours,
    const xsynapse::agent::Actor& actor, std::string_view vault)
{
    x::app::Value values = x::app::Value::array();

    for (const xsynapse::browse::Neighbour& neighbour: neighbours) {
        if (!neighbour.path.empty() && !readable(actor, vault, neighbour.path)) continue;
        values.push_back({{"path", neighbour.path}, {"title", neighbour.title},
            {"anchor", neighbour.anchor}, {"section", neighbour.section}});
    }
    return values;
}

x::app::Value xsynapse::web::note_value(const xsynapse::index::Index& index, std::string_view path,
    const xsynapse::agent::Actor& actor)
{
    const std::string vault = index.vault().name();
    const std::string folder = xsynapse::agent::folder_of(path);
    const xsynapse::note::Note note = index.vault().load(path);
    const xsynapse::browse::Around around = xsynapse::browse::around(index, path);
    const bool edit = xsynapse::access::allows(actor.grant, xsynapse::access::Level::Edit, vault, folder);
    const std::optional<xsynapse::index::NoteInfo> info = index.note(path);
    x::app::Value value = {
        {"vault", vault},
        {"path", std::string(path)},
        {"folder", folder},
        {"id", note.id},
        {"title", note.title},
        {"tags", info ? info->tags : note.tags},
        {"edited", info ? info->edited : ""},
        {"editedBy", info ? info->editedBy : ""},
        {"preview", xsynapse::browse::preview_markdown(note)},
        {"brief", xsynapse::browse::preview_markdown(note, true)},
        {"canEdit", edit},
        {"canManage", xsynapse::access::allows(actor.grant, xsynapse::access::Level::Admin, vault, folder)},
        {"links", neighbours_value(around.links, actor, vault)},
        {"backlinks", neighbours_value(around.backlinks, actor, vault)},
    };

    if (edit) value["source"] = xsynapse::edit::note_source(index, path);
    return value;
}

x::app::Value xsynapse::web::hits_value(const xsynapse::search::Results& results)
{
    x::app::Value hits = x::app::Value::array();

    for (const xsynapse::search::Hit& hit: results.hits)
        hits.push_back({{"vault", hit.vault}, {"path", hit.path}, {"title", hit.title},
            {"number", hit.number}, {"section", hit.section}, {"summary", hit.summary}});
    return {{"hits", hits}, {"used", results.used}, {"warnings", results.warnings}};
}

x::app::Value xsynapse::web::graph_value(const xsynapse::index::Indexes& indexes, const xsynapse::graph::View& view,
    const xsynapse::agent::Actor& actor, const unsigned dimensions)
{
    const xsynapse::graph::Graph all = xsynapse::graph::build_graph(indexes, view);
    std::vector<std::size_t> moved(all.nodes.size(), all.nodes.size()); // <old, new>, the size: hidden
    xsynapse::graph::Graph graph;

    for (std::size_t i = 0; i < all.nodes.size(); ++i) {
        if (!readable(actor, all.nodes[i].vault, all.nodes[i].path)) continue;
        moved[i] = graph.nodes.size();
        graph.nodes.push_back(all.nodes[i]);
        graph.nodes.back().degree = 0;
    }
    for (const xsynapse::graph::Edge& edge: all.edges) {
        if (moved[edge.from] == all.nodes.size() || moved[edge.to] == all.nodes.size()) continue;
        graph.edges.push_back({moved[edge.from], moved[edge.to]});
        ++graph.nodes[moved[edge.from]].degree;
        ++graph.nodes[moved[edge.to]].degree;
    }

    xsynapse::graph::Layout layout(graph, dimensions);
    layout.run(LAYOUT_STEPS);

    x::app::Value nodes = x::app::Value::array();
    x::app::Value edges = x::app::Value::array();
    for (std::size_t i = 0; i < graph.nodes.size(); ++i) {
        const xsynapse::graph::Node& node = graph.nodes[i];
        const xsynapse::graph::Point& at = layout.positions()[i];
        nodes.push_back({{"vault", node.vault}, {"path", node.path}, {"title", node.title},
            {"folder", node.folder}, {"degree", node.degree}, {"x", at.x}, {"y", at.y}, {"z", at.z}});
    }
    for (const xsynapse::graph::Edge& edge: graph.edges)
        edges.push_back({edge.from, edge.to});
    return {{"nodes", nodes}, {"edges", edges}, {"dimensions", dimensions}};
}
