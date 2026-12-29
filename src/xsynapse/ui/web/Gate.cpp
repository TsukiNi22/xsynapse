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
##  @file Gate.cpp

File Description:
##  Sessions of this computer, pairing codes and device cookies
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/note/format.hpp"
#include "xsynapse/core/settings/Settings.hpp"
#include "xsynapse/ui/web/Gate.hpp"
#include <x/security/crypto/bytes.hpp>
#include <x/security/crypto/hash.hpp>
#include <chrono>

static constexpr std::chrono::minutes TICKET_LIFE{10}; // the link is opened by hand
static constexpr std::chrono::seconds CODE_LIFE{300};
static constexpr std::size_t CODE_LENGTH = 9;
static constexpr std::size_t NAME_LENGTH = 40;
static constexpr int MOST_TRIES = 5;
static constexpr std::chrono::seconds TUNNEL_PAUSE{1}; // after a wrong code from this computer

// A tunnel connects from this computer: such an address names nobody
static bool is_loopback(std::string_view address)
{
    const std::string_view plain = x::security::plain_address(address);

    return plain == "::1" || plain.starts_with("127.");
}

static x::security::HostPolicy policy(const bool ban)
{
    return {.maxFailures = MOST_TRIES, .ban = ban, .banDuration = std::chrono::hours(1),
        .approval = x::security::Approval::Never, .codeFailures = MOST_TRIES};
}

std::string xsynapse::web::device_name(std::string_view name)
{
    std::string kept;

    for (const char c: name)
        if (static_cast<unsigned char>(c) >= ' ' && c != '\x7f') kept += c;
    kept.resize(xsynapse::note::cut_text(kept, NAME_LENGTH).size());
    if (kept.find_first_not_of(' ') == std::string::npos) return "device";
    return kept;
}

void xsynapse::web::Gate::reread_(void)
{
    std::error_code error;
    const std::filesystem::file_time_type written = std::filesystem::last_write_time(this->_registry.file(), error);

    if (error || written == this->_read) return;
    this->_registry.load();
    this->_read = written;
}

std::optional<xsynapse::web::Visitor> xsynapse::web::Gate::device_(std::string_view cookie)
{
    const std::size_t dot = cookie.find('.');

    if (dot == std::string_view::npos) return std::nullopt;
    this->reread_();

    const std::optional<x::security::Device> device = this->_registry.find(cookie.substr(0, dot));
    const std::optional<x::security::Bytes> secret = x::security::from_hex(cookie.substr(dot + 1));
    if (!device || device->banned || device->secret.empty() || !secret) return std::nullopt;
    if (!x::security::constant_equal(device->secret, *secret)) return std::nullopt;

    xsynapse::access::Rights rights(this->_places.config);
    rights.load();
    return xsynapse::web::Visitor{.actor = {device->name, rights.device(device->id, this->_way)}, .device = device->id};
}

std::optional<xsynapse::web::Visitor> xsynapse::web::Gate::visitor(const x::net::Request& request)
{
    const std::string_view origin = request.header("origin");
    const bool reading = request.method == "GET" || request.method == "HEAD";

    if (!this->_access.hostAllowed(request.header("host"))) return std::nullopt;
    if ((!reading || !origin.empty()) && !this->_access.originAllowed(origin)) return std::nullopt;

    const std::lock_guard<std::mutex> guard(this->_lock);
    if (this->_way != xsynapse::access::Way::Local) return this->device_(request.cookie("xsynapse-device"));
    if (!this->_access.hasSession(request.header("cookie"))) return std::nullopt;

    xsynapse::access::Rights rights(this->_places.config);
    rights.load();
    const std::string author = xsynapse::settings::load_settings(this->_places.config).author;
    return xsynapse::web::Visitor{.actor = {author,
        {rights.ceiling(xsynapse::access::Way::Local), {}, {}}}, .device = ""};
}

std::string xsynapse::web::Gate::pair(std::string_view code, std::string_view name, std::string_view address)
{
    const std::lock_guard<std::mutex> guard(this->_lock);
    const x::security::AuthAttempt attempt = {
        .serverNonce = x::security::HostAuth::nonce(),
        .clientNonce = x::security::HostAuth::nonce(),
        .device = "",
        .address = std::string(address),
    };

    // The tries of a tunnel are paced instead of banning its address, which every device behind it shares
    const bool local = is_loopback(address);
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    if (local && now - this->_wrong < TUNNEL_PAUSE)
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnauthorizedCall, "wait a second and try again");

    this->reread_();
    this->_auth.configure(policy(!local));
    const x::security::AuthDecision decision = this->_auth.verify(attempt,
        {{"method", "code"}, {"code", std::string(code)}, {"remember", true}});
    if (!decision.accepted) {
        if (local) this->_wrong = now;
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnauthorizedCall, decision.reason);
    }

    x::security::Device device;
    device.name = xsynapse::web::device_name(name);
    device.kind = "web";
    device.address = std::string(address);
    const x::app::Value admitted = this->_auth.admit(decision, device);
    if (!admitted.is_object() || !admitted.contains("secret"))
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnauthorizedCall, "device not admitted");
    return device.id + "." + admitted.at("secret").get<std::string>();
}

std::vector<x::security::Device> xsynapse::web::Gate::devices(void)
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    this->reread_();
    return this->_registry.devices();
}

void xsynapse::web::Gate::revoke(std::string_view id)
{
    const std::lock_guard<std::mutex> guard(this->_lock);
    xsynapse::access::Rights rights(this->_places.config);

    this->reread_();
    if (!this->_registry.find(id))
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "no such device: " + std::string(id));
    this->_registry.remove(id);
    rights.load();
    rights.removeDevice(id);
    rights.save();
}

xsynapse::web::Gate::Gate(const xsynapse::vault::Places& places, const xsynapse::access::Way way, const std::string& fingerprint)
: _places{places}, _way{way}, _access{"xsynapse-session", std::chrono::duration_cast<std::chrono::seconds>(TICKET_LIFE)},
_code{CODE_LENGTH, CODE_LIFE}, _registry{places.data / "pairing"},
_auth{"xsynapse", _code, _registry, fingerprint, policy(true)}
{
    this->_registry.load();
}
