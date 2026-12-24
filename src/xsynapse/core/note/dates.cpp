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
##  @file dates.cpp

File Description:
##  The date of a stamp in milliseconds
\**************************************************************/

#include "xsynapse/core/note/dates.hpp"
#include <charconv>
#include <cstdint>
#include <chrono>
#include <format>

std::string xsynapse::note::stamp_date(std::string_view milliseconds)
{
    std::int64_t value = 0;
    const auto [end, error] = std::from_chars(milliseconds.data(), milliseconds.data() + milliseconds.size(), value);

    if (error != std::errc() || end != milliseconds.data() + milliseconds.size()) return std::string(milliseconds);
    const std::chrono::sys_time<std::chrono::milliseconds> time{std::chrono::milliseconds(value)};
    return std::format("{:%Y-%m-%d %H:%M}Z", std::chrono::floor<std::chrono::minutes>(time));
}
