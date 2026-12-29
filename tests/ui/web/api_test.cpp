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
##  @file api_test.cpp

File Description:
##  The routes of the page: what is given, what is refused
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/ui/web/api.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <string>

struct Page {
    xsynapse::test::World world;
    std::string open = world.note("open", "Shown", "seen by all, see [[Hidden]]");
    std::string hidden = world.note("secret", "Hidden", "for few");
    xsynapse::web::Site site{world.places()};
    xsynapse::web::Gate gate{world.places(), xsynapse::access::Way::Local, ""};

    x::net::Response ask(const std::string& method, const std::string& path, const std::string& query,
        const xsynapse::access::Grant& grant, const std::string& body = "")
    {
        x::net::Request request;
        request.method = method;
        request.path = path;
        request.query = query;
        request.body = body;
        return xsynapse::web::api_answer(this->site, this->gate, {{"test", grant}, ""}, request);
    }
};

static const xsynapse::access::Grant OWNER{xsynapse::access::Level::Admin, {}, {}};
static const xsynapse::access::Grant GUEST{xsynapse::access::Level::Edit, {"work"}, {"open"}};

TEST(Api, StateShowsWhatMayBeRead)
{
    Page page;
    const x::net::Response all = page.ask("GET", "/api/state", "", OWNER);
    const x::net::Response some = page.ask("GET", "/api/state", "", GUEST);

    EXPECT_EQ(all.status, 200);
    EXPECT_NE(all.body.find("Hidden"), std::string::npos);
    EXPECT_EQ(some.status, 200);
    EXPECT_NE(some.body.find("Shown"), std::string::npos);
    EXPECT_EQ(some.body.find(page.hidden), std::string::npos);
}

TEST(Api, NoteOfAHiddenFolderIsRefusedThereOrNot)
{
    Page page;

    EXPECT_EQ(page.ask("GET", "/api/note", "vault=work&path=" + page.open, GUEST).status, 200);
    EXPECT_EQ(page.ask("GET", "/api/note", "vault=work&path=" + page.hidden, GUEST).status, 403);
    EXPECT_EQ(page.ask("GET", "/api/note", "vault=work&path=secret/nothing.syn", GUEST).status, 403);
    EXPECT_EQ(page.ask("GET", "/api/note", "vault=work&path=open/nothing.syn", GUEST).status, 404);
    EXPECT_EQ(page.ask("GET", "/api/note", "vault=none&path=" + page.open, OWNER).status, 404);
}

TEST(Api, SearchAndGraphKeepToTheGrant)
{
    Page page;

    EXPECT_EQ(page.ask("GET", "/api/search", "q=few", GUEST).body.find("for few"), std::string::npos);
    const x::net::Response graph = page.ask("GET", "/api/graph", "dims=3", GUEST);
    EXPECT_EQ(graph.status, 200);
    EXPECT_NE(graph.body.find("Shown"), std::string::npos);
    EXPECT_EQ(graph.body.find(page.hidden), std::string::npos);
}

TEST(Api, SaveNeedsWhatWasLoaded)
{
    Page page;
    const x::net::Response note = page.ask("GET", "/api/note", "vault=work&path=" + page.open, OWNER);
    const std::string source = x::app::Value::parse(note.body).at("source");
    const x::app::Value stale = {{"vault", "work"}, {"path", page.open}, {"source", source + "\nother\n"}, {"loaded", "other"}};
    const x::app::Value good = {{"vault", "work"}, {"path", page.open}, {"source", source + "\nmore\n"}, {"loaded", source}};

    EXPECT_EQ(page.ask("POST", "/api/save", "", OWNER, stale.dump()).status, 409);
    EXPECT_EQ(page.ask("POST", "/api/save", "", OWNER, good.dump()).status, 200);
    // Its answer lost, the same is sent again
    EXPECT_EQ(page.ask("POST", "/api/save", "", OWNER, good.dump()).status, 200);
}

TEST(Api, ANoteAskedTwiceIsMadeOnce)
{
    Page page;
    const x::app::Value made = {{"vault", "work"}, {"title", "Once"}, {"folder", ""}, {"request", "r1"}};
    const x::app::Value other = {{"vault", "work"}, {"title", "Once"}, {"folder", ""}, {"request", "r2"}};
    const x::net::Response first = page.ask("POST", "/api/new", "", OWNER, made.dump());
    const x::net::Response again = page.ask("POST", "/api/new", "", OWNER, made.dump());

    EXPECT_EQ(first.status, 200);
    EXPECT_EQ(again.body, first.body);
    EXPECT_NE(page.ask("POST", "/api/new", "", OWNER, other.dump()).body, first.body);
}

TEST(Api, ChangesFollowTheLevel)
{
    Page page;
    const xsynapse::access::Grant reader{xsynapse::access::Level::Read, {}, {}};
    const x::app::Value note = {{"vault", "work"}, {"path", page.open}};
    const x::app::Value made = {{"vault", "work"}, {"title", "New one"}, {"folder", "secret"}};

    EXPECT_EQ(page.ask("POST", "/api/delete", "", GUEST, note.dump()).status, 403);
    EXPECT_EQ(page.ask("POST", "/api/new", "", GUEST, made.dump()).status, 403);
    EXPECT_EQ(page.ask("POST", "/api/new", "", reader, made.dump()).status, 403);
    EXPECT_EQ(page.ask("POST", "/api/new", "", OWNER, made.dump()).status, 200);
    EXPECT_EQ(page.ask("GET", "/api/devices", "", GUEST).status, 403);
    EXPECT_EQ(page.ask("POST", "/api/delete", "", OWNER, note.dump()).status, 200);
    EXPECT_NE(page.ask("GET", "/api/trash", "vault=work", OWNER).body.find(page.open), std::string::npos);
}

TEST(Api, BadRequestsAreAnswered)
{
    Page page;

    EXPECT_EQ(page.ask("GET", "/api/nothing", "", OWNER).status, 404);
    EXPECT_EQ(page.ask("POST", "/api/save", "", OWNER, "[1]").status, 400);
    EXPECT_EQ(page.ask("POST", "/api/save", "", OWNER, "{").status, 400);
}
