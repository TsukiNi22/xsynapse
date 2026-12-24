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
##  @file settle.hpp

File Description:
##  Settling the files of one vault left in conflict: no text written on a side is lost
\**************************************************************/
#ifndef SETTLE_H
    #define SETTLE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "conflicts.hpp" // xsynapse::sync::Merging
    #include "sync.hpp"      // xsynapse::sync::Pulled
    #include <string>        // std::string
    #include <vector>        // std::vector

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xsynapse::sync { // namespace start

// As the vault says. What cannot be merged stays in conflict and is told
void settle(const xsynapse::sync::Merging& merging, const std::vector<std::string>& files, xsynapse::sync::Pulled& pulled);
// One file, our version or theirs, as the user asks. What to know is given back
std::vector<std::string> take_side(const xsynapse::sync::Merging& merging, const std::string& file, const bool ours);
// The same for a file of no vault
std::vector<std::string> take_file(const xsynapse::sync::Repo& repo, const std::string& file, const bool ours);

} // namespace end

#endif /* SETTLE_H */
