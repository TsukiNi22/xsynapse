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
##  @file codec.cpp

File Description:
##  Vectors kept in one signed byte by value
\**************************************************************/

#include "xsynapse/core/meaning/codec.hpp"
#include <algorithm>
#include <cstdint>
#include <cmath>

std::string xsynapse::meaning::quantize(const std::vector<float>& values, const unsigned dimensions)
{
    const std::size_t size = dimensions == 0 ? values.size() : std::min<std::size_t>(dimensions, values.size());
    std::string bytes(size, '\0');
    float biggest = 0;

    for (std::size_t i = 0; i < size; ++i)
        biggest = std::max(biggest, std::abs(values[i]));
    if (biggest == 0) return bytes;
    for (std::size_t i = 0; i < size; ++i)
        bytes[i] = static_cast<char>(static_cast<std::int8_t>(std::lround(values[i] / biggest * 127.0F)));
    return bytes;
}

double xsynapse::meaning::similarity(std::string_view first, std::string_view second)
{
    std::int64_t dot = 0;
    std::int64_t left = 0;
    std::int64_t right = 0;

    if (first.size() != second.size()) return 0;
    for (std::size_t i = 0; i < first.size(); ++i) {
        const std::int64_t a = static_cast<std::int8_t>(first[i]);
        const std::int64_t b = static_cast<std::int8_t>(second[i]);
        dot += a * b;
        left += a * a;
        right += b * b;
    }
    if (left == 0 || right == 0) return 0;
    return static_cast<double>(dot) / std::sqrt(static_cast<double>(left) * static_cast<double>(right));
}
