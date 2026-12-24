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
##  @file Camera.cpp

File Description:
##  The point of view on a drawn graph: flat or turned in space
\**************************************************************/

#include "xsynapse/core/graph/Camera.hpp"
#include <algorithm>
#include <cmath>

static constexpr double FOCAL = 1200.0; // the smaller, the stronger the perspective
static constexpr double NEAREST = 200.0;
static constexpr double LEAST_ZOOM = 0.02;
static constexpr double MOST_ZOOM = 8.0;
static constexpr double STEEPEST = 1.5; // of the pitch

// Turned around the vertical axis then the horizontal one
static xsynapse::graph::Point rotated(const xsynapse::graph::Point& p, const double yaw, const double pitch)
{
    const double x = p.x * std::cos(yaw) + p.z * std::sin(yaw);
    const double z = -p.x * std::sin(yaw) + p.z * std::cos(yaw);

    return {x, p.y * std::cos(pitch) - z * std::sin(pitch), p.y * std::sin(pitch) + z * std::cos(pitch)};
}

xsynapse::graph::Screen xsynapse::graph::Camera::project(const xsynapse::graph::Point& point,
    const xsynapse::graph::Size& size) const
{
    const xsynapse::graph::Point seen = rotated(point, this->_yaw, this->_pitch);
    const double scale = this->_zoom * FOCAL / std::max(FOCAL - seen.z, NEAREST);

    return {size.width / 2 + this->_panX + seen.x * scale, size.height / 2 + this->_panY + seen.y * scale, seen.z, scale};
}

xsynapse::graph::Point xsynapse::graph::Camera::drag(const xsynapse::graph::Point& point, const double dx, const double dy) const
{
    const double scale = this->project(point, {}).scale;
    xsynapse::graph::Point seen = rotated(point, this->_yaw, this->_pitch);

    seen.x += dx / scale;
    seen.y += dy / scale;
    // Back: the two turns undone in the other order
    const double y = seen.y * std::cos(this->_pitch) + seen.z * std::sin(this->_pitch);
    const double z = -seen.y * std::sin(this->_pitch) + seen.z * std::cos(this->_pitch);
    return {seen.x * std::cos(this->_yaw) - z * std::sin(this->_yaw), y, seen.x * std::sin(this->_yaw) + z * std::cos(this->_yaw)};
}

void xsynapse::graph::Camera::turn(const double yaw, const double pitch)
{
    this->_yaw += yaw;
    this->_pitch = std::clamp(this->_pitch + pitch, -STEEPEST, STEEPEST);
}

void xsynapse::graph::Camera::zoomAt(const double factor, const double x, const double y, const xsynapse::graph::Size& size)
{
    const double zoom = std::clamp(this->_zoom * factor, LEAST_ZOOM, MOST_ZOOM);
    const double grown = zoom / this->_zoom;
    const double fromX = x - size.width / 2;
    const double fromY = y - size.height / 2;

    this->_panX = fromX - (fromX - this->_panX) * grown;
    this->_panY = fromY - (fromY - this->_panY) * grown;
    this->_zoom = zoom;
}

void xsynapse::graph::Camera::fit(const double radius, const xsynapse::graph::Size& size)
{
    const double room = std::min(size.width, size.height) / 2 * 0.9;

    this->_panX = 0;
    this->_panY = 0;
    // A lonely note is not blown up to the whole window
    this->_zoom = std::clamp(radius > 0 ? room / radius : 1.0, LEAST_ZOOM, 1.5);
}
