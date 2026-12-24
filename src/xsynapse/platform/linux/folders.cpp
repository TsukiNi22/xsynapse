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
##  @file folders.cpp

File Description:
##  Folders of the settings on Linux
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsynapse/platform/folders.hpp"

std::filesystem::path xsynapse::platform::config_folder(const std::filesystem::path& home, const x::app::Environment& environment)
{
    const std::optional<std::string> config = environment("XDG_CONFIG_HOME");

    return config ? std::filesystem::path(*config) : home / ".config";
}

// xstyle: ignore-next CPP-SINGLE-STATEMENT (one implementation by platform)
std::filesystem::path xsynapse::platform::opencode_folder(const std::filesystem::path&, const std::filesystem::path& config)
{
    return config / "opencode";
}

// xstyle: ignore-next CPP-SINGLE-STATEMENT (one implementation by platform)
std::filesystem::path xsynapse::platform::goose_folder(const std::filesystem::path& config)
{
    return config / "goose";
}

// xstyle: ignore-next CPP-SINGLE-STATEMENT (one implementation by platform)
std::filesystem::path xsynapse::platform::goose_file(const std::filesystem::path& folder)
{
    return folder / "config.yaml";
}
