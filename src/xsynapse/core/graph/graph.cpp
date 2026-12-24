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
##  @file graph.cpp

File Description:
##  The notes and their links as a graph, filtered for a view
\**************************************************************/

#include "xsynapse/core/graph/graph.hpp"
#include <functional>
#include <algorithm>
#include <utility>
#include <cctype>
#include <memory>
#include <map>
#include <set>

static std::string folded(std::string_view text)
{
    std::string result(text);

    for (char& c: result)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return result;
}

// The notes of the view before the center, with every link between them
static xsynapse::graph::Graph gather(const xsynapse::index::Indexes& indexes, const xsynapse::graph::View& view)
{
    const xsynapse::index::Filter filter{view.folders, view.tags};
    const std::string wanted = folded(view.text);
    xsynapse::graph::Graph graph;
    std::map<std::string, std::size_t, std::less<>> places; // key_of -> node
    std::set<std::pair<std::size_t, std::size_t>> pairs;

    for (const std::unique_ptr<xsynapse::index::Index>& index: indexes) {
        const std::string& vault = index->vault().name();
        if (!view.vault.empty() && vault != view.vault) continue;
        for (const xsynapse::index::NoteInfo& note: index->notes(filter)) {
            if (!wanted.empty() && folded(note.title).find(wanted) == std::string::npos) continue;
            places.emplace(xsynapse::graph::key_of(vault, note.path), graph.nodes.size());
            graph.nodes.push_back({vault, note.path, note.title, note.folder, note.tags, 0});
        }
        for (const xsynapse::index::Link& link: index->links()) {
            const auto from = places.find(xsynapse::graph::key_of(vault, link.source));
            const auto to = places.find(xsynapse::graph::key_of(vault, link.path));
            if (from == places.end() || to == places.end() || from->second == to->second) continue;
            // Linked both ways or several times: one line
            if (!pairs.insert(std::minmax(from->second, to->second)).second) continue;
            graph.edges.push_back({from->second, to->second});
        }
    }
    return graph;
}

std::vector<std::vector<std::size_t>> xsynapse::graph::neighbours(const xsynapse::graph::Graph& graph)
{
    std::vector<std::vector<std::size_t>> linked(graph.nodes.size());

    for (const xsynapse::graph::Edge& edge: graph.edges) {
        linked[edge.from].push_back(edge.to);
        linked[edge.to].push_back(edge.from);
    }
    return linked;
}

// The nodes less than `depth` links from the center, the others dropped
static xsynapse::graph::Graph around(const xsynapse::graph::Graph& graph, const std::size_t center, const unsigned depth)
{
    const std::vector<std::vector<std::size_t>> linked = xsynapse::graph::neighbours(graph);
    std::vector<std::size_t> front = {center};
    std::vector<std::size_t> kept = {center};
    std::vector<std::size_t> place(graph.nodes.size(), graph.nodes.size()); // new position
    xsynapse::graph::Graph result;

    place[center] = 0;
    for (unsigned level = 0; level < depth && !front.empty(); ++level) {
        std::vector<std::size_t> next;
        for (const std::size_t node: front) {
            for (const std::size_t other: linked[node]) {
                if (place[other] != graph.nodes.size()) continue;
                place[other] = kept.size();
                kept.push_back(other);
                next.push_back(other);
            }
        }
        front = std::move(next);
    }
    for (const std::size_t node: kept)
        result.nodes.push_back(graph.nodes[node]);
    for (const xsynapse::graph::Edge& edge: graph.edges)
        if (place[edge.from] != graph.nodes.size() && place[edge.to] != graph.nodes.size())
            result.edges.push_back({place[edge.from], place[edge.to]});
    return result;
}

xsynapse::graph::Graph xsynapse::graph::build_graph(const xsynapse::index::Indexes& indexes, const xsynapse::graph::View& view)
{
    xsynapse::graph::Graph graph = gather(indexes, view);

    if (!view.center.empty()) {
        const auto it = std::ranges::find_if(graph.nodes, [&](const xsynapse::graph::Node& node) {
            return xsynapse::graph::key_of(node.vault, node.path) == view.center;
        });
        // A center filtered out: nothing is around it
        if (it == graph.nodes.end()) return {};
        graph = around(graph, static_cast<std::size_t>(it - graph.nodes.begin()), view.depth);
    }
    for (const xsynapse::graph::Edge& edge: graph.edges) {
        ++graph.nodes[edge.from].degree;
        ++graph.nodes[edge.to].degree;
    }
    return graph;
}
