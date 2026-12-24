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
##  @file Camera.hpp

File Description:
##  The point of view on a drawn graph: flat or turned in space
\**************************************************************/

#ifndef CAMERA_H
    #define CAMERA_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include "Layout.hpp"      // xsynapse::graph::Point

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::graph { // namespace start

// Where a point is drawn
struct Screen {
    double x = 0;
    double y = 0;
    double depth = 0; // bigger is closer
    double scale = 1; // of what is drawn there
};

struct Size {
    double width = 0;
    double height = 0;
};

    //----------------------------------------------------------------//
    /* CLASS */

class Camera {
    private:
        double _yaw = 0;
        double _pitch = 0;
        double _zoom = 1;
        double _panX = 0;
        double _panY = 0;

    public:

        // ---------- Pre-Function -------- //

        _nodiscard xsynapse::graph::Screen project(const xsynapse::graph::Point& point, const xsynapse::graph::Size& size) const;
        // `point` moved by this much on the screen, at its depth
        _nodiscard xsynapse::graph::Point drag(const xsynapse::graph::Point& point, const double dx, const double dy) const;
        void turn(const double yaw, const double pitch); // never upside down
        void zoomAt(const double factor, const double x, const double y, const xsynapse::graph::Size& size); // that place stays
        void fit(const double radius, const xsynapse::graph::Size& size); // everything in view

        // ------------ Function ---------- //

        inline void move(const double dx, const double dy) {this->_panX += dx; this->_panY += dy;};
        inline void flatten(void)                          {this->_yaw = 0; this->_pitch = 0;};
        _nodiscard inline double zoom(void) const          {return this->_zoom;};

        // ---------- Constructor --------- //

        Camera() = default;
};

} // namespace end

#endif /* CAMERA_H */
