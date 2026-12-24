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
##  @file Searches.cpp

File Description:
##  Which searches of the pages are still wanted
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsynapse/ui/web/Searches.hpp"

std::uint64_t xsynapse::web::Searches::ask(const std::string& page)
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    if (page.empty()) return 0;
    // Pages come and go: forgotten all together, the worst is a search run for nothing
    if (this->_last.size() >= MOST_PAGES && !this->_last.contains(page)) this->_last.clear();
    this->_last[page] = ++this->_given;
    return this->_given;
}

bool xsynapse::web::Searches::start(const std::string& page, const std::uint64_t number)
{
    const std::lock_guard<std::mutex> guard(this->_lock);
    const auto it = this->_last.find(page);

    if (this->_stopped || (it != this->_last.end() && it->second != number)) return false;
    this->_page = page;
    this->_number = number;
    return true;
}

void xsynapse::web::Searches::done(void)
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    this->_page.clear();
}

void xsynapse::web::Searches::stop(void)
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    this->_stopped = true;
}

bool xsynapse::web::Searches::replaced(void) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);
    const auto it = this->_last.find(this->_page);

    return this->_stopped || (it != this->_last.end() && it->second != this->_number);
}
