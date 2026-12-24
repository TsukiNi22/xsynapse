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
##  @file pages.hpp

File Description:
##  The routes outside /api/: the pages, the ticket and the pairing
\**************************************************************/

#ifndef PAGES_H
    #define PAGES_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "Gate.hpp"                 // xsynapse::web::Gate
    #include <x/net/http/Response.hpp>  // x::net::Response
    #include <x/web/assets/Assets.hpp>  // x::web::Assets
    #include <x/net/http/Request.hpp>   // x::net::Request

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xsynapse::web { // namespace start

// The ticket of the local link, then the files: without a session only those of the pairing page
_nodiscard x::net::Response page_answer(xsynapse::web::Gate& gate, const x::web::Assets& assets,
    const x::net::Request& request);
// {code, name}: the cookie of the new device, 403 with the reason
_nodiscard x::net::Response pair_answer(xsynapse::web::Gate& gate, const x::net::Request& request);

} // namespace end

#endif /* PAGES_H */
