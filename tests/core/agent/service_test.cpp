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
##  @file service_test.cpp

File Description:
##  Tests of find, read, write, links and list
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/agent/Service.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <string>
#include <vector>

using xsynapse::access::Level;

// The id of "ok k3f9.1"
static std::string id_of(const std::string& written)
{
    return written.substr(3, written.find('.') - 3);
}

TEST(Service, WritesThenFindsThenReads)
{
    xsynapse::test::World world;
    xsynapse::agent::Service service(world.library());
    xsynapse::agent::Session session;
    const xsynapse::agent::Actor actor;

    const std::string written = service.write(session, actor,
        {.text = "# Kill by PID #shell\n== rule\nsignal: exact PID\n++\nnever by name", .ref = "", .in = "tools"});
    const std::string id = id_of(written);
    EXPECT_EQ(written, "ok " + id + ".1\n");

    const std::string hits = service.find(actor, {.query = "signal", .mode = "", .in = ""});
    EXPECT_NE(hits.find(id + ".1 Kill by PID > rule | signal: exact PID"), std::string::npos) << hits;
}

TEST(Service, GivesTheSameTextOnlyOnce)
{
    xsynapse::test::World world;
    (void)world.note("tools", "Kill", "signal: exact PID", "never by name");
    xsynapse::agent::Service service(world.library());
    xsynapse::agent::Session session;
    const xsynapse::agent::Actor actor;

    const std::string first = service.read(session, actor, "Kill");
    EXPECT_NE(first.find("signal: exact PID"), std::string::npos);
    EXPECT_NE(first.find("never by name"), std::string::npos);

    const std::string second = service.read(session, actor, "Kill");
    EXPECT_EQ(second.find("signal: exact PID"), std::string::npos) << second;
    EXPECT_NE(second.find("(sent)"), std::string::npos) << second;

    const std::string again = service.read(session, actor, "Kill", true);
    EXPECT_NE(again.find("signal: exact PID"), std::string::npos);
}

TEST(Service, AddsReplacesAndAppends)
{
    xsynapse::test::World world;
    xsynapse::agent::Service service(world.library());
    xsynapse::agent::Session session;
    const xsynapse::agent::Actor actor;
    const std::string id = id_of(service.write(session, actor, {.text = "# Build\n== rule\none job", .ref = "", .in = ""}));

    EXPECT_EQ(service.write(session, actor, {.text = "== trap\nmemory", .ref = id, .in = ""}), "ok " + id + ".2\n");
    (void)service.write(session, actor, {.text = "two jobs", .ref = id + ".1", .in = ""});
    (void)service.write(session, actor, {.text = "nice 19", .ref = id + ".1+", .in = ""});

    const std::string text = service.read(session, actor, id + ".1", true);
    EXPECT_NE(text.find("two jobs\nnice 19"), std::string::npos) << text;
}

TEST(Service, RemovesADoneItemOfATodoNote)
{
    xsynapse::test::World world;
    xsynapse::agent::Service service(world.library());
    xsynapse::agent::Session session;
    const xsynapse::agent::Actor actor;
    const std::string id = id_of(service.write(session, actor,
        {.text = "# Todo app #todo\n== one\nstate: done\n== two\nstate: todo", .ref = "", .in = ""}));

    EXPECT_EQ(service.write(session, actor, {.text = "--", .ref = id + ".1", .in = ""}), "ok " + id + "\n");
    const std::string text = service.read(session, actor, id, true);
    EXPECT_EQ(text.find("one"), std::string::npos) << text;
    EXPECT_NE(text.find("two"), std::string::npos) << text;
    // The number is not given again
    EXPECT_EQ(service.write(session, actor, {.text = "== three\nstate: todo", .ref = id, .in = ""}), "ok " + id + ".3\n");
}

TEST(Service, RefusesToReplaceWhatChangedSinceItWasRead)
{
    xsynapse::test::World world;
    xsynapse::agent::Service service(world.library());
    xsynapse::agent::Session first;
    xsynapse::agent::Session second;
    const xsynapse::agent::Actor actor;
    const std::string id = id_of(service.write(first, actor, {.text = "# Build\n== rule\none job", .ref = "", .in = ""}));

    (void)service.write(second, actor, {.text = "two jobs", .ref = id + ".1", .in = ""});
    EXPECT_THROW((void)service.write(first, actor, {.text = "three jobs", .ref = id + ".1", .in = ""}), utils::exception::IException);
}

TEST(Service, RefusesASecondNoteOfTheSameTitle)
{
    xsynapse::test::World world;
    xsynapse::agent::Service service(world.library());
    xsynapse::agent::Session session;
    const xsynapse::agent::Actor actor;

    (void)service.write(session, actor, {.text = "# Build\n== rule\none job", .ref = "", .in = ""});
    EXPECT_THROW((void)service.write(session, actor, {.text = "# build\n== rule\nother", .ref = "", .in = ""}), utils::exception::IException);
}

TEST(Service, KeepsToTheGrant)
{
    xsynapse::test::World world;
    (void)world.note("private", "Secret", "signal: hidden");
    (void)world.note("tools", "Open", "signal: shown");
    xsynapse::agent::Service service(world.library());
    xsynapse::agent::Session session;
    const xsynapse::agent::Actor reader{"reader", {Level::Read, {}, {"tools"}}};

    const std::string hits = service.find(reader, {.query = "signal", .mode = "", .in = ""});
    EXPECT_NE(hits.find("Open"), std::string::npos);
    EXPECT_EQ(hits.find("Secret"), std::string::npos) << hits;
    EXPECT_THROW((void)service.read(session, reader, "Secret"), utils::exception::IException);
    EXPECT_THROW((void)service.write(session, reader, {.text = "# New\nx", .ref = "", .in = "tools"}), utils::exception::IException);
    EXPECT_EQ(service.list(reader, "").find("private"), std::string::npos);
}

TEST(Service, ShowsLinksBothWays)
{
    xsynapse::test::World world;
    (void)world.note("", "Alpha", "see [[Beta]] and [[Missing]]");
    (void)world.note("", "Beta", "the other");
    xsynapse::agent::Service service(world.library());
    const xsynapse::agent::Actor actor;

    const std::string from = service.links(actor, "Alpha");
    EXPECT_NE(from.find("-> ? Missing"), std::string::npos) << from;
    EXPECT_NE(from.find("-> "), std::string::npos);
    EXPECT_NE(service.links(actor, "Beta").find("<- "), std::string::npos);
}

TEST(Service, WritesWhereTheGrantHolds)
{
    xsynapse::test::World world;
    world.library().add("home", world.path("home-vault"));
    xsynapse::agent::Service service(world.library());
    xsynapse::agent::Session session;
    // "work", the default vault, is closed; in "home" one folder only is shared
    const xsynapse::agent::Actor actor{"claude",
        {xsynapse::access::Level::Edit, {}, {}, {{"work", {}}, {"home", {xsynapse::access::Level::Add, {"inbox"}}}}}};

    (void)service.write(session, actor, {.text = "# New\nfact: one", .ref = "", .in = ""});
    EXPECT_TRUE(std::filesystem::exists(world.path("home-vault/inbox/new.syn")));
    EXPECT_EQ(service.list(actor, "").find("work"), std::string::npos);
    EXPECT_NE(service.find(actor, {.query = "fact", .mode = "", .in = ""}).find("New"), std::string::npos);
}

TEST(Service, GivesWhatIsListedAsData)
{
    xsynapse::test::World world;
    (void)world.note("tools", "Alpha", "see [[Beta]] and [[Missing]]");
    (void)world.note("", "Beta", "the other");
    xsynapse::agent::Service service(world.library());
    const xsynapse::agent::Actor actor;

    const std::vector<xsynapse::agent::Counts> counts = service.counts(actor);
    ASSERT_EQ(counts.size(), 1u);
    EXPECT_EQ(counts.front().notes, 2u);
    EXPECT_EQ(counts.front().folders.at("tools"), 1u);
    const xsynapse::agent::Listing listing = service.notes(actor, "tools");
    ASSERT_EQ(listing.notes.size(), 1u);
    EXPECT_EQ(listing.notes.front().note.title, "Alpha");
    const xsynapse::agent::Ties ties = service.ties(actor, "Alpha");
    EXPECT_EQ(ties.note.title, "Alpha");
    EXPECT_EQ(ties.ties.size(), 2u);
    EXPECT_EQ(service.fetch(actor, "Beta").front().note.title, "Beta");
}
