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
##  @file graph.hpp

File Description:
##  The notes and their links as a graph, filtered for a view
\**************************************************************/

#ifndef GRAPH_H
    #define GRAPH_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>    // _nodiscard
    #include "../index/Index.hpp" // xsynapse::index::Indexes
    #include <string_view>        // std::string_view
    #include <cstddef>            // std::size_t
    #include <string>             // std::string
    #include <vector>             // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::graph { // namespace start

struct Node {
    std::string vault;
    std::string path; // in the vault
    std::string title;
    std::string folder;
    std::vector<std::string> tags;
    unsigned degree = 0; // links shown
};

struct Edge {
    std::size_t from = 0; // of nodes
    std::size_t to = 0;
};

struct Graph {
    std::vector<xsynapse::graph::Node> nodes;
    std::vector<xsynapse::graph::Edge> edges; // one by pair of notes
};

struct View {
    std::string vault;                // "": all
    std::vector<std::string> folders; // with their sub folders, empty: all
    std::vector<std::string> tags;    // every one asked
    std::string text;                 // part of a title, case ignored
    std::string center;               // key_of a note: only what is around it
    unsigned depth = 1;               // links from the center
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

_nodiscard inline std::string key_of(std::string_view vault, std::string_view path) {return std::string(vault) + "/" + std::string(path);};
_nodiscard xsynapse::graph::Graph build_graph(const xsynapse::index::Indexes& indexes, const xsynapse::graph::View& view = {});
// For each node, the ones it is linked to
_nodiscard std::vector<std::vector<std::size_t>> neighbours(const xsynapse::graph::Graph& graph);

} // namespace end

#endif /* GRAPH_H */
