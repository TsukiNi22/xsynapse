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
##  @file codec.hpp

File Description:
##  Vectors kept in one signed byte by value
\**************************************************************/

#ifndef CODEC_H
    #define CODEC_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <string_view>     // std::string_view
    #include <string>          // std::string
    #include <vector>          // std::vector

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xsynapse::meaning { // namespace start

// Cut to `dimensions` values (0: all), the biggest one taking the whole range of a byte
_nodiscard std::string quantize(const std::vector<float>& values, const unsigned dimensions);
// Cosine of two quantized vectors, 0 when their sizes differ
_nodiscard double similarity(std::string_view first, std::string_view second);

} // namespace end

#endif /* CODEC_H */
