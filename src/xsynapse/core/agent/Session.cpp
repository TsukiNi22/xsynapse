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
##  @file Session.cpp

File Description:
##  Memory of what was sent
\**************************************************************/

#include "xsynapse/core/agent/Session.hpp"

xsynapse::agent::Seen xsynapse::agent::Session::seen(std::string_view key) const
{
    const auto it = this->_seen.find(key);

    return it == this->_seen.end() ? xsynapse::agent::Seen{} : it->second;
}

bool xsynapse::agent::Session::stale(std::string_view key, std::string_view digest) const
{
    const xsynapse::agent::Seen seen = this->seen(key);
    const std::string& last = seen.detail.empty() ? seen.brief : seen.detail;

    return !last.empty() && last != digest;
}
