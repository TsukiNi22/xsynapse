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
#include "xsynapse/core/sync/sync.hpp"
#include "xsynapse/core/sync/Repo.hpp"
#include "copies.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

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
    XSYNAPSE_NEEDS_GIT();
    xsynapse::test::World world;

    xsynapse::test::git_identity();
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
    XSYNAPSE_NEEDS_GIT();
    xsynapse::test::World world;

    xsynapse::test::git_identity();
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
