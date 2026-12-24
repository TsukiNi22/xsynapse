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
##  @file settle_test.cpp

File Description:
##  Tests that no text is lost when a pull ends in conflicts, on repositories of the sandbox only
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/sync/sync.hpp"
#include "copies.hpp"
#include <x/app/paths/files.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <string>
#include <vector>

static bool holds(const std::string& texts, const std::string& part)
{
    return texts.find(part) != std::string::npos;
}

static void ask_on_conflicts(const xsynapse::test::World& world)
{
    xsynapse::vault::Vault vault = world.vault();
    xsynapse::vault::VaultConfig config = vault.config();

    config.conflicts = xsynapse::vault::Conflicts::Ask;
    vault.setConfig(config);
}

// One note of the vault left waiting, then edited by hand
static std::string waiting_note(xsynapse::test::World& world)
{
    ask_on_conflicts(world);
    const std::string path = world.note("", "Shared", "start");
    xsynapse::test::publish(world);
    const xsynapse::vault::Vault second(world.path("second"), world.places());
    xsynapse::test::rewrite(second, path, "written there");
    xsynapse::test::send(second);
    xsynapse::test::rewrite(world.vault(), path, "written here");
    EXPECT_EQ(xsynapse::sync::pull(world.vault()).conflicts, std::vector<std::string>{path});
    xsynapse::test::rewrite(world.vault(), path, "written while waiting");
    return path;
}

TEST(Settle, KeepsAnEditOfANoteRenamedHere)
{
    XSYNAPSE_NEEDS_GIT();
    xsynapse::test::World world;

    xsynapse::test::git_identity();
    const std::string path = world.note("", "Shared", "start");
    xsynapse::test::publish(world);
    const xsynapse::vault::Vault second(world.path("second"), world.places());
    xsynapse::test::rewrite(second, path, "edited there");
    xsynapse::test::send(second);

    // Changed enough that git sees no rename
    const xsynapse::vault::Vault first = world.vault();
    first.move(path, "renamed.syn");
    xsynapse::note::Note mine = first.load("renamed.syn");
    mine.sections.front().brief = "rewritten here, nothing like what it was";
    for (unsigned i = 0; i < 8; ++i)
        xsynapse::note::add_section(mine, "more " + std::to_string(i)).brief = "another line " + std::to_string(i);
    first.save(mine, "renamed.syn");

    (void)xsynapse::sync::pull(first);
    EXPECT_FALSE(xsynapse::sync::state_of(first).merging);
    EXPECT_EQ(first.notes().size(), 1u);
    EXPECT_TRUE(holds(xsynapse::test::texts_of(first), "edited there"));
    EXPECT_TRUE(holds(xsynapse::test::texts_of(first), "rewritten here"));
}

TEST(Settle, KeepsTheWholeOfANoteDeletedHereAndEditedThere)
{
    XSYNAPSE_NEEDS_GIT();
    xsynapse::test::World world;
    const std::string big = std::string(5000, 'x') + " the end";

    xsynapse::test::git_identity();
    const std::string path = world.note("", "Big", "start", big);
    xsynapse::test::publish(world);
    const xsynapse::vault::Vault second(world.path("second"), world.places());
    xsynapse::test::rewrite(second, path, "edited there");
    xsynapse::test::send(second);

    const xsynapse::vault::Vault first = world.vault();
    first.remove(path);
    const xsynapse::sync::Pulled pulled = xsynapse::sync::pull(first);
    EXPECT_FALSE(xsynapse::sync::state_of(first).merging);
    EXPECT_FALSE(pulled.notes.empty());
    ASSERT_EQ(first.notes(), std::vector<std::string>{path});
    EXPECT_EQ(first.load(path).sections.front().brief, "edited there");
    EXPECT_EQ(first.load(path).sections.front().detail, big);
}

TEST(Settle, KeepsTwoNotesMadeUnderOneName)
{
    XSYNAPSE_NEEDS_GIT();
    xsynapse::test::World world;

    xsynapse::test::git_identity();
    xsynapse::test::publish(world);
    const xsynapse::vault::Vault second(world.path("second"), world.places());
    xsynapse::note::Note theirs;
    theirs.id = "aaaa";
    theirs.title = "Same";
    xsynapse::note::add_section(theirs, "rule").brief = "made there";
    second.save(theirs, "same.syn");
    xsynapse::test::send(second);

    const xsynapse::vault::Vault first = world.vault();
    xsynapse::note::Note ours;
    ours.id = "bbbb";
    ours.title = "Same";
    xsynapse::note::add_section(ours, "rule").brief = "made here";
    first.save(ours, "same.syn");

    (void)xsynapse::sync::pull(first);
    EXPECT_FALSE(xsynapse::sync::state_of(first).merging);
    ASSERT_EQ(first.notes().size(), 2u);
    EXPECT_EQ(first.load("same.syn").id, "bbbb");
    EXPECT_TRUE(holds(xsynapse::test::texts_of(first), "made there"));
    EXPECT_TRUE(holds(xsynapse::test::texts_of(first), "made here"));
}

TEST(Settle, KeepsBothVersionsOfAFile)
{
    XSYNAPSE_NEEDS_GIT();
    xsynapse::test::World world;

    xsynapse::test::git_identity();
    const std::filesystem::path file = world.vault().root() / "files" / "a.txt";
    x::app::write_file(file, "start\n", x::app::Access::Shared);
    xsynapse::test::publish(world);
    const xsynapse::vault::Vault second(world.path("second"), world.places());
    x::app::write_file(second.root() / "files" / "a.txt", "there\n", x::app::Access::Shared);
    xsynapse::test::send(second);
    x::app::write_file(file, "here\n", x::app::Access::Shared);

    (void)xsynapse::sync::pull(world.vault());
    EXPECT_FALSE(xsynapse::sync::state_of(world.vault()).merging);
    EXPECT_EQ(x::app::read_file(file), "here\n");
    EXPECT_EQ(x::app::read_file(file.parent_path() / "a.theirs.txt"), "there\n");
}

TEST(Settle, KeepsWhatWasWrittenWhileItWaitedWhenTheirsIsAsked)
{
    XSYNAPSE_NEEDS_GIT();
    xsynapse::test::World world;

    xsynapse::test::git_identity();
    const std::string path = waiting_note(world);
    (void)xsynapse::sync::resolve(world.vault(), path, false);
    EXPECT_FALSE(xsynapse::sync::state_of(world.vault()).merging);
    EXPECT_TRUE(holds(xsynapse::test::texts_of(world.vault()), "written there"));
    EXPECT_TRUE(holds(xsynapse::test::texts_of(world.vault()), "written while waiting"));
}

TEST(Settle, KeepsWhatWasWrittenWhileItWaitedWhenOursIsAsked)
{
    XSYNAPSE_NEEDS_GIT();
    xsynapse::test::World world;

    xsynapse::test::git_identity();
    const std::string path = waiting_note(world);
    (void)xsynapse::sync::resolve(world.vault(), path, true);
    EXPECT_FALSE(xsynapse::sync::state_of(world.vault()).merging);
    EXPECT_EQ(world.vault().load(path).sections.front().brief, "written while waiting");
}

TEST(Settle, MergesTheNotesOfAnotherVaultOfTheRepository)
{
    XSYNAPSE_NEEDS_GIT();
    const xsynapse::test::World world;
    const std::filesystem::path group = world.path("group");

    xsynapse::test::git_identity();
    xsynapse::vault::create_vault(group / "a", {.name = "a"});
    xsynapse::vault::create_vault(group / "b", {.name = "b"});
    const xsynapse::vault::Vault first(group / "a", world.places());
    const xsynapse::vault::Vault other(group / "b", world.places());
    xsynapse::note::Note note;
    note.id = "cccc";
    note.title = "Shared";
    xsynapse::note::add_section(note, "rule").brief = "start";
    other.save(note, "n.syn");

    xsynapse::sync::init(first, group);
    (void)xsynapse::sync::commit(first);
    (void)xsynapse::sync::commit(other);
    ASSERT_EQ(xsynapse::sync::run_git(world.path(""), {"init", "--bare", "--initial-branch=main", "remote.git"}).code, 0);
    xsynapse::sync::set_remote(first, world.path("remote.git").string());
    xsynapse::sync::push(first);
    xsynapse::sync::clone(world.path("remote.git").string(), world.path("copy"));

    const xsynapse::vault::Vault copy(world.path("copy") / "b", world.places());
    xsynapse::test::rewrite(copy, "n.syn", "written there");
    xsynapse::test::send(copy);
    xsynapse::test::rewrite(other, "n.syn", "written here");
    (void)xsynapse::sync::commit(other);

    (void)xsynapse::sync::pull(first);
    EXPECT_FALSE(xsynapse::sync::state_of(first).merging);
    EXPECT_TRUE(holds(xsynapse::test::texts_of(other), "written there"));
    EXPECT_TRUE(holds(xsynapse::test::texts_of(other), "written here"));
}
