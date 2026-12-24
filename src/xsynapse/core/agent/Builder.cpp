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
##  @file Builder.cpp

File Description:
##  What is drawn from every note of the vaults, built on its own thread
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/agent/Builder.hpp"
#include "xsynapse/core/vault/Library.hpp"
#include <exception>
#include <utility>

bool xsynapse::agent::Builder::last_(const std::string& what, const std::uint64_t number)
{
    const std::lock_guard<std::mutex> held(this->_lock);

    return this->_asked[what] == number;
}

void xsynapse::agent::Builder::failed_(const std::string& error)
{
    const std::lock_guard<std::mutex> held(this->_lock);

    this->_error = "not read: " + error;
}

void xsynapse::agent::Builder::build_(const std::string& what, const std::uint64_t number,
    const xsynapse::agent::Build& build)
{
    // Asked again meanwhile: only the last one is built
    if (this->_ending || !this->last_(what, number)) return;
    try {
        if (!this->_service) {
            this->_service = std::make_unique<xsynapse::agent::Service>(xsynapse::vault::Library(this->_places));
            // The indexing is another thread's work
            this->_service->setScan(false);
        }
        this->_service->sync();
        xsynapse::agent::Show show = build(this->_service->indexes());
        const std::lock_guard<std::mutex> held(this->_lock);
        if (this->_asked[what] != number) return;
        this->_built[what] = std::move(show);
    } catch (const utils::exception::IException& error) {
        this->failed_(error.info());
    } catch (const std::exception& error) {
        this->failed_(error.what());
    }
    if (this->_ready) this->_ready();
}

void xsynapse::agent::Builder::ask(const std::string& what, xsynapse::agent::Build build)
{
    std::uint64_t number = 0;

    {
        const std::lock_guard<std::mutex> held(this->_lock);
        number = ++this->_asked[what];
        this->_built.erase(what);
    }
    this->_worker.post([this, what, number, build = std::move(build)](void) {this->build_(what, number, build);});
}

void xsynapse::agent::Builder::drop(const std::string& what)
{
    const std::lock_guard<std::mutex> held(this->_lock);

    ++this->_asked[what];
    this->_built.erase(what);
}

bool xsynapse::agent::Builder::deliver(void)
{
    std::map<std::string, xsynapse::agent::Show> built;

    {
        const std::lock_guard<std::mutex> held(this->_lock);
        built.swap(this->_built);
    }
    // Out of the lock: what is shown may ask again
    for (const auto &[_, show]: built)
        show();
    return !built.empty();
}

void xsynapse::agent::Builder::reload(void)
{
    this->_worker.post([this](void) {this->_service.reset();});
}

std::string xsynapse::agent::Builder::takeError(void)
{
    const std::lock_guard<std::mutex> held(this->_lock);

    return std::exchange(this->_error, "");
}
