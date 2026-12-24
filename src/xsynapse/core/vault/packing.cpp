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
##  @file packing.cpp

File Description:
##  zstd frames
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/vault/packing.hpp"
#include <zstd.h>

static constexpr int LEVEL = 3; // speed before space

std::string xsynapse::vault::pack(std::string_view text)
{
    std::string frame(ZSTD_compressBound(text.size()), '\0');
    const std::size_t size = ZSTD_compress(frame.data(), frame.size(), text.data(), text.size(), LEVEL);

    if (ZSTD_isError(size))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, ZSTD_getErrorName(size));
    frame.resize(size);
    return frame;
}

std::string xsynapse::vault::unpack(std::string_view frame, const std::size_t limit)
{
    const unsigned long long expected = ZSTD_getFrameContentSize(frame.data(), frame.size());

    if (expected == ZSTD_CONTENTSIZE_ERROR || expected == ZSTD_CONTENTSIZE_UNKNOWN || expected > limit)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "not a packed detail, or too large");

    std::string text(static_cast<std::size_t>(expected), '\0');
    const std::size_t size = ZSTD_decompress(text.data(), text.size(), frame.data(), frame.size());
    if (ZSTD_isError(size) || size != expected)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "damaged packed detail");
    return text;
}
