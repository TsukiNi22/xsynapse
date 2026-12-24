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
##  @file fuzzy.hpp

File Description:
##  Typos: the indexed words closest to the ones asked (c2dmp distance)
\**************************************************************/

#ifndef FUZZY_H
    #define FUZZY_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <cstddef>          // std::size_t
    #include <string>           // std::string
    #include <vector>           // std::vector

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xsynapse::search { // namespace start

/*
 * `word` itself when it begins an indexed word, else up to `most` close ones, closest first.
 * `terms` are lower case
*/
_nodiscard std::vector<std::string> closest_words(std::string_view word, const std::vector<std::string>& terms, const std::size_t most = 3);

} // namespace end

#endif /* FUZZY_H */
