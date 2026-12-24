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
##  @file Seeker.hpp

File Description:
##  The searches of a person, on their own thread
\**************************************************************/

#ifndef SEEKER_H
    #define SEEKER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include "../vault/places.hpp"  // xsynapse::vault::Places
    #include "Service.hpp"          // xsynapse::agent::Service, Actor, FindRequest
    #include <x/app/job/Worker.hpp> // x::app::Worker
    #include <functional>           // std::function
    #include <optional>             // std::optional
    #include <cstdint>              // std::uint64_t
    #include <atomic>               // std::atomic
    #include <string>               // std::string
    #include <memory>               // std::unique_ptr
    #include <mutex>                // std::mutex

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::agent { // namespace start

struct Answer {
    xsynapse::search::Results results;
    std::string error; // "": the search was done
};

    //----------------------------------------------------------------//
    /* CLASS */

/*
 * The model server may take seconds and a big vault is long to read: the interface asks and goes on. Only the
 * last question is answered, the one before it is given up, its request to the model server included.
 * It reads the vaults through a service of its own: nothing is shared with the thread of the interface
*/
class Seeker {
    private:
        xsynapse::vault::Places _places;
        std::function<void(void)> _ready; // an answer can be taken; called on the worker
        std::mutex _lock;                 // of _answer
        std::optional<xsynapse::agent::Answer> _answer;
        std::atomic<std::uint64_t> _asked = 0; // number of the last question
        // Of the worker
        std::uint64_t _running = 0; // number of the question under way
        std::string _warning;       // why there is no search by meaning
        std::unique_ptr<xsynapse::agent::Service> _service;
        x::app::Worker _worker; // last: ended before what it reads

        // ---------- Pre-Function -------- //

        void open_(void); // the vaults and the model server of the settings
        void answer_(const std::uint64_t number, const xsynapse::agent::Actor& actor, const xsynapse::agent::FindRequest& request);

    public:

        // ---------- Pre-Function -------- //

        void ask(xsynapse::agent::Actor actor, xsynapse::agent::FindRequest request);
        void cancel(void); // nothing is awaited any more
        void reload(void); // the settings read again at the next question
        _nodiscard std::optional<xsynapse::agent::Answer> take(void); // of the last question, once

        // ------------ Function ---------- //

        inline void wait(void) {this->_worker.wait();}; // for the questions asked

        // ---------- Constructor --------- //

        explicit Seeker(xsynapse::vault::Places places, std::function<void(void)> ready = {})
        : _places{std::move(places)}, _ready{std::move(ready)} { /* Nothing */ };
        Seeker(const Seeker&) = delete;

        // ----------- Destructor --------- //

        inline ~Seeker(void) {++this->_asked;}; // the search under way is given up

        // ------------ Operator ---------- //

        Seeker& operator=(const Seeker&) = delete;
};

} // namespace end

#endif /* SEEKER_H */
