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
##  @file grep.cpp

File Description:
##  Calls of PCRE2
\**************************************************************/

// xstyle: ignore-file CPP-SINGLE-STATEMENT
// The one-liners stay here: the header does not include pcre2.h
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/search/grep.hpp"
#include <cstdint>
#include <string>

#define PCRE2_CODE_UNIT_WIDTH 8
#include <pcre2.h>

static constexpr std::uint32_t MATCH_LIMIT = 200000; // steps of one match
static constexpr std::uint32_t DEPTH_LIMIT = 2000;

void xsynapse::search::Pattern::Free::operator()(pcre2_real_code_8* code) const noexcept
{
    pcre2_code_free(code);
}

void xsynapse::search::Pattern::Free::operator()(pcre2_real_match_data_8* data) const noexcept
{
    pcre2_match_data_free(data);
}

void xsynapse::search::Pattern::Free::operator()(pcre2_real_match_context_8* context) const noexcept
{
    pcre2_match_context_free(context);
}

std::size_t xsynapse::search::Pattern::find(std::string_view text, const std::size_t from) const
{
    if (from > text.size()) return std::string_view::npos;

    const int result = pcre2_match(this->_code.get(), reinterpret_cast<PCRE2_SPTR>(text.data() == nullptr ? "" : text.data()),
        text.size(), from, 0, this->_data.get(), this->_context.get());
    // No match, or a limit reached: this text is not a hit
    if (result < 0) return std::string_view::npos;
    return pcre2_get_ovector_pointer(this->_data.get())[0];
}

std::size_t xsynapse::search::Pattern::count(std::string_view text, const std::size_t most) const
{
    std::size_t count = 0;
    std::size_t from = 0;

    while (count < most) {
        const std::size_t at = this->find(text, from);
        if (at == std::string_view::npos) break;
        ++count;
        const std::size_t end = pcre2_get_ovector_pointer(this->_data.get())[1];
        // An empty match would be found again: go on after the character
        from = end > at ? end : at + 1;
        while (from < text.size() && (static_cast<unsigned char>(text[from]) & 0xc0) == 0x80)
            ++from;
    }
    return count;
}

xsynapse::search::Pattern::Pattern(std::string_view pattern)
: _code{nullptr}, _data{nullptr}, _context{nullptr}
{
    int error = 0;
    PCRE2_SIZE offset = 0;

    this->_code.reset(pcre2_compile(reinterpret_cast<PCRE2_SPTR>(pattern.data()), pattern.size(),
        PCRE2_UTF | PCRE2_CASELESS | PCRE2_MULTILINE | PCRE2_MATCH_INVALID_UTF, &error, &offset, nullptr));
    if (this->_code == nullptr) {
        PCRE2_UCHAR reason[128] = {};
        (void)pcre2_get_error_message(error, reason, sizeof(reason));
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "pattern, at " + std::to_string(offset) + ": " + reinterpret_cast<const char*>(reason));
    }
    this->_data.reset(pcre2_match_data_create_from_pattern(this->_code.get(), nullptr));
    this->_context.reset(pcre2_match_context_create(nullptr));
    (void)pcre2_set_match_limit(this->_context.get(), MATCH_LIMIT);
    (void)pcre2_set_depth_limit(this->_context.get(), DEPTH_LIMIT);
}
