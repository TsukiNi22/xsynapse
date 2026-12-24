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
##  @file sync_test.cpp

File Description:
##  Tests of the git sync, with repositories of the sandbox only
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/sync/secrets.hpp"
#include "xsynapse/core/sync/merge.hpp"
#include "xsynapse/core/sync/sync.hpp"
#include "xsynapse/core/sync/Repo.hpp"
#include "support.hpp"
#include <x/app/paths/files.hpp>
#include <x/app/system.hpp>
#include <gtest/gtest.h>

static void git_identity(void)
{
    for (const char* name: {"GIT_AUTHOR_NAME", "GIT_COMMITTER_NAME"})
        x::app::set_environment(name, "test");
    for (const char* name: {"GIT_AUTHOR_EMAIL", "GIT_COMMITTER_EMAIL"})
        x::app::set_environment(name, "test@localhost");
    // Nothing of the settings of whoever runs the tests
    x::app::set_environment("GIT_CONFIG_GLOBAL", "/dev/null");
    x::app::set_environment("GIT_CONFIG_NOSYSTEM", "1");
}

static xsynapse::note::Note note_of(const std::vector<std::string>& briefs)
{
    xsynapse::note::Note note;

    note.id = "ab12";
    note.title = "t";
    for (std::size_t i = 0; i < briefs.size(); ++i)
        xsynapse::note::add_section(note, "s" + std::to_string(i)).brief = briefs[i];
    return note;
}

TEST(Merge, TakesTheSideThatChanged)
{
    const xsynapse::note::Note base = note_of({"a", "b"});
    const xsynapse::note::Note ours = note_of({"A", "b"});
    const xsynapse::note::Note theirs = note_of({"a", "B"});
    const xsynapse::sync::Merged merged = xsynapse::sync::merge_notes(&base, ours, theirs);

    ASSERT_EQ(merged.note.sections.size(), 2u);
    EXPECT_EQ(merged.note.sections[0].brief, "A");
    EXPECT_EQ(merged.note.sections[1].brief, "B");
    EXPECT_TRUE(merged.kept.empty());
}

TEST(Merge, KeepsBothWhenBothChanged)
{
    const xsynapse::note::Note base = note_of({"a"});
    const xsynapse::sync::Merged merged = xsynapse::sync::merge_notes(&base, note_of({"mine"}), note_of({"other"}));

    ASSERT_EQ(merged.note.sections.size(), 2u);
    EXPECT_EQ(merged.note.sections[0].brief, "mine");
    EXPECT_EQ(merged.note.sections[1].brief, "other");
    EXPECT_EQ(merged.note.sections[1].name, "s0 (theirs)");
    EXPECT_EQ(merged.kept.size(), 1u);
}

TEST(Merge, DeletesOnlyWhatStayedTheSame)
{
    const xsynapse::note::Note base = note_of({"a", "b"});
    xsynapse::note::Note theirs = note_of({"a", "b"});

    theirs.sections.pop_back();
    EXPECT_EQ(xsynapse::sync::merge_notes(&base, base, theirs).note.sections.size(), 1u);
    EXPECT_EQ(xsynapse::sync::merge_notes(&base, note_of({"a", "changed"}), theirs).note.sections.size(), 2u);
}

TEST(Secrets, FindsThemWithoutRepeatingThem)
{
    const std::vector<xsynapse::sync::Secret> found = xsynapse::sync::find_secrets(
        "plain text\npassword: hunter2hunter2\n-----BEGIN OPENSSH PRIVATE KEY-----\n");

    ASSERT_EQ(found.size(), 2u);
    EXPECT_EQ(found[0].line, 2u);
    EXPECT_EQ(found[1].kind, "private key");
    EXPECT_TRUE(xsynapse::sync::find_secrets("the password is asked at start, token: $TOKEN").empty());
}

TEST(Sync, CommitsOnlyWhenSomethingChanged)
{
    xsynapse::test::World world;

    git_identity();
    EXPECT_FALSE(xsynapse::sync::state_of(world.vault()).repository);
    xsynapse::sync::init(world.vault());
    (void)world.note("", "First", "brief");
    EXPECT_TRUE(xsynapse::sync::commit(world.vault()).has_value());
    EXPECT_FALSE(xsynapse::sync::commit(world.vault()).has_value());
    EXPECT_TRUE(xsynapse::sync::state_of(world.vault()).changed.empty());
    EXPECT_THROW(xsynapse::sync::init(world.vault()), utils::exception::IException);
}

TEST(Sync, MergesWhatTwoCopiesChanged)
{
    xsynapse::test::World world;

    git_identity();
    xsynapse::sync::init(world.vault());
    const std::string path = world.note("", "Shared", "start");
    (void)xsynapse::sync::commit(world.vault());
    ASSERT_EQ(xsynapse::sync::run_git(world.path(""), {"init", "--bare", "--initial-branch=main", "remote.git"}).code, 0);
    xsynapse::sync::set_remote(world.vault(), world.path("remote.git").string());
    xsynapse::sync::push(world.vault());

    xsynapse::sync::clone(world.path("remote.git").string(), world.path("second"));
    const xsynapse::vault::Vault second(world.path("second"), world.places());
    xsynapse::note::Note other = second.load(path);
    other.sections.front().brief = "from the second";
    second.save(other, path);
    (void)xsynapse::sync::commit(second);
    xsynapse::sync::push(second);

    const xsynapse::vault::Vault first = world.vault();
    xsynapse::note::Note mine = first.load(path);
    mine.sections.front().brief = "from the first";
    first.save(mine, path);
    const xsynapse::sync::Pulled pulled = xsynapse::sync::pull(first);
    EXPECT_TRUE(pulled.updated);
    EXPECT_EQ(pulled.merged.size(), 1u);
    EXPECT_EQ(first.load(path).sections.size(), 2u);
    EXPECT_FALSE(xsynapse::sync::state_of(first).merging);
}

TEST(Sync, RefusesAnAddressThatIsAnOption)
{
    const xsynapse::test::World world;

    EXPECT_THROW(xsynapse::sync::clone("--upload-pack=x", world.path("to")), utils::exception::IException);
    EXPECT_THROW(xsynapse::sync::clone("ext::sh -c id", world.path("to")), utils::exception::IException);
}
