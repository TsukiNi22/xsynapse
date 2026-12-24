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
##  @file Layout.cpp

File Description:
##  Positions of a graph drawn by forces, in 2D or 3D
\**************************************************************/

#include "xsynapse/core/graph/Layout.hpp"
#include <unordered_map>
#include <algorithm>
#include <numbers>
#include <cstdint>
#include <cmath>

static constexpr double LENGTH = 60.0;    // of a link at rest
static constexpr double REACH = 240.0;    // farther nodes do not push each other
static constexpr double PUSH = 2400.0;
static constexpr double PULL = 0.06;
static constexpr double GRAVITY = 0.012;
static constexpr double FRICTION = 0.6;   // part of the speed kept
static constexpr double COOLING = 0.985;

static std::uint64_t cell_of(const std::int64_t x, const std::int64_t y, const std::int64_t z)
{
    constexpr std::uint64_t MASK = 0x1FFFFF;

    return ((static_cast<std::uint64_t>(x) & MASK) << 42) | ((static_cast<std::uint64_t>(y) & MASK) << 21)
        | (static_cast<std::uint64_t>(z) & MASK);
}

xsynapse::graph::Layout::Layout(const xsynapse::graph::Graph& graph, const unsigned dimensions)
: _positions(graph.nodes.size()), _speeds(graph.nodes.size()), _edges{graph.edges}, _degrees(graph.nodes.size(), 0),
    _pinned(graph.nodes.size(), false), _dimensions{dimensions == 3 ? 3U : 2U}
{
    // Spread on a spiral: no two nodes start at the same place
    const double turn = std::numbers::pi * (3.0 - std::sqrt(5.0));

    for (std::size_t i = 0; i < this->_positions.size(); ++i) {
        const double distance = LENGTH * 0.6 * std::sqrt(static_cast<double>(i) + 0.5);
        const double angle = turn * static_cast<double>(i);
        this->_positions[i] = {distance * std::cos(angle), distance * std::sin(angle), 0};
        if (this->_dimensions == 3) this->_positions[i].z = LENGTH * std::sin(angle * 0.5) * std::cbrt(static_cast<double>(i));
    }
    for (const xsynapse::graph::Edge& edge: this->_edges) {
        ++this->_degrees[edge.from];
        ++this->_degrees[edge.to];
    }
}

void xsynapse::graph::Layout::repel_(void)
{
    std::unordered_map<std::uint64_t, std::vector<std::size_t>> cells;
    const int depth = this->_dimensions == 3 ? 1 : 0;

    cells.reserve(this->_positions.size());
    for (std::size_t i = 0; i < this->_positions.size(); ++i) {
        const xsynapse::graph::Point& p = this->_positions[i];
        cells[cell_of(std::llround(p.x / REACH), std::llround(p.y / REACH), std::llround(p.z / REACH))].push_back(i);
    }
    for (std::size_t i = 0; i < this->_positions.size(); ++i) {
        const xsynapse::graph::Point& p = this->_positions[i];
        xsynapse::graph::Point& speed = this->_speeds[i];
        const std::int64_t x = std::llround(p.x / REACH);
        const std::int64_t y = std::llround(p.y / REACH);
        const std::int64_t z = std::llround(p.z / REACH);
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dz = -depth; dz <= depth; ++dz) {
                    const auto it = cells.find(cell_of(x + dx, y + dy, z + dz));
                    if (it == cells.end()) continue;
                    for (const std::size_t other: it->second) {
                        if (other == i) continue;
                        const xsynapse::graph::Point& q = this->_positions[other];
                        const double ex = p.x - q.x;
                        const double ey = p.y - q.y;
                        const double ez = p.z - q.z;
                        const double square = ex * ex + ey * ey + ez * ez;
                        if (square > REACH * REACH) continue;
                        // Never divided by nearly nothing
                        const double force = PUSH / std::max(square, 25.0) * this->_heat;
                        speed.x += ex * force / 10.0;
                        speed.y += ey * force / 10.0;
                        speed.z += ez * force / 10.0;
                    }
                }
            }
        }
    }
}

void xsynapse::graph::Layout::attract_(void)
{
    for (const xsynapse::graph::Edge& edge: this->_edges) {
        const xsynapse::graph::Point& a = this->_positions[edge.from];
        const xsynapse::graph::Point& b = this->_positions[edge.to];
        const double ex = b.x - a.x;
        const double ey = b.y - a.y;
        const double ez = b.z - a.z;
        const double distance = std::max(std::sqrt(ex * ex + ey * ey + ez * ez), 1.0);
        // A node of many links is not torn apart by them
        const double share = static_cast<double>(std::max(1U, std::min(this->_degrees[edge.from], this->_degrees[edge.to])));
        const double force = (distance - LENGTH) / distance * PULL * this->_heat / std::sqrt(share) * 2.0;

        this->_speeds[edge.from].x += ex * force;
        this->_speeds[edge.from].y += ey * force;
        this->_speeds[edge.from].z += ez * force;
        this->_speeds[edge.to].x -= ex * force;
        this->_speeds[edge.to].y -= ey * force;
        this->_speeds[edge.to].z -= ez * force;
    }
}

void xsynapse::graph::Layout::move_(void)
{
    const double most = LENGTH * this->_heat; // by step

    for (std::size_t i = 0; i < this->_positions.size(); ++i) {
        xsynapse::graph::Point& p = this->_positions[i];
        xsynapse::graph::Point& speed = this->_speeds[i];
        if (this->_pinned[i]) {
            speed = {};
            continue;
        }
        speed.x = (speed.x - p.x * GRAVITY * this->_heat) * FRICTION;
        speed.y = (speed.y - p.y * GRAVITY * this->_heat) * FRICTION;
        speed.z = (speed.z - p.z * GRAVITY * this->_heat) * FRICTION;
        const double length = std::sqrt(speed.x * speed.x + speed.y * speed.y + speed.z * speed.z);
        const double scale = length > most ? most / length : 1.0;
        p.x += speed.x * scale;
        p.y += speed.y * scale;
        if (this->_dimensions == 3) p.z += speed.z * scale;
    }
}

bool xsynapse::graph::Layout::step(void)
{
    if (this->settled()) return false;
    this->repel_();
    this->attract_();
    this->move_();
    this->_heat *= COOLING;
    return true;
}

void xsynapse::graph::Layout::run(const std::size_t most)
{
    for (std::size_t i = 0; i < most && this->step(); ++i);
}

void xsynapse::graph::Layout::pin(const std::size_t node, const xsynapse::graph::Point& at)
{
    this->_positions[node] = at;
    this->_speeds[node] = {};
    this->_pinned[node] = true;
}

double xsynapse::graph::radius_of(const std::vector<xsynapse::graph::Point>& positions)
{
    double farthest = 0;

    for (const xsynapse::graph::Point& p: positions)
        farthest = std::max(farthest, std::sqrt(p.x * p.x + p.y * p.y + p.z * p.z));
    return farthest;
}
