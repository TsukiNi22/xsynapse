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
##  @file gpu.cpp

File Description:
##  Video memory told by the amdgpu driver
\**************************************************************/

#include "xsynapse/platform/gpu.hpp"
#include <filesystem>
#include <algorithm>
#include <fstream>

static std::uint64_t value_of(const std::filesystem::path& file)
{
    std::ifstream stream(file);
    std::uint64_t value = 0;

    return (stream >> value) ? value : 0;
}

std::uint64_t xsynapse::platform::card_free_memory(void)
{
    std::error_code error;
    std::uint64_t most = 0;

    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator("/sys/class/drm", error)) {
        const std::filesystem::path device = entry.path() / "device";
        const std::uint64_t total = value_of(device / "mem_info_vram_total");
        const std::uint64_t used = value_of(device / "mem_info_vram_used");
        if (total > used) most = std::max(most, (total - used) / (1024 * 1024));
    }
    return most;
}
