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
##  @file graph_test.cpp

File Description:
##  The graph of the notes, its filters and its drawing by forces
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/agent/Service.hpp"
#include "xsynapse/core/graph/Camera.hpp"
#include "xsynapse/core/graph/Layout.hpp"
#include "xsynapse/core/graph/Solver.hpp"
#include "xsynapse/core/graph/graph.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <string>
#include <cmath>

// a <-> b -> c, and d alone
static void make_notes(xsynapse::test::World& world)
{
    world.note("", "a", "see [[b]]");
    world.note("work", "b", "see [[a]] and [[c]] and [[nothing]]");
    world.note("work/deep", "c", "end");
    world.note("", "d", "alone");
}

static const xsynapse::graph::Node* node_of(const xsynapse::graph::Graph& graph, const std::string& title)
{
    for (const xsynapse::graph::Node& node: graph.nodes)
        if (node.title == title) return &node;
    return nullptr;
}

TEST(Graph, OneEdgeByPairAndNoneToNothing)
{
    xsynapse::test::World world;
    make_notes(world);
    xsynapse::agent::Service service(world.library());
    service.sync();

    const xsynapse::graph::Graph graph = xsynapse::graph::build_graph(service.indexes());

    EXPECT_EQ(graph.nodes.size(), 4U);
    EXPECT_EQ(graph.edges.size(), 2U);
    ASSERT_NE(node_of(graph, "b"), nullptr);
    EXPECT_EQ(node_of(graph, "b")->degree, 2U);
    EXPECT_EQ(node_of(graph, "d")->degree, 0U);
}

TEST(Graph, FolderAndTitleFilters)
{
    xsynapse::test::World world;
    make_notes(world);
    xsynapse::agent::Service service(world.library());
    service.sync();

    xsynapse::graph::View view;
    view.folders = {"work"};
    EXPECT_EQ(xsynapse::graph::build_graph(service.indexes(), view).nodes.size(), 2U);

    view = {};
    view.text = "A";
    EXPECT_EQ(xsynapse::graph::build_graph(service.indexes(), view).nodes.size(), 1U);

    view = {};
    view.vault = "elsewhere";
    EXPECT_TRUE(xsynapse::graph::build_graph(service.indexes(), view).nodes.empty());
}

TEST(Graph, AroundOneNoteByDepth)
{
    xsynapse::test::World world;
    make_notes(world);
    xsynapse::agent::Service service(world.library());
    service.sync();
    const xsynapse::graph::Graph all = xsynapse::graph::build_graph(service.indexes());
    const xsynapse::graph::Node* a = node_of(all, "a");
    ASSERT_NE(a, nullptr);

    xsynapse::graph::View view;
    view.center = xsynapse::graph::key_of(a->vault, a->path);
    EXPECT_EQ(xsynapse::graph::build_graph(service.indexes(), view).nodes.size(), 2U);
    view.depth = 2;
    EXPECT_EQ(xsynapse::graph::build_graph(service.indexes(), view).nodes.size(), 3U);
    view.center = "work/missing.syn";
    EXPECT_TRUE(xsynapse::graph::build_graph(service.indexes(), view).nodes.empty());
}

static xsynapse::graph::Graph chain(const std::size_t length)
{
    xsynapse::graph::Graph graph;

    graph.nodes.resize(length);
    for (std::size_t i = 1; i < length; ++i)
        graph.edges.push_back({i - 1, i});
    return graph;
}

static double distance(const xsynapse::graph::Point& a, const xsynapse::graph::Point& b)
{
    return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z);
}

TEST(Layout, SettlesWithLinkedNodesCloser)
{
    xsynapse::graph::Layout layout(chain(12));

    layout.run(2000);

    ASSERT_TRUE(layout.settled());
    EXPECT_FALSE(layout.step());
    EXPECT_LT(distance(layout.positions()[0], layout.positions()[1]), distance(layout.positions()[0], layout.positions()[11]));
    for (const xsynapse::graph::Point& point: layout.positions()) {
        EXPECT_TRUE(std::isfinite(point.x) && std::isfinite(point.y));
        EXPECT_EQ(point.z, 0.0);
    }
}

TEST(Layout, SameGraphSameDrawingAndPinnedNodesStay)
{
    xsynapse::graph::Layout first(chain(8), 3);
    xsynapse::graph::Layout second(chain(8), 3);

    first.run(50);
    second.run(50);
    EXPECT_EQ(distance(first.positions()[7], second.positions()[7]), 0.0);

    first.reheat();
    first.pin(0, {100, -50, 25});
    first.run(100);
    EXPECT_TRUE(first.pinned(0));
    EXPECT_EQ(distance(first.positions()[0], {100, -50, 25}), 0.0);
    first.unpin(0);
    EXPECT_FALSE(first.pinned(0));
}

TEST(Layout, EmptyAndLonelyGraphs)
{
    xsynapse::graph::Layout none(chain(0));
    xsynapse::graph::Layout one(chain(1));

    none.run(10);
    one.run(2000);
    EXPECT_EQ(none.radius(), 0.0);
    EXPECT_TRUE(std::isfinite(one.radius()));
}

TEST(Camera, FitKeepsEverythingInView)
{
    const xsynapse::graph::Size size{800, 600};
    xsynapse::graph::Camera camera;

    camera.fit(1000, size);
    const xsynapse::graph::Screen edge = camera.project({1000, 0, 0}, size);
    EXPECT_GT(edge.x, 400);
    EXPECT_LT(edge.x, 800);
    EXPECT_DOUBLE_EQ(edge.y, 300);
}

TEST(Camera, ZoomKeepsThePlaceUnderTheCursor)
{
    const xsynapse::graph::Size size{800, 600};
    xsynapse::graph::Camera camera;
    const xsynapse::graph::Point point{50, 20, 0};
    const xsynapse::graph::Screen before = camera.project(point, size);

    camera.zoomAt(2, before.x, before.y, size);
    const xsynapse::graph::Screen after = camera.project(point, size);

    EXPECT_NEAR(after.x, before.x, 1e-9);
    EXPECT_NEAR(after.y, before.y, 1e-9);
    EXPECT_GT(after.scale, before.scale);
}

TEST(Camera, DragFollowsTheCursorEvenTurned)
{
    const xsynapse::graph::Size size{800, 600};
    xsynapse::graph::Camera camera;
    const xsynapse::graph::Point point{80, -40, 30};

    camera.turn(0.7, 0.4);
    const xsynapse::graph::Screen before = camera.project(point, size);
    const xsynapse::graph::Screen after = camera.project(camera.drag(point, 12, -9), size);

    EXPECT_NEAR(after.x - before.x, 12, 1e-6);
    EXPECT_NEAR(after.y - before.y, -9, 1e-6);
}

TEST(Solver, SettlesOnItsOwnThread)
{
    xsynapse::graph::Solver solver;

    solver.reset(xsynapse::graph::Layout(chain(12)));
    ASSERT_EQ(solver.positions().size(), 12U);
    EXPECT_FALSE(solver.settled());
    solver.advance(2000);
    solver.wait();
    EXPECT_TRUE(solver.update());
    EXPECT_TRUE(solver.settled());
    EXPECT_FALSE(solver.update());
}

TEST(Solver, APinnedNodeStaysWhereItWasPut)
{
    xsynapse::graph::Solver solver;

    solver.reset(xsynapse::graph::Layout(chain(6)));
    solver.pin(0, {5.0, 6.0, 0.0});
    solver.advance(50);
    solver.wait();
    EXPECT_TRUE(solver.update());
    EXPECT_TRUE(solver.pinned(0));
    EXPECT_EQ(solver.positions()[0].x, 5.0);
    EXPECT_EQ(solver.positions()[0].y, 6.0);
}

TEST(Solver, NotSettledByStepsComputedBeforeAReheat)
{
    xsynapse::graph::Solver solver;

    solver.reset(xsynapse::graph::Layout(chain(6)));
    solver.advance(2000);
    solver.wait();
    solver.reheat();
    EXPECT_TRUE(solver.update());
    EXPECT_FALSE(solver.settled());
}

TEST(Solver, NothingOfAnotherDrawingIsTaken)
{
    xsynapse::graph::Solver solver;

    solver.reset(xsynapse::graph::Layout(chain(8)));
    solver.advance(100);
    solver.reset(xsynapse::graph::Layout(chain(3)));
    solver.wait();
    EXPECT_FALSE(solver.update());
    EXPECT_EQ(solver.positions().size(), 3U);
}
