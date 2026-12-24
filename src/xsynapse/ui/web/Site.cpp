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
