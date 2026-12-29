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
##  @file meaning_test.cpp

File Description:
##  Tests of the vectors, with a model made of words
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/meaning/HttpEmbedder.hpp"
#include "xsynapse/core/meaning/profiles.hpp"
#include "xsynapse/core/meaning/meaning.hpp"
#include "xsynapse/core/meaning/codec.hpp"
#include "xsynapse/core/agent/Service.hpp"
#include "support.hpp"
#include <x/net/socket/Socket.hpp>
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <vector>
#include <atomic>
#include <chrono>
#include <memory>
#include <thread>

// One value by subject: "car" and "vehicle" mean the same here
class Subjects: public xsynapse::meaning::IEmbedder {
    private:
        std::size_t _asked = 0; // texts given to the model

    public:

        std::vector<std::vector<float>> embed(const std::vector<std::string>& texts) override
        {
            std::vector<std::vector<float>> vectors;

            for (const std::string& text: texts) {
                const bool road = text.find("car") != std::string::npos || text.find("vehicle") != std::string::npos;
                vectors.push_back(road ? std::vector<float>{1.0F, 0.0F} : std::vector<float>{0.0F, 1.0F});
            }
            this->_asked += texts.size();
            return vectors;
        };

        std::string key(void) const override     {return "subjects@0";};
        unsigned dimensions(void) const override {return 0;};
        std::size_t asked(void) const            {return this->_asked;};
};

// One exchange of a model server on this computer: gives the request it got, answers `status` and `body`
static std::string served(x::net::Socket& listener, const std::string& status, const std::string& body)
{
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    const std::string answer = "HTTP/1.1 " + status + "\r\nContent-Length: " + std::to_string(body.size())
        + "\r\nConnection: close\r\n\r\n" + body;
    std::optional<x::net::Socket> client;
    std::string request;
    std::size_t written = 0;
    x::net::Peer peer;

    while (!client && std::chrono::steady_clock::now() < deadline) {
        client = listener.accept(peer);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    while (client && request.find("\"input\"") == std::string::npos && std::chrono::steady_clock::now() < deadline) {
        if (client->read(request) == x::net::Io::Gone) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    if (client) (void)client->write(answer, written);
    return request;
}

// Accepts, answers once `wanted` is set: true when the caller closed the connection after that
static bool served_late(x::net::Socket& listener, const std::atomic<bool>& wanted)
{
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    const std::string answer = "HTTP/1.1 200 OK\r\nContent-Length: 2\r\nConnection: close\r\n\r\n{}";
    std::optional<x::net::Socket> client;
    std::string request;
    std::size_t written = 0;
    x::net::Peer peer;

    while (!client && std::chrono::steady_clock::now() < deadline) {
        client = listener.accept(peer);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    while (client && !wanted && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    if (client) (void)client->write(answer, written);
    while (client && std::chrono::steady_clock::now() < deadline) {
        if (client->read(request) == x::net::Io::Gone) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return false;
}

TEST(Codec, KeepsTheDirection)
{
    const std::string east = xsynapse::meaning::quantize({1.0F, 0.0F, 0.0F}, 0);
    const std::string north = xsynapse::meaning::quantize({0.0F, 0.02F, 0.0F}, 0);

    EXPECT_NEAR(xsynapse::meaning::similarity(east, east), 1.0, 1e-9);
    EXPECT_NEAR(xsynapse::meaning::similarity(east, north), 0.0, 1e-9);
    EXPECT_EQ(xsynapse::meaning::quantize({1.0F, 1.0F, 1.0F}, 2).size(), 2u);
    EXPECT_EQ(xsynapse::meaning::similarity(east, xsynapse::meaning::quantize({1.0F}, 0)), 0.0);
    EXPECT_EQ(xsynapse::meaning::similarity(east, xsynapse::meaning::quantize({0.0F, 0.0F, 0.0F}, 0)), 0.0);
}

TEST(Server, TellsWhatStaysOnThisComputer)
{
    EXPECT_TRUE(xsynapse::meaning::is_local("http://127.0.0.1:11434"));
    EXPECT_TRUE(xsynapse::meaning::is_local("http://localhost/v1"));
    EXPECT_TRUE(xsynapse::meaning::is_local("http://[::1]:8080"));
    EXPECT_FALSE(xsynapse::meaning::is_local("https://example.org"));
    EXPECT_FALSE(xsynapse::meaning::is_local("http://127.0.0.1.example.org"));
    EXPECT_FALSE(xsynapse::meaning::is_local("http://127.0.0.1@example.org"));
    EXPECT_FALSE(xsynapse::meaning::is_local("http://localhost.example.org:80"));
}

TEST(Server, NeedsAgreementForAnotherComputer)
{
    xsynapse::settings::Vectors settings;

    settings.model = "m";
    EXPECT_EQ(xsynapse::meaning::embedder_of(settings), nullptr);
    settings.enabled = true;
    EXPECT_NE(xsynapse::meaning::embedder_of(settings), nullptr);
    settings.url = "https://example.org";
    EXPECT_THROW((void)xsynapse::meaning::embedder_of(settings), utils::exception::IException);
    settings.remote = true;
    EXPECT_NE(xsynapse::meaning::embedder_of(settings), nullptr);
}

TEST(Server, SpeaksBothShapes)
{
    xsynapse::settings::Vectors settings;

    EXPECT_EQ(xsynapse::meaning::endpoint(settings), "http://127.0.0.1:11434/api/embed");
    settings.api = "openai";
    settings.url = "http://127.0.0.1:8080/v1/";
    EXPECT_EQ(xsynapse::meaning::endpoint(settings), "http://127.0.0.1:8080/v1/embeddings");
    EXPECT_EQ(xsynapse::meaning::read_answer("ollama", R"({"embeddings":[[1,0]]})", 1).front().size(), 2u);
    EXPECT_EQ(xsynapse::meaning::read_answer("openai", R"({"data":[{"embedding":[1,0,0]}]})", 1).front().size(), 3u);
    EXPECT_THROW((void)xsynapse::meaning::read_answer("ollama", "<html>", 1), utils::exception::IException);
    EXPECT_THROW((void)xsynapse::meaning::read_answer("ollama", R"({"embeddings":[]})", 1), utils::exception::IException);
}

TEST(Server, AsksThroughItsPoster)
{
    xsynapse::settings::Vectors settings;
    std::string sent;

    settings.model = "m";
    xsynapse::meaning::HttpEmbedder embedder(settings, [&sent](const std::string&, const std::string& body) {
        sent = body;
        return std::string(R"({"embeddings":[[0.5,0.5]]})");
    });
    EXPECT_EQ(embedder.embed({"hello"}).size(), 1u);
    EXPECT_NE(sent.find("\"hello\""), std::string::npos);
    EXPECT_EQ(embedder.key(), "m@0");
}

TEST(Profiles, FollowTheVideoMemory)
{
    EXPECT_EQ(xsynapse::meaning::recommended(0).name, "small");
    EXPECT_EQ(xsynapse::meaning::recommended(8000).name, "gpu");
    // The default comes from the library of Ollama, a community build is only taken when asked
    EXPECT_EQ(xsynapse::meaning::recommended(0).model.find("hf.co/"), std::string::npos);
    EXPECT_EQ(xsynapse::meaning::profile_named("tiny").model.find("hf.co/"), 0u);
    EXPECT_THROW((void)xsynapse::meaning::profile_named("huge"), utils::exception::IException);
}

TEST(Meaning, AsksOnlyWhatChanged)
{
    xsynapse::test::World world;
    (void)world.note("", "Road", "the car is red");
    (void)world.note("", "Food", "bread and butter");
    xsynapse::index::Index index(world.vault());
    Subjects model;

    (void)index.refresh();
    EXPECT_EQ(xsynapse::meaning::fill(index, model, 100), 2u);
    EXPECT_EQ(xsynapse::meaning::fill(index, model, 100), 0u);
    (void)world.note("", "Third", "one more vehicle");
    (void)index.refresh();
    EXPECT_EQ(xsynapse::meaning::fill(index, model, 100), 1u);
    EXPECT_EQ(model.asked(), 3u);
}

TEST(Meaning, FindsWhatSharesNoWord)
{
    xsynapse::test::World world;
    (void)world.note("", "Road", "the car is red");
    (void)world.note("", "Food", "bread and butter");
    xsynapse::agent::Service service(world.library());
    const xsynapse::agent::Actor actor;

    service.setEmbedder(std::make_shared<Subjects>());
    const std::string hits = service.find(actor, {.query = "vehicle", .mode = "meaning", .in = ""});
    EXPECT_NE(hits.find("Road"), std::string::npos) << hits;
    EXPECT_EQ(hits.find("Food"), std::string::npos) << hits;
}

TEST(HttpEmbedder, ARequestNobodyWaitsForIsNotMade)
{
    const xsynapse::test::World world;
    const xsynapse::meaning::Poster post = xsynapse::meaning::http_post([](void) {return true;});

    EXPECT_THROW((void)post("http://127.0.0.1:1/api/embed", "{}"), utils::exception::IException);
}

TEST(HttpEmbedder, PostsJsonAndGivesTheAnswerBack)
{
    x::net::Socket listener = x::net::Socket::listen("127.0.0.1", 0);
    const std::string url = "http://127.0.0.1:" + std::to_string(listener.port()) + "/api/embed";
    std::string request;
    std::jthread server([&](void) {request = served(listener, "200 OK", "{}");});

    EXPECT_EQ(xsynapse::meaning::http_post()(url, "{\"input\":[]}"), "{}");
    server.join();
    EXPECT_NE(request.find("POST /api/embed"), std::string::npos) << request;
    EXPECT_NE(request.find("application/json"), std::string::npos) << request;
}

TEST(HttpEmbedder, SaysWhatTheServerRefused)
{
    x::net::Socket listener = x::net::Socket::listen("127.0.0.1", 0);
    const std::string url = "http://127.0.0.1:" + std::to_string(listener.port()) + "/api/embed";
    const std::jthread server([&](void) {(void)served(listener, "404 Not Found", "model not found");});

    try {
        (void)xsynapse::meaning::http_post()(url, "{\"input\":[]}");
        FAIL() << "a refusal is an error";
    } catch (const utils::exception::IException& error) {
        EXPECT_NE(std::string(error.info()).find("model not found"), std::string::npos) << error.info();
    }
}

TEST(HttpEmbedder, ASilentServerIsGivenUp)
{
    x::net::Socket listener = x::net::Socket::listen("127.0.0.1", 0);
    const std::string url = "http://127.0.0.1:" + std::to_string(listener.port()) + "/api/embed";
    std::atomic<int> asked = 0;
    std::atomic<bool> givenUp = false;
    bool over = false;
    // Answers only once given up, then waits: the request left behind has to end before the test does
    std::jthread server([&](void) {over = served_late(listener, givenUp);});
    const xsynapse::meaning::Poster post = xsynapse::meaning::http_post([&asked](void) {return ++asked > 2;});

    EXPECT_THROW((void)post(url, "{\"input\":[]}"), utils::exception::IException);
    givenUp = true;
    server.join();
    EXPECT_TRUE(over);
}
