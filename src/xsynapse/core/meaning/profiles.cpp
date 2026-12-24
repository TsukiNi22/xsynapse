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
##  @file profiles.cpp

File Description:
##  The models proposed, by what the computer has
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/meaning/profiles.hpp"
#include "xsynapse/platform/gpu.hpp"
#include <x/app/process/Command.hpp>
#include <x/app/doctor/Doctor.hpp>
#include <algorithm>
#include <cstdlib>
#include <sstream>

const std::vector<xsynapse::meaning::Profile>& xsynapse::meaning::profiles(void)
{
    static const std::vector<xsynapse::meaning::Profile> PROFILES = {
        {.name = "small", .model = "granite-embedding:278m", .size = "about 560 MB", .licence = "Apache 2.0",
            .source = "ollama.com/library/granite-embedding"},
        {.name = "gpu", .model = "qwen3-embedding:0.6b", .size = "about 640 MB", .licence = "Apache 2.0",
            .source = "ollama.com/library/qwen3-embedding", .dimensions = 256},
        // Never recommended: no official page says that this build loads in Ollama
        {.name = "tiny", .model = "hf.co/mykor/granite-embedding-97m-multilingual-r2-GGUF:Q8_0", .size = "about 115 MB",
            .licence = "Apache 2.0", .source = "huggingface.co, community build of ibm-granite/granite-embedding-97m-multilingual-r2"},
    };

    return PROFILES;
}

const xsynapse::meaning::Profile& xsynapse::meaning::profile_named(std::string_view name)
{
    for (const xsynapse::meaning::Profile& profile: xsynapse::meaning::profiles())
        if (profile.name == name) return profile;
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "profiles: small, gpu or tiny");
}

std::uint64_t xsynapse::meaning::free_video_memory(void)
{
    std::uint64_t most = xsynapse::platform::card_free_memory();

    if (!x::app::find_program("nvidia-smi")) return most;
    const x::app::CommandResult result = x::app::run_command("nvidia-smi",
        {"--query-gpu=memory.free", "--format=csv,noheader,nounits"});
    if (result.code != 0) return most;
    std::istringstream lines(result.output);
    std::string line;
    // One line by card
    while (std::getline(lines, line))
        most = std::max<std::uint64_t>(most, std::strtoull(line.c_str(), nullptr, 10));
    return most;
}
