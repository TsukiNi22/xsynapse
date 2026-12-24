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
##  @file Braille.cpp

File Description:
##  Braille dots: U+2800 and one bit by dot, lines by Bresenham
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/ui/tty/Braille.hpp"
#include <cstdlib>

static constexpr char32_t BLANK_PATTERN = 0x2800;
// Bit of the dot at [x % 2][y % 4]
static constexpr std::uint8_t DOTS[2][4] = {{0x01, 0x02, 0x04, 0x40}, {0x08, 0x10, 0x20, 0x80}};

void xsynapse::tty::Braille::set(const int x, const int y)
{
    if (x < 0 || y < 0 || x >= this->width() || y >= this->height()) return;
    this->_cells[static_cast<std::size_t>(y / 4) * static_cast<std::size_t>(this->_cols) + static_cast<std::size_t>(x / 2)] |= DOTS[x % 2][y % 4];
}

void xsynapse::tty::Braille::line(const int fromX, const int fromY, const int toX, const int toY)
{
    const int dx = std::abs(toX - fromX);
    const int dy = -std::abs(toY - fromY);
    const int stepX = fromX < toX ? 1 : -1;
    const int stepY = fromY < toY ? 1 : -1;
    int error = dx + dy;
    int x = fromX;
    int y = fromY;

    while (true) {
        this->set(x, y);
        // the end is reached
        if (x == toX && y == toY) break;
        const int twice = 2 * error;
        if (twice >= dy) {
            error += dy;
            x += stepX;
        }
        if (twice <= dx) {
            error += dx;
            y += stepY;
        }
    }
}

char32_t xsynapse::tty::Braille::at(const int col, const int row) const
{
    if (col < 0 || row < 0 || col >= this->_cols || row >= this->_rows) return U' ';
    const std::uint8_t dots = this->_cells[static_cast<std::size_t>(row) * static_cast<std::size_t>(this->_cols) + static_cast<std::size_t>(col)];
    return dots == 0 ? U' ' : BLANK_PATTERN + dots;
}
