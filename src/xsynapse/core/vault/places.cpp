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
##  @file places.cpp

File Description:
##  Folders of the application, checks of the paths
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/vault/places.hpp"
#include "xsynapse/core/note/Note.hpp"
#include <x/app/paths/Paths.hpp>
#include <x/app/text.hpp>
#include <algorithm>

static constexpr std::size_t MAX_FOLDER = 200; // bytes of a folder path

xsynapse::vault::Places xsynapse::vault::default_places(void)
{
    const x::app::Paths paths("xsynapse");

    return {.config = paths.config(), .data = paths.data(), .cache = paths.cache()};
}

std::string xsynapse::vault::utf8(const std::filesystem::path& path)
{
    const std::u8string text = path.generic_u8string();

    return std::string(text.begin(), text.end());
}

static bool reserved(std::string_view part)
{
    // Hidden folders hold settings, "*.parts" holds the big details
    return part.starts_with('.') || part.ends_with(".parts") || part.ends_with('.') || part.ends_with(' ')
        || x::app::is_reserved_name(part)
        || part.find_first_of("\\:*?\"<>|") != std::string_view::npos
        || std::ranges::any_of(part, [](const char c) {return static_cast<unsigned char>(c) < 0x20;});
}

std::string xsynapse::vault::safe_folder(std::string_view folder)
{
    std::string result;
    std::size_t start = 0;

    while (!folder.empty() && folder.back() == '/')
        folder.remove_suffix(1);
    const bool absolute = folder.starts_with('/');
    while (start < folder.size()) {
        std::size_t end = folder.find('/', start);
        if (end == std::string_view::npos) end = folder.size();
        const std::string_view part = folder.substr(start, end - start);
        if (absolute || part.empty() || reserved(part) || folder.size() > MAX_FOLDER)
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
                "not a folder of the vault: " + std::string(folder));
        if (!result.empty()) result += '/';
        result += part;
        start = end + 1;
    }
    return result;
}

std::filesystem::path xsynapse::vault::inside(const std::filesystem::path& root, const std::filesystem::path& relative)
{
    const std::filesystem::path base = std::filesystem::weakly_canonical(root);
    const std::filesystem::path target = std::filesystem::weakly_canonical(base / relative);
    const std::filesystem::path rest = target.lexically_relative(base);

    if (relative.is_absolute() || rest.empty() || *rest.begin() == "..")
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnauthorizedCall,
            "outside the vault: " + xsynapse::vault::utf8(relative));
    return target;
}
