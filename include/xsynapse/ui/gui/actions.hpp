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
##  @file actions.hpp

File Description:
##  What the parts of the window ask of each other
\**************************************************************/

#ifndef ACTIONS_H
    #define ACTIONS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../../core/index/Index.hpp" // xsynapse::index::Index
    #include <functional>                 // std::function
    #include <string>                     // std::string

    //----------------------------------------------------------------//
    /* TYPEDEF */

namespace xsynapse::gui { // namespace start

using OpenNote = std::function<void(const std::string& vault, const std::string& path)>;
// The index of a vault by its name, nullptr once it is gone: never kept
using IndexOf = std::function<xsynapse::index::Index*(const std::string& vault)>;

} // namespace end

#endif /* ACTIONS_H */
