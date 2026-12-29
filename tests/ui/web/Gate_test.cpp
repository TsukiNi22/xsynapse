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
##  @file Gate_test.cpp

File Description:
##  Who the gate lets in, locally and when shared
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/ui/web/Gate.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <thread>
#include <chrono>

static x::net::Request request(const std::string& method, const std::string& host, const std::string& cookie = "",
    const std::string& origin = "")
{
    x::net::Request made;

    made.method = method;
    made.path = "/api/state";
    made.headers["host"] = host;
    if (!cookie.empty()) made.headers["cookie"] = cookie;
    if (!origin.empty()) made.headers["origin"] = origin;
    return made;
}

TEST(Gate, LocalTakesTheSessionOfTheTicketOnce)
{
    const xsynapse::test::World world;
    xsynapse::web::Gate gate(world.places(), xsynapse::access::Way::Local, "");
    gate.access().bind(8080);
    const std::string ticket = gate.access().issueTicket();
    const std::optional<std::string> session = gate.access().redeem(ticket);

    ASSERT_TRUE(session);
    EXPECT_FALSE(gate.access().redeem(ticket));
    const std::string cookie = "xsynapse-session=" + *session;
    const std::optional<xsynapse::web::Visitor> visitor = gate.visitor(request("GET", "127.0.0.1:8080", cookie));
    ASSERT_TRUE(visitor);
    EXPECT_TRUE(visitor->device.empty());
    EXPECT_EQ(visitor->actor.grant.level, xsynapse::access::Level::Admin);
    EXPECT_FALSE(gate.visitor(request("GET", "127.0.0.1:8080")));
    EXPECT_FALSE(gate.visitor(request("GET", "evil.example:8080", cookie)));
    // A change needs the page it comes from
    EXPECT_FALSE(gate.visitor(request("POST", "127.0.0.1:8080", cookie)));
    EXPECT_FALSE(gate.visitor(request("POST", "127.0.0.1:8080", cookie, "http://evil.example")));
    EXPECT_TRUE(gate.visitor(request("POST", "127.0.0.1:8080", cookie, "http://127.0.0.1:8080")));
}

TEST(Gate, SharedTakesPairedDevicesOnly)
{
    const xsynapse::test::World world;
    xsynapse::web::Gate gate(world.places(), xsynapse::access::Way::Lan, "fingerprint");
    gate.access().allow("10.0.0.2:47610", "https://10.0.0.2:47610");
    const std::string session = gate.access().openSession();

    EXPECT_FALSE(gate.visitor(request("GET", "10.0.0.2:47610", "xsynapse-session=" + session)));
    EXPECT_THROW((void)gate.pair("000000000", "phone", "10.0.0.5"), utils::exception::IException);

    const std::string secret = gate.pair(gate.code().display(), "phone", "10.0.0.5");
    const std::string cookie = "xsynapse-device=" + secret;
    const std::optional<xsynapse::web::Visitor> visitor = gate.visitor(request("GET", "10.0.0.2:47610", cookie));
    ASSERT_TRUE(visitor);
    EXPECT_FALSE(visitor->device.empty());
    EXPECT_EQ(visitor->actor.grant.level, xsynapse::access::Level::Edit);
    EXPECT_FALSE(gate.visitor(request("GET", "10.0.0.2:47610", cookie + "0")));

    gate.revoke(visitor->device);
    EXPECT_FALSE(gate.visitor(request("GET", "10.0.0.2:47610", cookie)));
    EXPECT_THROW(gate.revoke("nobody"), utils::exception::IException);
}

TEST(Gate, LoopbackPeersArePaced)
{
    const xsynapse::test::World world;
    xsynapse::web::Gate gate(world.places(), xsynapse::access::Way::Lan, "fingerprint");

    for (const char* const address: {"127.0.0.1", "::1", "::ffff:127.0.0.1", "127.0.0.1", "127.0.0.1"}) {
        EXPECT_THROW((void)gate.pair("000000000", "phone", address), utils::exception::IException);
        // Too soon after a wrong code, whatever is typed
        EXPECT_THROW((void)gate.pair(gate.code().display(), "phone", address), utils::exception::IException);
        std::this_thread::sleep_for(std::chrono::milliseconds(1100));
    }
    EXPECT_FALSE(gate.pair(gate.code().display(), "phone", "127.0.0.1").empty());
}

TEST(Gate, DeviceNameIsOneShortLine)
{
    EXPECT_EQ(xsynapse::web::device_name("Phone\nAndroid"), "PhoneAndroid");
    EXPECT_EQ(xsynapse::web::device_name("\t\n"), "device");
    EXPECT_EQ(xsynapse::web::device_name(std::string(100, 'a')).size(), 40u);
    // 39 bytes then a character of 2: left out whole
    EXPECT_EQ(xsynapse::web::device_name(std::string(39, 'a') + "\xC3\xA9"), std::string(39, 'a'));
}
