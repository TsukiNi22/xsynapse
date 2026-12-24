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
##  @file Gate.hpp

File Description:
##  Who is asking the web server: this computer by its ticket, a paired device by its cookie
\**************************************************************/

#ifndef GATE_H
    #define GATE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                       // _nodiscard
    #include "../../core/agent/Service.hpp"          // xsynapse::agent::Actor
    #include "../../core/access/rights.hpp"          // xsynapse::access::Way
    #include "../../core/vault/places.hpp"           // xsynapse::vault::Places
    #include <x/security/pairing/DeviceRegistry.hpp> // x::security::DeviceRegistry, Device
    #include <x/security/pairing/PairingCode.hpp>    // x::security::PairingCode
    #include <x/security/pairing/HostAuth.hpp>       // x::security::HostAuth
    #include <x/net/http/Request.hpp>                // x::net::Request
    #include <x/net/http/Access.hpp>                 // x::net::Access
    #include <string_view>                           // std::string_view
    #include <filesystem>                            // std::filesystem::file_time_type
    #include <optional>                              // std::optional
    #include <chrono>                                // std::chrono::steady_clock
    #include <string>                                // std::string
    #include <vector>                                // std::vector
    #include <mutex>                                 // std::mutex

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::web { // namespace start

// A request that may be answered, with what it may do
struct Visitor {
    xsynapse::agent::Actor actor;
    std::string device; // id, "": this computer
};

    //----------------------------------------------------------------//
    /* CLASS */

/*
 * A local server takes the session of its ticket only. A shared one takes paired devices only:
 * a tunnel connects from this computer, so an address says nothing
*/
class Gate {
    private:
        xsynapse::vault::Places _places;
        xsynapse::access::Way _way;
        x::net::Access _access;
        x::security::PairingCode _code;
        x::security::DeviceRegistry _registry;
        x::security::HostAuth _auth;
        std::filesystem::file_time_type _read{}; // devices.json as loaded
        std::chrono::steady_clock::time_point _wrong{}; // last wrong code of a loopback address
        std::mutex _lock;

        // ---------- Pre-Function -------- //

        void reread_(void); // a device revoked from the command line while serving
        _nodiscard std::optional<xsynapse::web::Visitor> device_(std::string_view cookie);

    public:

        // ---------- Pre-Function -------- //

        // nullopt: unknown host or page (DNS rebinding, another site), or nobody known
        _nodiscard std::optional<xsynapse::web::Visitor> visitor(const x::net::Request& request);
        // The cookie of the device paired. Throws UnauthorizedCall with the reason
        _nodiscard std::string pair(std::string_view code, std::string_view name, std::string_view address);
        _nodiscard std::vector<x::security::Device> devices(void);
        void revoke(std::string_view id); // with its rights

        // ------------ Function ---------- //

        _nodiscard inline x::net::Access& access(void) noexcept          {return this->_access;};
        _nodiscard inline x::security::PairingCode& code(void) noexcept  {return this->_code;};
        _nodiscard inline xsynapse::access::Way way(void) const noexcept {return this->_way;};

        // ---------- Constructor --------- //

        // `fingerprint`: of the certificate served, "" without TLS
        Gate(const xsynapse::vault::Places& places, const xsynapse::access::Way way, const std::string& fingerprint);
};

/* PROTOTYPE */

// A device name as sent by a client: one short line, never empty
_nodiscard std::string device_name(std::string_view name);
// The value of the cookie named by the gate
_nodiscard inline std::string device_cookie(const std::string& value, const bool secure) {return "xsynapse-device=" + value + "; HttpOnly; SameSite=Strict; Path=/; Max-Age=31536000" + (secure ? "; Secure" : "");};

} // namespace end

#endif /* GATE_H */
