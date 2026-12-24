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
##  @file neighbourhood.hpp

File Description:
##  The notes around one: placed for the drawing, listed as a tree
\**************************************************************/

#ifndef NEIGHBOURHOOD_H
    #define NEIGHBOURHOOD_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../../core/graph/Layout.hpp"  // xsynapse::graph::Layout, Point
    #include "../../core/graph/graph.hpp"   // xsynapse::graph::Graph
    #include <x/term/tui/theme/Theme.hpp>   // x::term::Theme
    #include <x/term/grid/Grid.hpp>         // x::term::Grid, Rect
    #include <string_view>                  // std::string_view
    #include <cstddef>                      // std::size_t
    #include <string>                       // std::string
    #include <vector>                       // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::tty { // namespace start

// A line of the tree of neighbours
struct Branch {
    std::size_t node = 0; // of the graph
    std::string text;     // with its connectors
};
struct Neighbourhood {
    xsynapse::graph::Graph graph;
    std::vector<xsynapse::graph::Point> positions; // one by node
    std::vector<xsynapse::tty::Branch> tree;       // the center first, each note once
    double radius = 0;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// Up to `depth` links away, the layout not settled yet. Empty when the note is unknown
_nodiscard xsynapse::tty::Neighbourhood neighbourhood(const xsynapse::index::Indexes& indexes,
    std::string_view vault, std::string_view path, const unsigned depth, const bool unicode);
// Links in braille (dots without unicode), then each note with its title; `selected` stands out
void draw_neighbourhood(x::term::Grid& grid, const x::term::Rect& area, const xsynapse::tty::Neighbourhood& near,
    const std::size_t selected, const x::term::Theme& theme, const bool unicode);

} // namespace end

#endif /* NEIGHBOURHOOD_H */
