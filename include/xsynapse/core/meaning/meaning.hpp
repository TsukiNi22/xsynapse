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
##  @file meaning.hpp

File Description:
##  Vectors of the sections and search by meaning
\**************************************************************/

#ifndef MEANING_H
    #define MEANING_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../settings/Settings.hpp" // xsynapse::settings::Vectors
    #include "../search/search.hpp"     // xsynapse::search::Ranker
    #include "../index/Index.hpp"       // xsynapse::index::Index
    #include "IEmbedder.hpp"            // xsynapse::meaning::IEmbedder
    #include <functional>               // std::function
    #include <filesystem>               // std::filesystem::path
    #include <cstddef>                  // std::size_t
    #include <memory>                   // std::shared_ptr

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xsynapse::meaning { // namespace start

/*
 * Gives a vector to at most `most` sections that have none for this model, only new and
 * changed ones being asked. Returns how many
*/
std::size_t fill(xsynapse::index::Index& index, xsynapse::meaning::IEmbedder& embedder, const std::size_t most);
// The sections closest to a question
_nodiscard xsynapse::search::Ranker ranker(std::shared_ptr<xsynapse::meaning::IEmbedder> embedder);
/*
 * The server of the settings, nullptr when search by meaning is off.
 * Throws UnauthorizedCall: the server is another computer and vectors.remote does not agree to it.
 * `cancelled`: of curl_post
*/
_nodiscard std::shared_ptr<xsynapse::meaning::IEmbedder> embedder_of(const xsynapse::settings::Vectors& settings,
    const std::filesystem::path& cache, std::function<bool(void)> cancelled = {});

} // namespace end

#endif /* MEANING_H */
