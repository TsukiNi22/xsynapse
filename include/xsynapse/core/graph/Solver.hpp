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
##  @file Solver.hpp

File Description:
##  A layout computed on its own thread, for the interfaces of people
\**************************************************************/

#ifndef SOLVER_H
    #define SOLVER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include "Layout.hpp"           // xsynapse::graph::Layout, Point, radius_of
    #include <x/app/job/Worker.hpp> // x::app::Worker
    #include <optional>             // std::optional
    #include <cstddef>              // std::size_t
    #include <cstdint>              // std::uint64_t
    #include <atomic>               // std::atomic
    #include <vector>               // std::vector
    #include <mutex>                // std::mutex

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::graph { // namespace start

// What the other thread computed, for one drawing and one state of its pins
struct Frame {
    std::vector<xsynapse::graph::Point> positions;
    std::uint64_t drawing = 0;
    std::uint64_t change = 0;
    bool settled = false;
};

    //----------------------------------------------------------------//
    /* CLASS */

/*
 * The thread of the interface reads its own copy of the positions, the other one computes the next ones: no call
 * here waits for a step, however big the graph is. A node held stays where the interface put it
*/
class Solver {
    private:
        // Of the thread of the interface
        std::vector<xsynapse::graph::Point> _positions;
        std::vector<bool> _pinned;
        unsigned _dimensions = 2;
        bool _settled = true;
        // Read by both
        std::atomic<std::uint64_t> _drawing = 0;   // number of the graph being drawn
        std::atomic<std::uint64_t> _change = 0;    // of its pins and of its heat
        std::atomic<std::uint64_t> _advancing = 0; // drawing whose steps are under way, 0: none
        std::mutex _lock;                          // of _frame
        std::optional<xsynapse::graph::Frame> _frame;
        // Of the worker
        xsynapse::graph::Layout _layout;
        x::app::Worker _worker; // last: ended before what it reads

        // ---------- Pre-Function -------- //

        void advance_(const std::uint64_t drawing, const std::size_t steps);

    public:

        // ---------- Pre-Function -------- //

        void reset(xsynapse::graph::Layout layout); // another graph, its positions shown at once
        void advance(const std::size_t steps);      // asked for; nothing while some are under way
        bool update(void);                          // takes what was computed; true: the positions moved
        void pin(const std::size_t node, const xsynapse::graph::Point& at);
        void unpin(const std::size_t node);
        void reheat(const double heat = 0.5);

        // ------------ Function ---------- //

        inline void wait(void)                                                             {this->_worker.wait();}; // for the steps asked, not the reading
        _nodiscard inline bool pinned(const std::size_t node) const                        {return this->_pinned[node];};
        _nodiscard inline bool settled(void) const                                         {return this->_settled;};
        _nodiscard inline double radius(void) const                                        {return xsynapse::graph::radius_of(this->_positions);};
        _nodiscard inline unsigned dimensions(void) const                                  {return this->_dimensions;};
        _nodiscard inline const std::vector<xsynapse::graph::Point>& positions(void) const {return this->_positions;};

        // ---------- Constructor --------- //

        Solver() = default;
        Solver(const Solver&) = delete;

        // ----------- Destructor --------- //

        inline ~Solver(void) {++this->_drawing;}; // the steps under way stop

        // ------------ Operator ---------- //

        Solver& operator=(const Solver&) = delete;
};

} // namespace end

#endif /* SOLVER_H */
