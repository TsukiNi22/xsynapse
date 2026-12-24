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
##  @file profiles.hpp

File Description:
##  The models proposed, by what the computer has
\**************************************************************/

#ifndef PROFILES_H
    #define PROFILES_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <string_view>     // std::string_view
    #include <cstdint>         // std::uint64_t
    #include <string>          // std::string
    #include <vector>          // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::meaning { // namespace start

struct Profile {
    std::string name;
    std::string model; // as `ollama pull` takes it
    std::string size;
    std::string licence;
    std::string source;
    unsigned dimensions = 0; // values kept, 0: all
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

_nodiscard const std::vector<xsynapse::meaning::Profile>& profiles(void);
// "small", "gpu", or "tiny" when asked by name. Throws InvalidArgument
_nodiscard const xsynapse::meaning::Profile& profile_named(std::string_view name);
_nodiscard inline const xsynapse::meaning::Profile& recommended(const std::uint64_t free_video_mib)
{
    return xsynapse::meaning::profile_named(free_video_mib >= 3 * 1024 ? "gpu" : "small"); // MiB a card model needs
}
// MiB free on the best card, 0: none known
_nodiscard std::uint64_t free_video_memory(void);

} // namespace end

#endif /* PROFILES_H */
