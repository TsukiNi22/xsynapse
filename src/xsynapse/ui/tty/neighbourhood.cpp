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
##  @file neighbourhood.cpp

File Description:
##  The graph around a note in a terminal: a braille drawing and a tree
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/ui/tty/neighbourhood.hpp"
#include "xsynapse/ui/tty/Braille.hpp"
#include <x/term/text/layout.hpp>
#include <algorithm>
#include <utility>
#include <cmath>

static constexpr int LABEL = 24;           // cells of a title beside its node
static constexpr int SHORTEST = 6;         // cells under which a cut name says nothing

// Place of a cell of the area in a list of all of them
static std::size_t cell(const x::term::Rect& area, const int x, const int y)
{
    return static_cast<std::size_t>((y - area.y) * area.w + (x - area.x));
}

static void add_branch(xsynapse::tty::Neighbourhood& near, const std::vector<std::vector<std::size_t>>& around,
    std::vector<unsigned>& level, const std::size_t node, const std::string& indent, const bool unicode)
{
    std::vector<std::size_t> children;

    // Only one step farther: each note is listed under the closest one
    for (const std::size_t other: around[node])
        if (level[other] == level[node] + 1) children.push_back(other);
    for (const std::size_t child: children)
        level[child] = 0;
    for (std::size_t i = 0; i < children.size(); ++i) {
        const bool last = i + 1 == children.size();
        std::string connector = unicode ? "├─ " : "|- ";
        if (last) connector = unicode ? "└─ " : "`- ";
        near.tree.push_back({children[i], indent + connector + near.graph.nodes[children[i]].title});

        std::string below = indent + (unicode ? "│  " : "|  ");
        if (last) below = indent + "   ";
        level[children[i]] = level[node] + 1;
        add_branch(near, around, level, children[i], below, unicode);
        level[children[i]] = 0;
    }
}

// Links from `center` of every node
static std::vector<unsigned> levels(const std::vector<std::vector<std::size_t>>& around, const std::size_t center)
{
    std::vector<unsigned> level(around.size(), 0);
    std::vector<std::size_t> queue{center};

    level[center] = 1; // 0 is for a note not reached or already listed
    for (std::size_t i = 0; i < queue.size(); ++i) {
        for (const std::size_t other: around[queue[i]]) {
            if (level[other] != 0) continue;
            level[other] = level[queue[i]] + 1;
            queue.push_back(other);
        }
    }
    return level;
}

xsynapse::tty::Neighbourhood xsynapse::tty::neighbourhood(const xsynapse::index::Indexes& indexes,
    std::string_view vault, std::string_view path, const unsigned depth, const bool unicode)
{
    xsynapse::tty::Neighbourhood near;
    xsynapse::graph::View view;

    view.center = xsynapse::graph::key_of(vault, path);
    view.depth = depth;
    near.graph = xsynapse::graph::build_graph(indexes, view);
    const auto it = std::find_if(near.graph.nodes.begin(), near.graph.nodes.end(),
        [&vault, &path](const xsynapse::graph::Node& node) {return node.vault == vault && node.path == path;});
    if (it == near.graph.nodes.end()) return {};

    // Where the layout starts: settling it is left to the caller, off the thread that draws
    const xsynapse::graph::Layout layout(near.graph, 2);
    near.positions = layout.positions();
    near.radius = layout.radius();

    const std::size_t center = static_cast<std::size_t>(it - near.graph.nodes.begin());
    const std::vector<std::vector<std::size_t>> around = xsynapse::graph::neighbours(near.graph);
    std::vector<unsigned> level = levels(around, center);

    near.tree.push_back({center, it->title});
    add_branch(near, around, level, center, "", unicode);
    return near;
}

void xsynapse::tty::draw_neighbourhood(x::term::Grid& grid, const x::term::Rect& area,
    const xsynapse::tty::Neighbourhood& near, const std::size_t selected, const x::term::Theme& theme, const bool unicode)
{
    if (area.empty() || near.positions.empty()) return;
    xsynapse::tty::Braille canvas(area.w, area.h);
    // Dots are about square: one scale for both directions
    const double reach = near.radius > 0 ? near.radius : 1.0;
    const double scale = std::min(canvas.width() - 4, canvas.height() - 4) / (2.0 * reach);
    std::vector<x::term::Point> dots;

    for (const xsynapse::graph::Point& point: near.positions)
        dots.push_back({canvas.width() / 2 + static_cast<int>(std::lround(point.x * scale)),
            canvas.height() / 2 + static_cast<int>(std::lround(point.y * scale))});
    for (const xsynapse::graph::Edge& edge: near.graph.edges)
        canvas.line(dots[edge.from].x, dots[edge.from].y, dots[edge.to].x, dots[edge.to].y);

    const x::term::Style links = theme.style(x::term::Tone::Muted);
    for (int row = 0; row < canvas.rows(); ++row) {
        for (int col = 0; col < canvas.cols(); ++col) {
            const char32_t dot = canvas.at(col, row);
            if (dot != U' ') grid.put(area.x + col, area.y + row, unicode ? dot : U'.', links);
        }
    }

    // Every node first, then the names where no node and no other name is
    std::vector<bool> taken(static_cast<std::size_t>(area.w) * static_cast<std::size_t>(area.h), false);
    std::vector<std::pair<int, int>> cells;
    std::vector<std::size_t> order;

    for (std::size_t i = 0; i < dots.size(); ++i) {
        const int x = area.x + std::clamp(dots[i].x / 2, 0, area.w - 1);
        const int y = area.y + std::clamp(dots[i].y / 4, 0, area.h - 1);
        cells.emplace_back(x, y);
        order.push_back(i);
        grid.put(x, y, unicode ? U'●' : U'o', theme.style(x::term::Tone::Accent));
        taken[cell(area, x, y)] = true;
    }
    // The selected one, then the most linked: who is named when there is no place for all
    std::ranges::stable_sort(order, [&near, selected](const std::size_t a, const std::size_t b) {
        return std::pair(a == selected, near.graph.nodes[a].degree) > std::pair(b == selected, near.graph.nodes[b].degree);
    });
    for (const std::size_t i: order) {
        const bool chosen = i == selected;
        const auto [x, y] = cells[i];
        const int most = std::min(LABEL, area.x + area.w - x - 2);
        int room = 0;

        // The selected name is always whole: it may cover a node
        while (room < most && (chosen || !taken[cell(area, x + 2 + room, y)]))
            ++room;
        if (room < std::min(most, SHORTEST) || room < 2) continue;
        const std::string title = x::term::fit_text(near.graph.nodes[i].title, room);
        const x::term::Style style = theme.style(chosen ? x::term::Tone::Accent : x::term::Tone::Normal);
        const int end = grid.text(x + 2, y, title, chosen ? style.with(x::term::Attribute::Bold) : style);

        // One free cell before the next name
        for (int col = x + 1; col < std::min(end + 1, area.x + area.w); ++col)
            taken[cell(area, col, y)] = true;
    }
}
