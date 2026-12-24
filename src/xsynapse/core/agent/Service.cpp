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
##  @file Service.cpp

File Description:
##  Vaults of the service, scopes and notes found
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/agent/Service.hpp"
#include "xsynapse/core/note/Note.hpp"
#include <algorithm>
#include <optional>

void xsynapse::agent::Service::sync(void)
{
    const std::string preferred = xsynapse::note::slug(this->_library.defaultName());
    xsynapse::index::Indexes indexes;

    // The vaults added or removed by another process are taken into account
    for (xsynapse::vault::Vault& vault: this->_library.openAll()) {
        const auto it = std::ranges::find_if(this->_indexes, [&](const std::unique_ptr<xsynapse::index::Index>& index) {
            return index != nullptr && index->vault().root() == vault.root();
        });
        std::unique_ptr<xsynapse::index::Index> index = it != this->_indexes.end()
            ? std::move(*it) : std::make_unique<xsynapse::index::Index>(vault);
        if (this->_scan) (void)index->refresh();
        const bool first = xsynapse::note::slug(index->vault().name()) == preferred;
        indexes.insert(first ? indexes.begin() : indexes.end(), std::move(index));
    }
    this->_indexes = std::move(indexes);
}

std::vector<xsynapse::agent::Scope> xsynapse::agent::Service::scopes_(std::string_view in) const
{
    std::vector<xsynapse::agent::Scope> scopes;
    std::size_t start = 0;

    while (start < in.size()) {
        std::size_t end = in.find(',', start);
        if (end == std::string_view::npos) end = in.size();
        std::string_view word = in.substr(start, end - start);
        start = end + 1;
        while (!word.empty() && (word.front() == ' ' || word.front() == '/'))
            word.remove_prefix(1);
        while (!word.empty() && (word.back() == ' ' || word.back() == '/'))
            word.remove_suffix(1);
        if (word.empty()) continue;
        // The first part names a vault when there is one of this name, else it is a folder
        const std::string head = xsynapse::note::slug(word.substr(0, word.find('/')));
        const bool vault = std::ranges::any_of(this->_indexes, [&](const std::unique_ptr<xsynapse::index::Index>& index) {
            return xsynapse::note::slug(index->vault().name()) == head;
        });
        if (!vault) scopes.push_back({"", std::string(word)});
        else scopes.push_back({head, word.find('/') == std::string_view::npos ? std::string() : std::string(word.substr(word.find('/') + 1))});
    }
    return scopes;
}

xsynapse::agent::Located xsynapse::agent::Service::locate_(const xsynapse::agent::Actor& actor, std::string_view note,
    const xsynapse::access::Level needed) const
{
    xsynapse::agent::Located found;

    for (const std::unique_ptr<xsynapse::index::Index>& index: this->_indexes) {
        std::optional<std::string> path = index->pathOf(note);
        if (!path) path = index->resolve(note);
        if (!path) continue;
        const std::string folder = xsynapse::agent::folder_of(*path);
        // A note that may not be read is not told apart from one that does not exist
        if (!xsynapse::access::allows(actor.grant, xsynapse::access::Level::Read, index->vault().name(), folder)) continue;
        found = {index.get(), *path, folder};
        break;
    }
    if (found.index == nullptr)
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "no note " + std::string(note));
    if (!xsynapse::access::allows(actor.grant, needed, found.index->vault().name(), found.folder))
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnauthorizedCall,
            "not allowed: needs the right to " + std::string(xsynapse::access::level_name(needed)) + " in " + found.index->vault().name());
    return found;
}
