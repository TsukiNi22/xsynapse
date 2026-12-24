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
##  @file Braille.hpp

File Description:
##  Dots finer than a cell of a terminal: 2 by 4 in each braille character
\**************************************************************/

#ifndef BRAILLE_H
    #define BRAILLE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard, _hot
    #include <cstdint>         // std::uint8_t
    #include <cstddef>         // std::size_t
    #include <vector>          // std::vector

    //----------------------------------------------------------------//
    /* CLASS */

namespace xsynapse::tty { // namespace start

class Braille {
    private:
        int _cols;
        int _rows;
        std::vector<std::uint8_t> _cells; // the dots of each cell

    public:
        // ---------- Pre-Function -------- //
        _hot void set(const int x, const int y); // in dots, outside: ignored
        _hot void line(const int fromX, const int fromY, const int toX, const int toY);
        _nodiscard char32_t at(const int col, const int row) const; // ' ': no dot
        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline int width(void) const  {return this->_cols * 2;}; // in dots
        _nodiscard inline int height(void) const {return this->_rows * 4;};
        _nodiscard inline int cols(void) const   {return this->_cols;};
        _nodiscard inline int rows(void) const   {return this->_rows;};

        // ---------- Constructor --------- //
        Braille(const int cols, const int rows): _cols{cols > 0 ? cols : 0}, _rows{rows > 0 ? rows : 0}, _cells(static_cast<std::size_t>(this->_cols) * static_cast<std::size_t>(this->_rows), 0) { /* Nothing */ };
};

} // namespace end

#endif /* BRAILLE_H */
