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
##  @file Refresher.cpp

File Description:
##  The indexes brought up to date with the disk, on their own thread
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsynapse/core/agent/Refresher.hpp"
#include "xsynapse/core/vault/Library.hpp"
#include "xsynapse/core/index/Index.hpp"
#include <exception>
#include <utility>

void xsynapse::agent::Refresher::failed_(const std::string& error)
{
    const std::lock_guard<std::mutex> held(this->_lock);

    this->_error = error;
}

void xsynapse::agent::Refresher::scan_(void)
{
    const std::function<bool(void)> stop = [this](void) {return this->_ending.load();};

    this->_asked = false;
    try {
        for (const xsynapse::vault::Vault& vault: xsynapse::vault::Library(this->_places).openAll()) {
            if (stop()) return;
            // One vault that cannot be indexed does not stop the others
            try {
                xsynapse::index::Index index(vault);
                (void)index.refresh(stop);
            } catch (const utils::exception::IException& error) {
                this->failed_("not indexed, " + vault.name() + ": " + error.info());
            } catch (const std::exception& error) {
                this->failed_("not indexed, " + vault.name() + ": " + error.what());
            }
        }
    } catch (const utils::exception::IException& error) {
        this->failed_(std::string("not indexed: ") + error.info());
    } catch (const std::exception& error) {
        this->failed_("not indexed: " + std::string(error.what()));
    }
    if (this->_ready && !stop()) this->_ready();
}

void xsynapse::agent::Refresher::ask(void)
{
    if (this->_asked.exchange(true)) return;
    this->_worker.post([this](void) {this->scan_();});
}

std::string xsynapse::agent::Refresher::takeError(void)
{
    const std::lock_guard<std::mutex> held(this->_lock);

    return std::exchange(this->_error, "");
}
