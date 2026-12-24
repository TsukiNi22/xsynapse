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
##  @file packing.hpp

File Description:
##  zstd compression of the packed details
\**************************************************************/

#ifndef PACKING_H
    #define PACKING_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <cstddef>          // std::size_t
    #include <string>           // std::string

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xsynapse::vault { // namespace start

_nodiscard std::string pack(std::string_view text); // one zstd frame with its size
// Throws Read: not a frame of pack, or bigger than `limit`
_nodiscard std::string unpack(std::string_view frame, const std::size_t limit = 64 * 1024 * 1024);

} // namespace end

#endif /* PACKING_H */
