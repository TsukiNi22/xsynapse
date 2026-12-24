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
##  @file Site.hpp

File Description:
##  The vaults as the web server sees them: one service, one caller at a time
\**************************************************************/

#ifndef SITE_H
    #define SITE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../../core/agent/Service.hpp" // xsynapse::agent::Service
    #include "../../core/vault/places.hpp"  // xsynapse::vault::Places
    #include "Searches.hpp"                 // xsynapse::web::Searches
    #include <ostream>                      // std::ostream
    #include <chrono>                       // std::chrono::steady_clock
    #include <mutex>                        // std::mutex

    //----------------------------------------------------------------//
    /* CLASS */

namespace xsynapse::web { // namespace start

// What reads the vaults takes the lock. The server runs it off the thread of its loop
class Site {
    private:
        xsynapse::vault::Places _places;
        xsynapse::web::Searches _searches; // before the service: its search by meaning asks them
        xsynapse::agent::Service _service;
        std::mutex _lock;
        std::chrono::steady_clock::time_point _committed = std::chrono::steady_clock::now();

    public:

        // ---------- Pre-Function -------- //

        void tick(std::ostream& warnings);        // the vaults left quiet are committed
        // Search by meaning as the settings say; without its model server the search goes on with words
        void openMeaning(std::ostream& warnings);

        // ------------ Function ---------- //

        _nodiscard inline std::unique_lock<std::mutex> lock(void)           {return std::unique_lock<std::mutex>(this->_lock);};
        _nodiscard inline xsynapse::web::Searches& searches(void) noexcept  {return this->_searches;};
        _nodiscard inline xsynapse::agent::Service& service(void) noexcept  {return this->_service;};
        _nodiscard inline const xsynapse::vault::Places& places(void) const {return this->_places;};

        // ---------- Constructor --------- //

        explicit Site(const xsynapse::vault::Places& places): _places{places}, _service{xsynapse::vault::Library(places)} { /* Nothing */ };
};

} // namespace end

#endif /* SITE_H */
