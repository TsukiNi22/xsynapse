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
##  @file GraphView.hpp

File Description:
##  The graph painted, moved with the mouse and the keyboard
\**************************************************************/

#ifndef GRAPHVIEW_H
    #define GRAPHVIEW_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../../core/graph/Camera.hpp"  // xsynapse::graph::Camera
    #include "../../core/graph/Solver.hpp"  // xsynapse::graph::Solver
    #include "../../core/graph/Layout.hpp"  // xsynapse::graph::Point
    #include "../../core/graph/graph.hpp"   // xsynapse::graph::Graph
    #include <functional>                   // std::function
    #include <QWidget>                      // QWidget
    #include <cstddef>                      // std::size_t
    #include <QTimer>                       // QTimer
    #include <vector>                       // std::vector
    #include <string>                       // std::string
    #define _Attribute
    #include <cmath>                  // std::sqrt

    //----------------------------------------------------------------//
    /* TYPEDEF */

namespace xsynapse::gui { // namespace start

using NodeAction = std::function<void(const xsynapse::graph::Node&)>;

    //----------------------------------------------------------------//
    /* CLASS */

class GraphView: public QWidget {
    private:
        static constexpr std::size_t NONE = static_cast<std::size_t>(-1);

        xsynapse::graph::Graph _graph;
        std::vector<std::vector<std::size_t>> _neighbours;
        xsynapse::graph::Solver _solver; // computes the places off this thread
        xsynapse::graph::Camera _camera;
        QTimer _timer;              // runs while the graph moves
        QPointF _last;              // of the mouse
        std::size_t _hovered = NONE;
        std::size_t _selected = NONE;
        std::size_t _held = NONE;   // dragged
        bool _dragged = false;      // the mouse moved since it was pressed
        bool _turning = false;
        bool _fitting = false;      // follow the graph until it settles or is touched
        xsynapse::gui::NodeAction _picked;
        xsynapse::gui::NodeAction _centred;

        // ---------- Pre-Function -------- //

        _nodiscard std::size_t nodeAt_(const QPointF& at) const; // NONE: none
        _nodiscard xsynapse::graph::Size size_(void) const;
        void paintEdges_(QPainter& painter, const std::vector<xsynapse::graph::Screen>& places) const;
        void paintNodes_(QPainter& painter, const std::vector<xsynapse::graph::Screen>& places) const;
        void paintNames_(QPainter& painter, const std::vector<xsynapse::graph::Screen>& places, std::vector<std::size_t> named) const;
        void zoom_(const double factor, const QPointF& at);
        void select_(const std::size_t node);
        void togglePin_(const std::size_t node);
        void animate_(void);
        void tick_(void);

        // ------------ Function ---------- //

        _nodiscard inline double radiusOf_(const std::size_t node) const {return 4.0 + 2.0 * std::sqrt(static_cast<double>(this->_graph.nodes[node].degree));};

    protected:

        // ---------- Pre-Function -------- //

        void paintEvent(QPaintEvent* event) override;
        void mousePressEvent(QMouseEvent* event) override;
        void mouseMoveEvent(QMouseEvent* event) override;
        void mouseReleaseEvent(QMouseEvent* event) override;
        void mouseDoubleClickEvent(QMouseEvent* event) override;
        void wheelEvent(QWheelEvent* event) override;
        void keyPressEvent(QKeyEvent* event) override;
        void leaveEvent(QEvent* event) override;

        // ------------ Function ---------- //

        inline void resizeEvent(QResizeEvent*) override {if (this->_fitting) this->_camera.fit(this->_solver.radius(), this->size_());};

    public:

        // ---------- Pre-Function -------- //

        // Positions of the notes already shown are kept
        void setGraph(xsynapse::graph::Graph graph);
        void setDimensions(const unsigned dimensions);
        void fit(void);
        void select(const std::string& key); // of a note, "": none

        // ------------ Function ---------- //

        inline void onPicked(xsynapse::gui::NodeAction action)  {this->_picked = std::move(action);};
        inline void onCentred(xsynapse::gui::NodeAction action) {this->_centred = std::move(action);};

        // ---------- Constructor --------- //

        explicit GraphView(QWidget* parent = nullptr);
};

} // namespace end

#endif /* GRAPHVIEW_H */
