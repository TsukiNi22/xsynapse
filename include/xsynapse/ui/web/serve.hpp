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
##  @file serve.hpp

File Description:
##  The web server: on this computer by a ticket, or opened to paired devices
\**************************************************************/

#ifndef SERVE_H
    #define SERVE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>             // _cold
    #include "Site.hpp"                    // xsynapse::web::Site
    #include <x/net/exposure/Endpoint.hpp> // x::net::Exposing
    #include <optional>                    // std::optional
    #include <cstdint>                     // std::uint16_t
    #include <ostream>                     // std::ostream
    #include <string>                      // std::string

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::web { // namespace start

struct ServeOptions {
    std::uint16_t port = 0;              // 0: any free one
    std::optional<x::net::Exposing> way; // nullopt: this computer only
    std::string publicHost;              // of the manual way
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// Until Ctrl+C. The link or the pairing code is written to `output`
_cold int serve(xsynapse::web::Site& site, const xsynapse::web::ServeOptions& options, std::ostream& output);

} // namespace end

#endif /* SERVE_H */
