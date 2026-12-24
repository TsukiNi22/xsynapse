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
##  @file Searches.hpp

File Description:
##  Which searches of the pages are still wanted: a newer one of the same page replaces the older
\**************************************************************/

#ifndef SEARCHES_H
    #define SEARCHES_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <cstddef>         // std::size_t
    #include <cstdint>         // std::uint64_t
    #include <string>          // std::string
    #include <mutex>           // std::mutex
    #include <map>             // std::map

    //----------------------------------------------------------------//
    /* CLASS */

namespace xsynapse::web { // namespace start

/*
 * Asked for on the thread of the loop, run one at a time on another one. A search replaced while it waits is not
 * run, one replaced while it runs stops waiting for its model server
*/
class Searches {
    private:
        static constexpr std::size_t MOST_PAGES = 256;

        std::map<std::string, std::uint64_t> _last; // <page, number of its last search>
        std::string _page;                          // of the search under way, "": none
        std::uint64_t _number = 0;                  // of the search under way
        std::uint64_t _given = 0;
        bool _stopped = false;
        mutable std::mutex _lock;

    public:

        // ---------- Pre-Function -------- //

        // When the request arrives. A page "" is never replaced
        _nodiscard std::uint64_t ask(const std::string& page);
        _nodiscard bool start(const std::string& page, const std::uint64_t number); // false: replaced, do not run it
        void done(void);
        void stop(void);                       // serving ends: nothing is wanted any more
        _nodiscard bool replaced(void) const;  // the one under way
};

} // namespace end

#endif /* SEARCHES_H */
