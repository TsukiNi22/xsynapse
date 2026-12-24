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
##  @file search.hpp

File Description:
##  Search over one or several indexes, in every mode
\**************************************************************/

#ifndef SEARCH_H
    #define SEARCH_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>    // _nodiscard
    #include "../index/Index.hpp" // xsynapse::index::Index
    #include "query.hpp"          // xsynapse::search::Mode
    #include <string_view>        // std::string_view
    #include <functional>         // std::function
    #include <string>             // std::string
    #include <vector>             // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::search { // namespace start

struct Hit {
    std::string vault;
    std::string id; // of the note
    std::string path;
    std::string title;
    unsigned number = 0; // of the section
    std::string section; // its name
    std::string summary; // one line
    double score = 0;
};

struct Options {
    xsynapse::search::Mode mode = xsynapse::search::Mode::Auto;
    std::vector<std::string> folders = {}; // added to the ones of the query
    std::size_t most = 5;
};

struct Results {
    std::vector<xsynapse::search::Hit> hits; // best first
    xsynapse::search::Mode used = xsynapse::search::Mode::Rank;
    std::vector<std::string> warnings; // ex: the model server did not answer
};

    //----------------------------------------------------------------//
    /* TYPEDEF */

// Sections closest to a text by meaning, best first; empty function: no vectors
using Ranker = std::function<std::vector<xsynapse::index::Scored>(const xsynapse::index::Index&, const std::string&, const xsynapse::index::Filter&, const std::size_t)>;

    //----------------------------------------------------------------//
    /* PROTOTYPE */

_nodiscard xsynapse::search::Results search(const std::vector<const xsynapse::index::Index*>& indexes, std::string_view text,
    const xsynapse::search::Options& options = {}, const xsynapse::search::Ranker& meaning = {});
// Line of the section that answers best, cut to `length` characters
_nodiscard std::string summary_of(const xsynapse::index::SectionRow& section, const std::vector<std::string>& words, const std::size_t length = 90);

} // namespace end

#endif /* SEARCH_H */
