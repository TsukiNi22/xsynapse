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
##  @file Site.cpp

File Description:
##  Auto commit while the web server runs
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/settings/Settings.hpp"
#include "xsynapse/core/meaning/meaning.hpp"
#include "xsynapse/core/sync/sync.hpp"
#include "xsynapse/ui/web/Site.hpp"

static constexpr std::chrono::seconds COMMIT_EVERY{10};

void xsynapse::web::Site::tick(std::ostream& warnings)
{
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

    if (now - this->_committed < COMMIT_EVERY) return;
    this->_committed = now;

    const std::unique_lock<std::mutex> guard = this->lock();
    for (const xsynapse::vault::Vault& vault: this->_service.library().openAll()) {
        try {
            (void)xsynapse::sync::auto_commit(vault);
        } catch (const utils::exception::IException& error) {
            warnings << "not committed, " << vault.name() << ": " << error.info() << std::endl;
        }
    }
}

void xsynapse::web::Site::openMeaning(std::ostream& warnings)
{
    const std::unique_lock<std::mutex> guard = this->lock();

    try {
        const xsynapse::settings::Settings settings = xsynapse::settings::load_settings(this->_places.config);
        this->_service.setEmbedder(xsynapse::meaning::embedder_of(settings.vectors, this->_places.cache,
            [this](void) {return this->_searches.replaced();}));
    } catch (const utils::exception::IException& error) {
        warnings << "no search by meaning: " << error.info() << std::endl;
    }
}
