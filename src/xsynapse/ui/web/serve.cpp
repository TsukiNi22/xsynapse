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
##  @file serve.cpp

File Description:
##  The loop of the server: routes, TLS, tunnels and the code shown
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/ui/web/RemoteAgents.hpp"
#include "xsynapse/ui/web/serve.hpp"
#include "xsynapse/ui/web/pages.hpp"
#include "xsynapse/ui/web/api.hpp"
#include <x/security/tls/Certificate.hpp>
#include <x/security/pairing/code.hpp>
#include <x/net/exposure/Exposure.hpp>
#include <x/net/socket/interfaces.hpp>
#include <x/security/pairing/Qr.hpp>
#include <x/web/assets/Assets.hpp>
#include <x/net/http/Server.hpp>
#include <web_pack/app_pack.hpp>
#include <x/net/http/serve.hpp>
#include <x/net/loop/Loop.hpp>
#include <functional>
#include <iostream>
#include <memory>
#include <chrono>
#include <vector>
#include <set>

static constexpr std::size_t MOST_BODY = 4 * 1024 * 1024; // a long note

// Those the certificate of the computer names
static std::vector<std::string> lan_addresses(void)
{
    const std::vector<x::net::Interface> all = x::net::interfaces();
    const std::optional<x::net::IpAddress> tailnet = x::net::tailscale_address(all);
    std::vector<std::string> addresses;

    for (const x::net::Interface& entry: x::net::lan_interfaces(all))
        addresses.push_back(entry.address.text());
    if (tailnet) addresses.push_back(tailnet->text());
    return addresses;
}

// The code, and for a way the relay cannot read the link of the Android app with its QR code
static void show_code(xsynapse::web::Gate& gate, const x::net::Exposure& exposure, const std::string& fingerprint,
    std::ostream& output)
{
    for (const x::net::Endpoint& endpoint: exposure.endpoints()) {
        if (!endpoint.endToEnd) continue;
        const std::string link = "xsynapse://" + endpoint.host + ":" + std::to_string(endpoint.port)
            + "?fp=" + x::security::fingerprint_text(fingerprint)
            + "&code=" + x::security::normalize_code(gate.code().display());
        const std::optional<x::security::Qr> qr = x::security::Qr::encode(link);
        if (qr) output << qr->terminal() << '\n';
        output << "app link: " << link << '\n';
        break;
    }
    output << "pairing code: " << gate.code().display() << " (one device)" << std::endl;
}

int xsynapse::web::serve(xsynapse::web::Site& site, const xsynapse::web::ServeOptions& chosen, std::ostream& output)
{
    const bool shared = chosen.way.has_value();
    const xsynapse::access::Way way = !shared ? xsynapse::access::Way::Local
        : xsynapse::access::way_from(x::net::exposing_name(*chosen.way)).value_or(xsynapse::access::Way::Manual);
    x::security::Certificate certificate(site.places().data / "tls");
    std::shared_ptr<x::security::Context> tls;

    if (shared) {
        certificate.load({.app = "xsynapse", .names = {}, .addresses = lan_addresses()});
        tls = std::make_shared<x::security::Context>(x::security::Context::server(certificate.identity()));
    }

    const std::string fingerprint = shared ? std::string(certificate.fingerprint()) : "";
    xsynapse::web::Gate gate(site.places(), way, fingerprint);
    xsynapse::web::RemoteAgents agents(site, way);
    x::web::Assets assets;
    x::net::Loop loop;
    x::net::Server server(loop);
    x::net::Exposure exposure(loop);
    x::net::ServerOptions options;
    std::set<std::string> shown; // endpoints already written

    assets.add(xsynapse::web::app_pack());
    assets.addLibrary();
    options.port = chosen.port;
    options.limits.body = MOST_BODY;

    // Routes
    const std::function<x::net::Response(const x::net::Request&)> api = [&site, &gate](const x::net::Request& request) {
        const std::optional<xsynapse::web::Visitor> visitor = gate.visitor(request);

        if (!visitor) return xsynapse::web::failure(403, "not allowed");
        return xsynapse::web::api_answer(site, gate, *visitor, request);
    };
    server.route("GET", "/api/*", api);
    server.route("POST", "/api/*", api);
    server.route("POST", "/mcp", [&agents](const x::net::Request& request) {return agents.answer(request);});
    if (shared) {
        options.address = "0.0.0.0";
        server.filter([&exposure](const x::net::IpAddress& peer) {return exposure.refusalOf(peer).empty();});
        server.route("POST", "/pair", [&gate](const x::net::Request& request) {return xsynapse::web::pair_answer(gate, request);});
    }
    server.fallback([&gate, &assets](const x::net::Request& request) {return xsynapse::web::page_answer(gate, assets, request);});

    // What changes while serving
    exposure.onCertificate([&exposure, &tls]() {
        const std::optional<x::net::TailnetCertificate> named = exposure.certificate();

        if (named && tls) tls->setNamed(named->name, named->identity);
    });
    exposure.onChanged([&exposure, &gate, &shown, &fingerprint, &output]() {
        bool added = false;

        for (const x::net::Endpoint& endpoint: exposure.endpoints()) {
            const std::string host = endpoint.url.substr(endpoint.url.find("//") + 2);
            gate.access().allow(host, endpoint.url);
            if (!endpoint.ip.empty()) {
                const std::string numeric = endpoint.ip + ":" + std::to_string(endpoint.port);
                gate.access().allow(numeric, "https://" + numeric);
            }
            if (!shown.insert(endpoint.url).second) continue;
            added = true;
            output << endpoint.label << ": " << endpoint.url << " (" << endpoint.reach << ")\n";
            if (!endpoint.endToEnd) output << "warning: this relay can read what is exchanged\n";
        }
        if (added) show_code(gate, exposure, fingerprint, output);
    });

    const std::function<void(void)> started = [&]() {
        gate.access().bind(server.port(), shared ? "https" : "http");
        if (!shared) {
            output << "xsynapse: http://127.0.0.1:" << server.port() << "/?ticket=" << gate.access().issueTicket()
                << "\nThe link works once. Ctrl+C stops the server." << std::endl;
            return;
        }
        output << "open over TLS, certificate " << x::security::fingerprint_short(fingerprint) << std::endl;
        gate.code().setListener([&](const std::string&) {show_code(gate, exposure, fingerprint, output);});
        exposure.start({.app = "xsynapse", .mode = *chosen.way, .port = server.port(),
            .publicHost = chosen.publicHost, .data = site.places().data});
    };
    const std::function<void(void)> tick = [&site, &gate, shared]() {
        site.tick(std::cerr);
        if (shared) (void)gate.code().refresh();
    };

    x::net::serve_until_signal(loop, server, options, started, tls, tick, std::chrono::seconds(1));
    exposure.stop();
    return OK;
}
