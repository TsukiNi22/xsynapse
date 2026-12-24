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
#include <gtest/gtest.h>
#include <string>
#include <vector>
#include <memory>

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
    const xsynapse::test::World world;
    xsynapse::settings::Vectors settings;

    settings.model = "m";
    EXPECT_EQ(xsynapse::meaning::embedder_of(settings, world.places().cache), nullptr);
    settings.enabled = true;
    EXPECT_NE(xsynapse::meaning::embedder_of(settings, world.places().cache), nullptr);
    settings.url = "https://example.org";
    EXPECT_THROW((void)xsynapse::meaning::embedder_of(settings, world.places().cache), utils::exception::IException);
    settings.remote = true;
    EXPECT_NE(xsynapse::meaning::embedder_of(settings, world.places().cache), nullptr);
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
    const xsynapse::meaning::Poster post = xsynapse::meaning::curl_post(world.path("cache"), [](void) {return true;});

    EXPECT_THROW((void)post("http://127.0.0.1:1/api/embed", "{}"), utils::exception::IException);
}
