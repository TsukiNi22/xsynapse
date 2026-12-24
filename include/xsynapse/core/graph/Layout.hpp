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
##  @file Layout.hpp

File Description:
##  Positions of a graph drawn by forces, in 2D or 3D
\**************************************************************/

#ifndef LAYOUT_H
    #define LAYOUT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard, _hot
    #include "graph.hpp"       // xsynapse::graph::Graph
    #include <cstddef>         // std::size_t
    #include <vector>          // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::graph { // namespace start

struct Point {
    double x = 0;
    double y = 0;
    double z = 0;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// Farthest point from the middle
_nodiscard double radius_of(const std::vector<xsynapse::graph::Point>& positions);

    //----------------------------------------------------------------//
    /* CLASS */

/*
 * Linked notes pull each other, close ones push each other away, all drift to the middle.
 * It cools down and stops: the same graph gives the same drawing
*/
class Layout {
    private:
        std::vector<xsynapse::graph::Point> _positions;
        std::vector<xsynapse::graph::Point> _speeds;
        std::vector<xsynapse::graph::Edge> _edges;
        std::vector<unsigned> _degrees;
        std::vector<bool> _pinned;
        unsigned _dimensions = 2;
        double _heat = 1.0;

        // ---------- Pre-Function -------- //

        _hot void repel_(void); // only between close nodes, found by cells
        _hot void attract_(void);
        void move_(void);

    public:

        // ---------- Pre-Function -------- //

        bool step(void); // false once settled, nothing moves then
        void run(const std::size_t most); // until settled
        void pin(const std::size_t node, const xsynapse::graph::Point& at); // held there

        // ------------ Function ---------- //

        inline void unpin(const std::size_t node)                   {this->_pinned[node] = false;};
        inline void place(const std::size_t node, const xsynapse::graph::Point& at)        {this->_positions[node] = at;};
        inline void reheat(const double heat = 0.5)                 {this->_heat = heat;};
        _nodiscard inline double radius(void) const                 {return xsynapse::graph::radius_of(this->_positions);};
        _nodiscard inline bool pinned(const std::size_t node) const {return this->_pinned[node];};
        _nodiscard inline bool settled(void) const                  {return this->_heat < 0.01;};
        _nodiscard inline unsigned dimensions(void) const           {return this->_dimensions;};
        _nodiscard inline const std::vector<xsynapse::graph::Point>& positions(void) const {return this->_positions;};

        // ---------- Constructor --------- //

        Layout() = default;
        explicit Layout(const xsynapse::graph::Graph& graph, const unsigned dimensions = 2);
};

} // namespace end

#endif /* LAYOUT_H */
