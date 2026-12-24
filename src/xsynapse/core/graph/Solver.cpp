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
##  @file Solver.cpp

File Description:
##  A layout computed on its own thread, for the interfaces of people
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsynapse/core/graph/Solver.hpp"
#include <utility>

void xsynapse::graph::Solver::advance_(const std::uint64_t drawing, const std::size_t steps)
{
    if (drawing != this->_drawing) return; // another graph was asked for meanwhile
    const std::uint64_t change = this->_change;
    for (std::size_t i = 0; i < steps && drawing == this->_drawing && this->_layout.step(); ++i)
        ;

    {
        const std::lock_guard<std::mutex> held(this->_lock);
        this->_frame = xsynapse::graph::Frame{this->_layout.positions(), drawing, change, this->_layout.settled()};
    }
    std::uint64_t mine = drawing;
    (void)this->_advancing.compare_exchange_strong(mine, 0);
}

void xsynapse::graph::Solver::reset(xsynapse::graph::Layout layout)
{
    const std::uint64_t drawing = ++this->_drawing;

    this->_positions = layout.positions();
    this->_pinned.assign(this->_positions.size(), false);
    for (std::size_t i = 0; i < this->_pinned.size(); ++i)
        this->_pinned[i] = layout.pinned(i);
    this->_dimensions = layout.dimensions();
    this->_settled = layout.settled();
    this->_worker.post([this, drawing, layout = std::move(layout)](void) {
        if (drawing == this->_drawing) this->_layout = layout;
    });
}

void xsynapse::graph::Solver::advance(const std::size_t steps)
{
    const std::uint64_t drawing = this->_drawing;

    if (drawing == 0 || this->_advancing.exchange(drawing) == drawing) return;
    this->_worker.post([this, drawing, steps](void) {this->advance_(drawing, steps);});
}

bool xsynapse::graph::Solver::update(void)
{
    std::optional<xsynapse::graph::Frame> frame;

    {
        const std::lock_guard<std::mutex> held(this->_lock);
        frame = std::exchange(this->_frame, std::nullopt);
    }
    if (!frame || frame->drawing != this->_drawing) return false;
    for (std::size_t i = 0; i < this->_positions.size(); ++i)
        if (!this->_pinned[i]) this->_positions[i] = frame->positions[i];
    // Computed before the last pin or reheat: more steps are still to come
    this->_settled = frame->settled && frame->change == this->_change;
    return true;
}

void xsynapse::graph::Solver::pin(const std::size_t node, const xsynapse::graph::Point& at)
{
    const std::uint64_t drawing = this->_drawing;

    this->_positions[node] = at;
    this->_pinned[node] = true;
    ++this->_change;
    this->_worker.post([this, drawing, node, at](void) {
        if (drawing == this->_drawing) this->_layout.pin(node, at);
    });
}

void xsynapse::graph::Solver::unpin(const std::size_t node)
{
    const std::uint64_t drawing = this->_drawing;

    this->_pinned[node] = false;
    ++this->_change;
    this->_worker.post([this, drawing, node](void) {
        if (drawing == this->_drawing) this->_layout.unpin(node);
    });
}

void xsynapse::graph::Solver::reheat(const double heat)
{
    const std::uint64_t drawing = this->_drawing;

    this->_settled = false;
    ++this->_change;
    this->_worker.post([this, drawing, heat](void) {
        if (drawing == this->_drawing) this->_layout.reheat(heat);
    });
}
