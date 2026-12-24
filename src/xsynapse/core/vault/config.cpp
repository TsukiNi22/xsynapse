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
##  @file config.cpp

File Description:
##  Reading and writing of vault.toml
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsynapse/core/vault/config.hpp"
#include <x/app/settings/Document.hpp>
#include <algorithm>

static constexpr unsigned MIN_IDLE = 5;
static constexpr unsigned MAX_IDLE = 24 * 60 * 60;

std::string_view xsynapse::vault::conflicts_name(const xsynapse::vault::Conflicts conflicts)
{
    switch (conflicts) {
        case xsynapse::vault::Conflicts::Newest: return "newest";
        case xsynapse::vault::Conflicts::Ask:    return "ask";
        default:                                 return "merge";
    }
}

std::optional<xsynapse::vault::Storage> xsynapse::vault::storage_from(std::string_view name)
{
    if (name == "files") return xsynapse::vault::Storage::Files;
    if (name == "packed") return xsynapse::vault::Storage::Packed;
    return std::nullopt;
}

std::optional<xsynapse::vault::Conflicts> xsynapse::vault::conflicts_from(std::string_view name)
{
    if (name == "merge") return xsynapse::vault::Conflicts::Merge;
    if (name == "newest") return xsynapse::vault::Conflicts::Newest;
    if (name == "ask") return xsynapse::vault::Conflicts::Ask;
    return std::nullopt;
}

xsynapse::vault::VaultConfig xsynapse::vault::load_config(const std::filesystem::path& root)
{
    x::app::Document document(xsynapse::vault::config_file(root));
    xsynapse::vault::VaultConfig config;

    (void)document.load();
    config.name = document.get("name", std::string());
    config.storage = xsynapse::vault::storage_from(document.get("storage", "files")).value_or(config.storage);
    config.conflicts = xsynapse::vault::conflicts_from(document.get("sync.conflicts", "merge")).value_or(config.conflicts);
    config.autoCommit = document.get("sync.commit", config.autoCommit);
    config.idle = std::clamp(document.get("sync.idle", config.idle), MIN_IDLE, MAX_IDLE);
    return config;
}

void xsynapse::vault::save_config(const std::filesystem::path& root, const xsynapse::vault::VaultConfig& config)
{
    x::app::Document document(xsynapse::vault::config_file(root));

    (void)document.load();
    document.set("name", config.name);
    document.set("storage", xsynapse::vault::storage_name(config.storage));
    document.set("sync.conflicts", xsynapse::vault::conflicts_name(config.conflicts));
    document.set("sync.commit", config.autoCommit);
    document.set("sync.idle", config.idle);
    document.save();
}
