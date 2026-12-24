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
##  @file query.hpp

File Description:
##  What a search asks: mode, words, filters
\**************************************************************/

#ifndef QUERY_H
    #define QUERY_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>    // _nodiscard
    #include "../index/Index.hpp" // xsynapse::index::Filter
    #include <string_view>        // std::string_view
    #include <optional>           // std::optional
    #include <string>             // std::string
    #include <vector>             // std::vector

    //----------------------------------------------------------------//
    /* ENUM */

namespace xsynapse::search { // namespace start

enum class Mode {
    Auto,
    Exact,
    Grep,
    Fuzzy,
    Rank,
    Meaning,
    All,
};

    //----------------------------------------------------------------//
    /* STRUCT */

struct Query {
    std::vector<std::string> words;
    std::vector<std::string> phrases; // between quotes
    std::vector<std::string> excluded; // "-word"
    xsynapse::index::Filter filter; // "#tag", "in:folder"
    std::string pattern; // of "/pattern/"
    std::string text; // the words and phrases, for the meaning
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

_nodiscard xsynapse::search::Query parse_query(std::string_view text); // throws InvalidArgument: "in:" of no folder
_nodiscard std::string_view mode_name(const xsynapse::search::Mode mode);
_nodiscard std::optional<xsynapse::search::Mode> mode_from(std::string_view name);
// The mode taken for Auto: quotes, slashes, a sentence with vectors
_nodiscard xsynapse::search::Mode choose_mode(const xsynapse::search::Query& query, std::string_view text, const bool meaning);
/*
 * FTS5 query of the words. `any`: one of them is enough, the best ones have them all.
 * "" when nothing can be searched
*/
_nodiscard std::string fts_query(const xsynapse::search::Query& query, const bool any);

} // namespace end

#endif /* QUERY_H */
