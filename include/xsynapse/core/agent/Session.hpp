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
##  @file Session.hpp

File Description:
##  What a session was already given, so that it is not sent twice
\**************************************************************/

#ifndef SESSION_H
    #define SESSION_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <functional>       // std::less
    #include <string>           // std::string
    #include <map>              // std::map

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::agent { // namespace start

// Digests of the section when each of its parts was given, "": never
struct Seen {
    std::string brief;
    std::string detail;
};

    //----------------------------------------------------------------//
    /* CLASS */

class Session {
    private:
        std::map<std::string, xsynapse::agent::Seen, std::less<>> _seen; // by "id.number"

    public:

        // ---------- Pre-Function -------- //

        _nodiscard xsynapse::agent::Seen seen(std::string_view key) const;
        // The section is not the one that was given: it was changed since
        _nodiscard bool stale(std::string_view key, std::string_view digest) const;

        // ------------ Function ---------- //

        inline void forget(void)                                                  {this->_seen.clear();};
        inline void markBrief(const std::string& key, const std::string& digest)  {this->_seen[key].brief = digest;};
        inline void markDetail(const std::string& key, const std::string& digest) {this->_seen[key].detail = digest;};
};

} // namespace end

#endif /* SESSION_H */
