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
##  @file grep.hpp

File Description:
##  A bounded regular expression (PCRE2)
\**************************************************************/

#ifndef GREP_H
    #define GREP_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <cstddef>          // std::size_t
    #include <memory>           // std::unique_ptr

struct pcre2_real_code_8;
struct pcre2_real_match_data_8;
struct pcre2_real_match_context_8;

    //----------------------------------------------------------------//
    /* CLASS */

namespace xsynapse::search { // namespace start

// Case ignored, one line is '^' to '$'. A pattern that runs too long stops matching
class Pattern {
    private:
        struct Free {
            void operator()(pcre2_real_code_8* code) const noexcept;
            void operator()(pcre2_real_match_data_8* data) const noexcept;
            void operator()(pcre2_real_match_context_8* context) const noexcept;
        };
        std::unique_ptr<pcre2_real_code_8, Free> _code;
        std::unique_ptr<pcre2_real_match_data_8, Free> _data;
        std::unique_ptr<pcre2_real_match_context_8, Free> _context;

    public:

        // ---------- Pre-Function -------- //

        _nodiscard std::size_t find(std::string_view text, const std::size_t from = 0) const; // npos: no match
        _nodiscard std::size_t count(std::string_view text, const std::size_t most = 10) const;

        // ---------- Constructor --------- //

        explicit Pattern(std::string_view pattern); // throws InvalidArgument with the reason
};

} // namespace end

#endif /* GREP_H */
