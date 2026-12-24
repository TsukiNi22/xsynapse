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
##  @file payload.hpp

File Description:
##  What the page is sent, limited to what the visitor may read
\**************************************************************/

#ifndef PAYLOAD_H
    #define PAYLOAD_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../../core/agent/Service.hpp" // xsynapse::agent::Actor
    #include "../../core/search/search.hpp" // xsynapse::search::Results
    #include "../../core/graph/graph.hpp"   // xsynapse::graph::View
    #include "../../core/index/Index.hpp"   // xsynapse::index::Index, Indexes
    #include <x/app/settings/access.hpp>    // x::app::Value
    #include <string_view>                  // std::string_view
    #include <string>                       // std::string

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xsynapse::web { // namespace start

// Vaults, folders and notes, the tags of those notes
_nodiscard x::app::Value tree_value(const xsynapse::index::Indexes& indexes, const xsynapse::agent::Actor& actor);
// A note with its links and backlinks. Its source only for who may edit it
_nodiscard x::app::Value note_value(const xsynapse::index::Index& index, std::string_view path, const xsynapse::agent::Actor& actor);
_nodiscard x::app::Value hits_value(const xsynapse::search::Results& results);
// Placed by the layout, in 2 or 3 dimensions
_nodiscard x::app::Value graph_value(const xsynapse::index::Indexes& indexes, const xsynapse::graph::View& view,
    const xsynapse::agent::Actor& actor, const unsigned dimensions);

} // namespace end

#endif /* PAYLOAD_H */
