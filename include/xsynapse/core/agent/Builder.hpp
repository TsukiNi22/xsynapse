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
##  @file Builder.hpp

File Description:
##  What is drawn from every note of the vaults, built on its own thread
\**************************************************************/

#ifndef BUILDER_H
    #define BUILDER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include "../vault/places.hpp"  // xsynapse::vault::Places
    #include "Service.hpp"          // xsynapse::agent::Service
    #include <x/app/job/Worker.hpp> // x::app::Worker
    #include <functional>           // std::function
    #include <cstdint>              // std::uint64_t
    #include <atomic>               // std::atomic
    #include <string>               // std::string
    #include <memory>               // std::unique_ptr
    #include <mutex>                // std::mutex
    #include <map>                  // std::map

    //----------------------------------------------------------------//
    /* TYPEDEF */

namespace xsynapse::agent { // namespace start

using Show = std::function<void(void)>; // run on the thread of the interface
// Run on the worker: it reads the indexes and gives back what shows the result
using Build = std::function<xsynapse::agent::Show(const xsynapse::index::Indexes&)>;

    //----------------------------------------------------------------//
    /* CLASS */

/*
 * A tree or a graph reads every note: the interface asks and goes on. Each thing drawn has a name, only the last
 * one asked of a name is shown. It reads through index connections of its own, what a Build takes is copied
*/
class Builder {
    private:
        xsynapse::vault::Places _places;
        std::function<void(void)> _ready; // something can be shown; called on the worker
        std::atomic<bool> _ending = false;
        std::mutex _lock; // of _asked, _built and _error
        std::map<std::string, std::uint64_t> _asked; // number of the last request of each name
        std::map<std::string, xsynapse::agent::Show> _built;
        std::string _error;
        std::unique_ptr<xsynapse::agent::Service> _service; // of the worker
        x::app::Worker _worker; // last: ended before what it reads

        // ---------- Pre-Function -------- //

        void build_(const std::string& what, const std::uint64_t number, const xsynapse::agent::Build& build);
        _nodiscard bool last_(const std::string& what, const std::uint64_t number);
        void failed_(const std::string& error);

    public:

        // ---------- Pre-Function -------- //

        void ask(const std::string& what, xsynapse::agent::Build build);
        void drop(const std::string& what); // nothing of this name is awaited any more
        bool deliver(void);                 // shows what was built since the last call; true: something was
        void reload(void);                  // the vaults opened again at the next request
        _nodiscard std::string takeError(void); // of the requests since the last call, "": none

        // ------------ Function ---------- //

        inline void wait(void) {this->_worker.wait();}; // for what was asked

        // ---------- Constructor --------- //

        explicit Builder(xsynapse::vault::Places places, std::function<void(void)> ready = {})
        : _places{std::move(places)}, _ready{std::move(ready)} { /* Nothing */ };
        Builder(const Builder&) = delete;

        // ----------- Destructor --------- //

        inline ~Builder(void) {this->_ending = true;}; // what waits is not built

        // ------------ Operator ---------- //

        Builder& operator=(const Builder&) = delete;
};

} // namespace end

#endif /* BUILDER_H */
