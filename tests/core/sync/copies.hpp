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
##  @file copies.hpp

File Description:
##  Two copies of the test vault joined by a bare repository of the sandbox
\**************************************************************/
#ifndef COPIES_H
    #define COPIES_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "xsynapse/core/sync/sync.hpp"  // xsynapse::sync::commit
    #include "xsynapse/core/sync/Repo.hpp"  // xsynapse::sync::run_git
    #include "support.hpp"                  // xsynapse::test::World
    #include <x/app/doctor/Doctor.hpp>      // x::app::find_program
    #include <x/app/system.hpp>             // x::app::set_environment
    #include <gtest/gtest.h>                // GTEST_SKIP
    #include <string>                       // std::string

    //----------------------------------------------------------------//
    /* DEFINE */
    // The wine of the CI has no git: the tests which need one run on a real Windows, where a skip fails the job
    #define XSYNAPSE_NEEDS_GIT() if (xsynapse::test::no_git()) GTEST_SKIP() << "no git on this Windows"

    //----------------------------------------------------------------//
    /* FUNCTION */

namespace xsynapse::test { // namespace start

// Anywhere else git is required: a machine without it fails the tests
_nodiscard inline bool no_git(void)
{
    #ifdef _WIN32
        return !x::app::find_program("git");
    #else
        return false;
    #endif
}

inline void git_identity(void)
{
    for (const char* name: {"GIT_AUTHOR_NAME", "GIT_COMMITTER_NAME"})
        x::app::set_environment(name, "test");
    for (const char* name: {"GIT_AUTHOR_EMAIL", "GIT_COMMITTER_EMAIL"})
        x::app::set_environment(name, "test@localhost");
    // Nothing of the settings of whoever runs the tests
    x::app::set_environment("GIT_CONFIG_GLOBAL", "/dev/null");
    x::app::set_environment("GIT_CONFIG_NOSYSTEM", "1");
}

// What the vault holds is published into "remote.git" and cloned into "second"
inline void publish(const xsynapse::test::World& world)
{
    xsynapse::sync::init(world.vault());
    (void)xsynapse::sync::commit(world.vault());
    (void)xsynapse::sync::run_git(world.path(""), {"init", "--bare", "--initial-branch=main", "remote.git"});
    xsynapse::sync::set_remote(world.vault(), world.path("remote.git").string());
    xsynapse::sync::push(world.vault());
    xsynapse::sync::clone(world.path("remote.git").string(), world.path("second"));
}

inline void send(const xsynapse::vault::Vault& vault)
{
    (void)xsynapse::sync::commit(vault);
    xsynapse::sync::push(vault);
}

// Every text of every note of the vault, its details read
_nodiscard inline std::string texts_of(const xsynapse::vault::Vault& vault)
{
    std::string texts;

    for (const std::string& path: vault.notes()) {
        const xsynapse::note::Note note = vault.load(path);
        texts += note.title + '\n';
        for (const std::string& alias: note.aliases)
            texts += alias + '\n';
        for (const xsynapse::note::Section& section: note.sections)
            texts += section.name + '\n' + section.brief + '\n' + section.detail + '\n';
    }
    return texts;
}

// The first section of a note says something else
inline void rewrite(const xsynapse::vault::Vault& vault, const std::string& path, const std::string& brief)
{
    xsynapse::note::Note note = vault.load(path);

    note.sections.front().brief = brief;
    vault.save(note, path);
}

} // namespace end

#endif /* COPIES_H */
