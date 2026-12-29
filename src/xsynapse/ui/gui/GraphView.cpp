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
##  @file GraphView.cpp

File Description:
##  The graph painted, moved with the mouse and the keyboard
\**************************************************************/

#include "xsynapse/ui/gui/GraphView.hpp"
#include <x/ui/theme/Theme.hpp>
#include <QFontMetricsF>
#include <QMouseEvent>
#include <QWheelEvent>
#include <functional>
#include <QKeyEvent>
#include <algorithm>
#include <QPainter>
#include <string>
#include <tuple>
#include <cmath>
#include <map>

static constexpr double PAN_STEP = 40.0;  // by arrow
static constexpr double TURN_STEP = 0.12; // radians by arrow
static constexpr double CLICK_SLACK = 4.0; // pixels before it is a drag

// The same folder has the same colour, the root the accent
static QColor folder_color(const xsynapse::graph::Node& node)
{
    unsigned hash = 2166136261U;

    if (node.folder.empty()) return x::ui::Theme::color(x::design::Color::Accent);
    for (const char c: node.vault + "/" + node.folder)
        hash = (hash ^ static_cast<unsigned char>(c)) * 16777619U;
    const bool dark = x::ui::Theme::scheme() == x::design::Scheme::Dark;
    return QColor::fromHsv(static_cast<int>(hash % 360U), 130, dark ? 220 : 165);
}

xsynapse::gui::GraphView::GraphView(QWidget* parent): QWidget(parent)
{
    this->setFocusPolicy(Qt::StrongFocus);
    this->setMouseTracking(true);
    this->setMinimumSize(200, 160);
    this->_timer.setInterval(16);
    QObject::connect(&this->_timer, &QTimer::timeout, this, [this]() {this->tick_();});
    x::ui::Theme::onChange(this, [this]() {this->update();});
}

void xsynapse::gui::GraphView::setGraph(xsynapse::graph::Graph graph)
{
    std::map<std::string, std::size_t> before;
    const std::string selected = this->_selected == NONE ? std::string()
        : xsynapse::graph::key_of(this->_graph.nodes[this->_selected].vault, this->_graph.nodes[this->_selected].path);

    for (std::size_t i = 0; i < this->_graph.nodes.size(); ++i)
        before.emplace(xsynapse::graph::key_of(this->_graph.nodes[i].vault, this->_graph.nodes[i].path), i);
    xsynapse::graph::Layout layout(graph, this->_solver.dimensions());
    std::size_t known = 0;
    for (std::size_t i = 0; i < graph.nodes.size(); ++i) {
        const auto it = before.find(xsynapse::graph::key_of(graph.nodes[i].vault, graph.nodes[i].path));
        if (it == before.end()) continue;
        ++known;
        if (this->_solver.pinned(it->second)) layout.pin(i, this->_solver.positions()[it->second]);
        else layout.place(i, this->_solver.positions()[it->second]);
    }
    // Mostly the same notes: only settle again
    const bool same = !graph.nodes.empty() && known * 2 > graph.nodes.size();
    if (same) layout.reheat(0.15);
    this->_graph = std::move(graph);
    this->_neighbours = xsynapse::graph::neighbours(this->_graph);
    this->_solver.reset(std::move(layout));
    this->_hovered = NONE;
    this->_held = NONE;
    this->_selected = NONE;
    this->select(selected);
    if (!same) this->fit();
    this->animate_();
}

void xsynapse::gui::GraphView::setDimensions(const unsigned dimensions)
{
    if (dimensions == this->_solver.dimensions()) return;
    this->_solver.reset(xsynapse::graph::Layout(this->_graph, dimensions));
    this->_camera.flatten();
    if (dimensions == 3) this->_camera.turn(0.5, -0.35);
    this->fit();
    this->animate_();
}

void xsynapse::gui::GraphView::fit(void)
{
    // A first approximation at once, the rest follows while it settles
    this->_fitting = !this->_solver.settled();
    this->_camera.fit(this->_solver.radius(), this->size_());
    this->update();
}

void xsynapse::gui::GraphView::select(const std::string& key)
{
    for (std::size_t i = 0; i < this->_graph.nodes.size(); ++i) {
        if (xsynapse::graph::key_of(this->_graph.nodes[i].vault, this->_graph.nodes[i].path) != key) continue;
        this->select_(i);
        return;
    }
    this->select_(NONE);
}

void xsynapse::gui::GraphView::select_(const std::size_t node)
{
    this->_selected = node;
    this->setAccessibleDescription(node == NONE ? QString() : QString::fromStdString(this->_graph.nodes[node].title));
    this->update();
}

xsynapse::graph::Size xsynapse::gui::GraphView::size_(void) const
{
    return {static_cast<double>(this->width()), static_cast<double>(this->height())};
}

std::size_t xsynapse::gui::GraphView::nodeAt_(const QPointF& at) const
{
    std::size_t found = NONE;
    double depth = 0;

    for (std::size_t i = 0; i < this->_graph.nodes.size(); ++i) {
        const xsynapse::graph::Screen place = this->_camera.project(this->_solver.positions()[i], this->size_());
        const double reach = std::max(this->radiusOf_(i) * place.scale, 6.0) + 2.0;
        if (std::hypot(at.x() - place.x, at.y() - place.y) > reach || (found != NONE && place.depth < depth)) continue;
        found = i;
        depth = place.depth;
    }
    return found;
}

void xsynapse::gui::GraphView::animate_(void)
{
    if (!this->_solver.settled() && !this->_timer.isActive()) this->_timer.start();
    this->update();
}

// Never waits: shows what the solver has computed and asks for two more steps
void xsynapse::gui::GraphView::tick_(void)
{
    const bool moved = this->_solver.update();

    if (moved && this->_fitting) this->_camera.fit(this->_solver.radius(), this->size_());
    if (this->_solver.settled()) {
        this->_timer.stop();
        this->_fitting = false;
    } else this->_solver.advance(2);
    if (moved) this->update();
}

void xsynapse::gui::GraphView::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    std::vector<xsynapse::graph::Screen> places;

    painter.fillRect(this->rect(), x::ui::Theme::color(x::design::Color::Stage));
    painter.setRenderHint(QPainter::Antialiasing, this->_graph.nodes.size() < 1500);
    places.reserve(this->_graph.nodes.size());
    for (const xsynapse::graph::Point& point: this->_solver.positions())
        places.push_back(this->_camera.project(point, this->size_()));
    this->paintEdges_(painter, places);
    this->paintNodes_(painter, places);
    if (this->hasFocus()) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(x::ui::Theme::color(x::design::Color::Accent));
        painter.drawRect(this->rect().adjusted(0, 0, -1, -1));
    }
}

void xsynapse::gui::GraphView::paintEdges_(QPainter& painter, const std::vector<xsynapse::graph::Screen>& places) const
{
    const std::size_t focus = this->_hovered != NONE ? this->_hovered : this->_selected;
    QColor line = x::ui::Theme::color(x::design::Color::Muted);
    const QColor lit = x::ui::Theme::color(x::design::Color::Accent);

    // The other links step back when one note is looked at
    line.setAlpha(focus == NONE ? 90 : 35);
    for (const xsynapse::graph::Edge& edge: this->_graph.edges) {
        const bool near = edge.from == focus || edge.to == focus;
        painter.setPen(QPen(near ? lit : line, near ? 1.6 : 1.0));
        painter.drawLine(QPointF(places[edge.from].x, places[edge.from].y), QPointF(places[edge.to].x, places[edge.to].y));
    }
}

void xsynapse::gui::GraphView::paintNodes_(QPainter& painter, const std::vector<xsynapse::graph::Screen>& places) const
{
    const std::size_t focus = this->_hovered != NONE ? this->_hovered : this->_selected;
    const QColor text = x::ui::Theme::color(x::design::Color::Text);
    const QRectF shown = QRectF(this->rect()).adjusted(-60, -30, 60, 30);
    std::vector<std::size_t> order(places.size());

    for (std::size_t i = 0; i < order.size(); ++i)
        order[i] = i;
    std::vector<std::size_t> named;
    // The farthest first, the closer ones cover them
    if (this->_solver.dimensions() == 3)
        std::ranges::sort(order, [&places](const std::size_t a, const std::size_t b) {return places[a].depth < places[b].depth;});
    for (const std::size_t i: order) {
        const QPointF at(places[i].x, places[i].y);
        if (!shown.contains(at)) continue;
        const bool near = focus == NONE || i == focus || std::ranges::find(this->_neighbours[focus], i) != this->_neighbours[focus].end();
        const double radius = std::clamp(this->radiusOf_(i) * places[i].scale, 2.0, 30.0);
        QColor fill = folder_color(this->_graph.nodes[i]);
        fill.setAlpha(near ? 255 : 70);
        painter.setBrush(fill);
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(at, radius, radius);
        if (i == this->_selected || this->_solver.pinned(i)) {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(text, i == this->_selected ? 2.0 : 1.0, i == this->_selected ? Qt::SolidLine : Qt::DotLine));
            painter.drawEllipse(at, radius + 3, radius + 3);
        }
        if (near) named.push_back(i);
    }
    this->paintNames_(painter, places, std::move(named));
}

void xsynapse::gui::GraphView::paintNames_(QPainter& painter, const std::vector<xsynapse::graph::Screen>& places, std::vector<std::size_t> named) const
{
    const QFontMetricsF metrics(painter.font());
    std::vector<QRectF> taken;
    // Who keeps its name when two would cover each other: the pointed one, the note read, then the most linked
    std::ranges::stable_sort(named, [this](const std::size_t a, const std::size_t b) {
        return std::tuple(a == this->_hovered, a == this->_selected, this->_graph.nodes[a].degree)
            > std::tuple(b == this->_hovered, b == this->_selected, this->_graph.nodes[b].degree);
    });
    painter.setPen(x::ui::Theme::color(x::design::Color::Text));
    for (const std::size_t i: named) {
        const double radius = std::clamp(this->radiusOf_(i) * places[i].scale, 2.0, 30.0);
        const QString title = metrics.elidedText(QString::fromStdString(this->_graph.nodes[i].title), Qt::ElideRight, 180);
        const double width = metrics.horizontalAdvance(title);
        const QRectF box(places[i].x - width / 2 - 2, places[i].y + radius + 2, width + 4, metrics.height());
        if (std::ranges::any_of(taken, [&box](const QRectF& other) {return other.intersects(box);})) continue;
        taken.push_back(box);
        painter.drawText(QPointF(box.left() + 2, box.top() + metrics.ascent()), title);
    }
}

void xsynapse::gui::GraphView::zoom_(const double factor, const QPointF& at)
{
    this->_fitting = false;
    this->_camera.zoomAt(factor, at.x(), at.y(), this->size_());
    this->update();
}

void xsynapse::gui::GraphView::wheelEvent(QWheelEvent* event)
{
    this->zoom_(std::pow(1.0015, event->angleDelta().y()), event->position());
    event->accept();
}

void xsynapse::gui::GraphView::mousePressEvent(QMouseEvent* event)
{
    this->_last = event->position();
    this->_dragged = false;
    this->_fitting = false;
    this->_held = event->button() == Qt::LeftButton ? this->nodeAt_(event->position()) : NONE;
    // In space the left button turns, the others move
    this->_turning = this->_solver.dimensions() == 3 && event->button() == Qt::LeftButton && this->_held == NONE;
}

void xsynapse::gui::GraphView::mouseMoveEvent(QMouseEvent* event)
{
    const QPointF moved = event->position() - this->_last;

    if (event->buttons() == Qt::NoButton) {
        const std::size_t node = this->nodeAt_(event->position());
        if (node == this->_hovered) return;
        this->_hovered = node;
        this->setCursor(node == NONE ? Qt::ArrowCursor : Qt::PointingHandCursor);
        this->update();
        return;
    }
    if (!this->_dragged && moved.manhattanLength() < CLICK_SLACK) return;
    this->_dragged = true;
    this->_last = event->position();
    if (this->_held != NONE) {
        this->_solver.pin(this->_held, this->_camera.drag(this->_solver.positions()[this->_held], moved.x(), moved.y()));
        this->_solver.reheat(0.3);
        this->animate_();
        return;
    }
    if (this->_turning) this->_camera.turn(moved.x() * 0.01, -moved.y() * 0.01);
    else this->_camera.move(moved.x(), moved.y());
    this->update();
}

void xsynapse::gui::GraphView::mouseReleaseEvent(QMouseEvent* event)
{
    const std::size_t node = this->_held;

    this->_held = NONE;
    if (this->_dragged || event->button() != Qt::LeftButton) return;
    this->select_(node);
    if (node != NONE && this->_picked) this->_picked(this->_graph.nodes[node]);
}

void xsynapse::gui::GraphView::mouseDoubleClickEvent(QMouseEvent* event)
{
    const std::size_t node = this->nodeAt_(event->position());

    if (node != NONE && this->_centred) this->_centred(this->_graph.nodes[node]);
}

void xsynapse::gui::GraphView::leaveEvent(QEvent*)
{
    this->_hovered = NONE;
    this->update();
}

void xsynapse::gui::GraphView::togglePin_(const std::size_t node)
{
    if (this->_solver.pinned(node)) this->_solver.unpin(node);
    else this->_solver.pin(node, this->_solver.positions()[node]);
    this->_solver.reheat(0.3);
    this->animate_();
}

void xsynapse::gui::GraphView::keyPressEvent(QKeyEvent* event)
{
    const QPointF middle(this->width() / 2.0, this->height() / 2.0);
    const bool turn = this->_solver.dimensions() == 3 && !event->modifiers().testFlag(Qt::ShiftModifier);
    const std::size_t count = this->_graph.nodes.size();
    const std::function<void(const double, const double)> arrow = [this, turn](const double x, const double y) {
        this->_fitting = false;
        if (turn) this->_camera.turn(x * TURN_STEP, -y * TURN_STEP);
        else this->_camera.move(-x * PAN_STEP, -y * PAN_STEP);
        this->update();
    };

    switch (event->key()) {
        case Qt::Key_Left: arrow(-1, 0); break;
        case Qt::Key_Right: arrow(1, 0); break;
        case Qt::Key_Up: arrow(0, -1); break;
        case Qt::Key_Down: arrow(0, 1); break;
        case Qt::Key_Plus:
        case Qt::Key_Equal: this->zoom_(1.25, middle); break;
        case Qt::Key_Minus: this->zoom_(0.8, middle); break;
        case Qt::Key_0: this->fit(); break;
        case Qt::Key_N: if (count > 0) this->select_(this->_selected == NONE ? 0 : (this->_selected + 1) % count); break;
        case Qt::Key_P: if (count > 0) this->select_(this->_selected == NONE ? count - 1 : (this->_selected + count - 1) % count); break;
        case Qt::Key_Space: if (this->_selected != NONE) this->togglePin_(this->_selected); break;
        case Qt::Key_Escape: this->select_(NONE); break;
        case Qt::Key_Enter:
        case Qt::Key_Return: {
            const xsynapse::gui::NodeAction& action = event->modifiers().testFlag(Qt::ShiftModifier) ? this->_centred : this->_picked;
            if (this->_selected != NONE && action) action(this->_graph.nodes[this->_selected]);
            break;
        }
        default: QWidget::keyPressEvent(event); break;
    }
}
