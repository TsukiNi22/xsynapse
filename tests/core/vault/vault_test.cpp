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
##  @file vault_test.cpp

File Description:
##  Tests of the vaults: files, big details, history, trash
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/vault/packing.hpp"
#include "support.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

TEST(Vault, SavesAndLoadsANote)
{
    xsynapse::test::World world;
    const std::string path = world.note("tools", "Kill by PID", "by exact PID", "why");

    EXPECT_EQ(path, "tools/kill-by-pid.syn");
    const xsynapse::note::Note note = world.vault().load(path);
    ASSERT_EQ(note.sections.size(), 1u);
    EXPECT_EQ(note.sections[0].brief, "by exact PID");
    EXPECT_EQ(note.sections[0].detail, "why");
    EXPECT_EQ(world.vault().notes(), (std::vector<std::string>{path}));
    EXPECT_EQ(world.vault().folders(), (std::vector<std::string>{"tools"}));
}

TEST(Vault, KeepsBigDetailsOutsideTheNote)
{
    xsynapse::test::World world;
    const std::string big(10000, 'x');
    const std::string path = world.note("", "Big", "facts", big);

    EXPECT_TRUE(std::filesystem::is_regular_file(world.path("vault/big.parts/1")));
    EXPECT_LT(std::filesystem::file_size(world.path("vault/big.syn")), 1000u);
    EXPECT_EQ(world.vault().load(path).sections[0].detail, big);
}

TEST(Vault, PacksBigDetailsWhenAsked)
{
    xsynapse::test::World world;
    xsynapse::vault::Vault vault = world.vault();
    xsynapse::vault::VaultConfig config = vault.config();
    const std::string big(10000, 'y');

    config.storage = xsynapse::vault::Storage::Packed;
    vault.setConfig(config);
    const std::string path = world.note("", "Big", "facts", big);
    EXPECT_FALSE(std::filesystem::exists(world.path("vault/big.parts")));
    EXPECT_EQ(world.vault().load(path).sections[0].detail, big);
    EXPECT_EQ(xsynapse::vault::unpack(xsynapse::vault::pack(big)), big);
}

TEST(Vault, KeepsThePreviousVersion)
{
    xsynapse::test::World world;
    const std::string path = world.note("", "Versions", "first");
    const xsynapse::vault::Vault vault = world.vault();
    xsynapse::note::Note note = vault.load(path);

    note.sections[0].brief = "second";
    vault.save(note, path);
    vault.save(note, path); // nothing changed: no new version
    EXPECT_EQ(vault.archive().versions(note.id).size(), 1u);
}

TEST(Vault, RemovesToTheTrashAndRestores)
{
    xsynapse::test::World world;
    const std::string path = world.note("a", "Gone", "facts");
    const xsynapse::vault::Vault vault = world.vault();

    vault.remove(path);
    EXPECT_TRUE(vault.notes().empty());
    ASSERT_EQ(vault.archive().trashed().size(), 1u);
    EXPECT_EQ(vault.restore(vault.archive().trashed().front().entry), path);
    EXPECT_EQ(vault.load(path).sections[0].brief, "facts");
    EXPECT_TRUE(vault.archive().trashed().empty());
}

TEST(Vault, RefusesPathsOutsideItself)
{
    xsynapse::test::World world;

    EXPECT_THROW((void)world.vault().load("../secret.syn"), utils::exception::IException);
    EXPECT_THROW((void)xsynapse::vault::safe_folder("../.."), utils::exception::IException);
    EXPECT_THROW((void)xsynapse::vault::safe_folder("/etc"), utils::exception::IException);
    EXPECT_THROW((void)xsynapse::vault::safe_folder(".git"), utils::exception::IException);
    EXPECT_EQ(xsynapse::vault::safe_folder("a/b/"), "a/b");
    // Windows: separators and devices of its own
    EXPECT_THROW((void)xsynapse::vault::safe_folder("..\\.."), utils::exception::IException);
    EXPECT_THROW((void)xsynapse::vault::safe_folder("a/NUL"), utils::exception::IException);
    EXPECT_THROW((void)xsynapse::vault::safe_folder("com1.old"), utils::exception::IException);
    EXPECT_EQ(xsynapse::vault::safe_folder("console"), "console");
}

#ifndef _WIN32
    TEST(Vault, IgnoresLinks)
    {
        xsynapse::test::World world;

        std::ofstream(world.path("outside.syn")) << "syn 1\nid zzzz\n";
        std::filesystem::create_symlink(world.path("outside.syn"), world.path("vault/link.syn"));
        EXPECT_TRUE(world.vault().notes().empty());
        EXPECT_THROW((void)world.vault().load("link.syn"), utils::exception::IException);
    }
#endif

TEST(Library, KnowsItsVaults)
{
    xsynapse::test::World world;
    const xsynapse::vault::Library library = world.library();

    library.add("home", world.path("other"));
    EXPECT_EQ(library.entries().size(), 2u);
    EXPECT_EQ(library.defaultName(), "work");
    library.setDefault("home");
    EXPECT_EQ(library.open().name(), "home");
    EXPECT_THROW(library.add("home", world.path("third")), utils::exception::IException);
    EXPECT_THROW((void)library.open("nope"), utils::exception::IException);
    library.forget("home");
    EXPECT_TRUE(std::filesystem::exists(world.path("other/.xsynapse/vault.toml")));
    EXPECT_EQ(library.defaultName(), "work");
}
