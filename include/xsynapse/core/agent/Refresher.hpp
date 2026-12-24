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
##  @file Refresher.hpp

File Description:
##  The indexes brought up to date with the disk, on their own thread
\**************************************************************/
#ifndef REFRESHER_H
    #define REFRESHER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include "../vault/places.hpp"  // xsynapse::vault::Places
    #include <x/app/job/Worker.hpp> // x::app::Worker
    #include <functional>           // std::function
    #include <atomic>               // std::atomic
    #include <string>               // std::string
    #include <mutex>                // std::mutex

    //----------------------------------------------------------------//
    /* CLASS */

namespace xsynapse::agent { // namespace start

/*
 * A big vault is long to index, the first time above all: the interface asks and goes on. The index files are
 * opened through connections of this thread alone: what it writes is read by the others as it is committed
*/
class Refresher {
    private:
        xsynapse::vault::Places _places;
        std::function<void(void)> _ready; // a scan ended; called on the worker
        std::atomic<bool> _asked = false; // a scan waits for the worker
        std::atomic<bool> _ending = false;
        std::mutex _lock;                 // of _error
        std::string _error;
        x::app::Worker _worker; // last: ended before what it reads

        // ---------- Pre-Function -------- //

        void scan_(void);
        void failed_(const std::string& error);

    public:

        // ---------- Pre-Function -------- //

        void ask(void); // one scan, none added while one waits
        _nodiscard std::string takeError(void); // of the scans since the last call, "": none

        // ------------ Function ---------- //

        inline void wait(void) {this->_worker.wait();}; // for the scans asked

        // ---------- Constructor --------- //

        explicit Refresher(xsynapse::vault::Places places, std::function<void(void)> ready = {})
        : _places{std::move(places)}, _ready{std::move(ready)} { /* Nothing */ };
        Refresher(const Refresher&) = delete;

        // ----------- Destructor --------- //

        inline ~Refresher(void) {this->_ending = true;}; // the scan under way stops at its next note

        // ------------ Operator ---------- //

        Refresher& operator=(const Refresher&) = delete;
};

} // namespace end

#endif /* REFRESHER_H */
