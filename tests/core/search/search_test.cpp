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
##  @file search_test.cpp

File Description:
##  Tests of the searches
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/search/search.hpp"
#include "xsynapse/core/search/fuzzy.hpp"
#include "xsynapse/core/search/grep.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <string_view>
#include <string>
#include <vector>

static xsynapse::search::Results find(xsynapse::test::World& world, const std::string& text, const xsynapse::search::Options& options = {})
{
    xsynapse::index::Index index(world.vault());

    (void)index.refresh();
    return xsynapse::search::search({&index}, text, options);
}

static void fill(xsynapse::test::World& world)
{
    (void)world.note("tools", "Kill by PID", "kill only your own processes, by exact PID #process", "a pattern once matched the server");
    (void)world.note("tools", "Shell aliases", "git and curl lock the screen: use command");
    (void)world.note("build", "Heavy builds", "one build at a time, low priority");
}

TEST(Query, ReadsFiltersPhrasesAndExclusions)
{
    const xsynapse::search::Query query = xsynapse::search::parse_query("kill #process in:tools -server \"exact PID\"");

    EXPECT_EQ(query.words, (std::vector<std::string>{"kill"}));
    EXPECT_EQ(query.phrases, (std::vector<std::string>{"exact PID"}));
    EXPECT_EQ(query.excluded, (std::vector<std::string>{"server"}));
    EXPECT_EQ(query.filter.folders, (std::vector<std::string>{"tools"}));
    EXPECT_EQ(query.filter.tags, (std::vector<std::string>{"process"}));
    EXPECT_EQ(xsynapse::search::parse_query("/a+b/").pattern, "a+b");
}

static xsynapse::search::Mode mode(const std::string& text, const bool meaning)
{
    return xsynapse::search::choose_mode(xsynapse::search::parse_query(text), text, meaning);
}

TEST(Query, ChoosesTheMode)
{
    EXPECT_EQ(mode("/x.y/", true), xsynapse::search::Mode::Grep);
    EXPECT_EQ(mode("\"exact words\"", true), xsynapse::search::Mode::Exact);
    EXPECT_EQ(mode("kill pid", true), xsynapse::search::Mode::Rank);
    EXPECT_EQ(mode("how do I stop a process safely", true), xsynapse::search::Mode::Meaning);
    EXPECT_EQ(mode("how do I stop a process safely", false), xsynapse::search::Mode::Rank);
}

TEST(Query, QuotesEveryWordForFts)
{
    EXPECT_EQ(xsynapse::search::fts_query(xsynapse::search::parse_query("a \"b\" -c"), false), "(\"b\" AND \"a\") NOT \"c\"");
    EXPECT_EQ(xsynapse::search::fts_query(xsynapse::search::parse_query("-- ->"), true), "");
}

TEST(Search, RanksTheBestSectionFirst)
{
    xsynapse::test::World world;
    fill(world);

    const xsynapse::search::Results results = find(world, "kill pid");
    ASSERT_FALSE(results.hits.empty());
    EXPECT_EQ(results.hits.front().title, "Kill by PID");
    EXPECT_EQ(results.hits.front().number, 1u);
    EXPECT_EQ(results.hits.front().vault, "work");
}

TEST(Search, FallsBackToCloseWordsOnATypo)
{
    xsynapse::test::World world;
    fill(world);

    const xsynapse::search::Results results = find(world, "aliasses");
    EXPECT_EQ(results.used, xsynapse::search::Mode::Fuzzy);
    ASSERT_FALSE(results.hits.empty());
    EXPECT_EQ(results.hits.front().title, "Shell aliases");
}

TEST(Search, MatchesAPattern)
{
    xsynapse::test::World world;
    fill(world);

    const xsynapse::search::Results results = find(world, "/git\\s+and\\s+cur./");
    EXPECT_EQ(results.used, xsynapse::search::Mode::Grep);
    ASSERT_EQ(results.hits.size(), 1u);
    EXPECT_THROW((void)find(world, "/(/"), utils::exception::IException);
}

TEST(Search, KeepsToTheFoldersAskedAndTheNumber)
{
    xsynapse::test::World world;
    fill(world);

    EXPECT_TRUE(find(world, "build", {.folders = {"tools"}}).hits.empty());
    EXPECT_EQ(find(world, "/[a-z]/", {.most = 2}).hits.size(), 2u);
}

TEST(Search, AnswersWithoutItsModelServer)
{
    xsynapse::test::World world;
    fill(world);
    xsynapse::index::Index index(world.vault());
    (void)index.refresh();
    const xsynapse::search::Ranker broken = [](const xsynapse::index::Index&, const std::string&, const xsynapse::index::Filter&,
            const std::size_t) -> std::vector<xsynapse::index::Scored> {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no server");
    };

    const xsynapse::search::Results results = xsynapse::search::search({&index}, "how to stop only my processes", {}, broken);
    EXPECT_FALSE(results.hits.empty());
    EXPECT_EQ(results.warnings.size(), 1u);
}

TEST(Fuzzy, FindsCloseWords)
{
    const std::vector<std::string> terms = {"alias", "aliases", "screen", "build"};

    EXPECT_EQ(xsynapse::search::closest_words("scre", terms), (std::vector<std::string>{"scre"}));
    const std::vector<std::string> close = xsynapse::search::closest_words("scren", terms);
    ASSERT_FALSE(close.empty());
    EXPECT_EQ(close.front(), "screen");
    EXPECT_TRUE(xsynapse::search::closest_words("zzzzzz", terms).empty());
}

TEST(Grep, CountsAndStopsAtItsLimits)
{
    const xsynapse::search::Pattern pattern("a.");

    EXPECT_EQ(pattern.count("ab ac ad"), 3u);
    EXPECT_EQ(xsynapse::search::Pattern("(a*)*b").find(std::string(5000, 'a')), std::string_view::npos);
}
