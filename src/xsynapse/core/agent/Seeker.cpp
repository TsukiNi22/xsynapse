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
##  @file Seeker.cpp

File Description:
##  The searches of a person, on their own thread
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsynapse/core/settings/Settings.hpp"
#include "xsynapse/core/meaning/meaning.hpp"
#include "xsynapse/core/agent/Seeker.hpp"
#include <exception>
#include <utility>

void xsynapse::agent::Seeker::open_(void)
{
    std::unique_ptr<xsynapse::agent::Service> service
        = std::make_unique<xsynapse::agent::Service>(xsynapse::vault::Library(this->_places));

    this->_warning.clear();
    try {
        const xsynapse::settings::Settings settings = xsynapse::settings::load_settings(this->_places.config);
        service->setEmbedder(xsynapse::meaning::embedder_of(settings.vectors, this->_places.cache,
            [this](void) {return this->_asked != this->_running;}));
    } catch (const utils::exception::IException& error) {
        // Without its model server the search goes on with words
        this->_warning = std::string("no search by meaning: ") + error.info();
    }
    this->_service = std::move(service);
}

void xsynapse::agent::Seeker::answer_(const std::uint64_t number, const xsynapse::agent::Actor& actor,
    const xsynapse::agent::FindRequest& request)
{
    xsynapse::agent::Answer answer;

    if (number != this->_asked) return; // another question was asked meanwhile
    this->_running = number;
    try {
        if (!this->_service) this->open_();
        answer.results = this->_service->search(actor, request);
        if (!this->_warning.empty()) answer.results.warnings.push_back(this->_warning);
    } catch (const utils::exception::IException& error) {
        // ex: a regular expression half typed
        answer.error = error.info();
    } catch (const std::exception& error) {
        answer.error = error.what();
    }
    {
        const std::lock_guard<std::mutex> held(this->_lock);
        if (number != this->_asked) return;
        this->_answer = std::move(answer);
    }
    if (this->_ready) this->_ready();
}

void xsynapse::agent::Seeker::ask(xsynapse::agent::Actor actor, xsynapse::agent::FindRequest request)
{
    const std::uint64_t number = ++this->_asked;

    {
        const std::lock_guard<std::mutex> held(this->_lock);
        this->_answer.reset();
    }
    this->_worker.post([this, number, actor = std::move(actor), request = std::move(request)](void) {
        this->answer_(number, actor, request);
    });
}

void xsynapse::agent::Seeker::cancel(void)
{
    ++this->_asked;
    const std::lock_guard<std::mutex> held(this->_lock);
    this->_answer.reset();
}

void xsynapse::agent::Seeker::reload(void)
{
    this->_worker.post([this](void) {this->_service.reset();});
}

std::optional<xsynapse::agent::Answer> xsynapse::agent::Seeker::take(void)
{
    const std::lock_guard<std::mutex> held(this->_lock);

    return std::exchange(this->_answer, std::nullopt);
}
