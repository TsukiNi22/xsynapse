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
##  @file sync.hpp

File Description:
##  A vault kept in a git repository: commits by itself, sent when the user says
\**************************************************************/

#ifndef SYNC_H
    #define SYNC_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>    // _nodiscard
    #include "../vault/Vault.hpp" // xsynapse::vault::Vault
    #include <string_view>        // std::string_view
    #include <filesystem>         // std::filesystem::path
    #include <optional>           // std::optional
    #include <cstddef>            // std::size_t
    #include <string>             // std::string
    #include <vector>             // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::sync { // namespace start

struct State {
    bool repository = false;
    std::filesystem::path root; // of the repository
    std::string remote;         // address, "" without
    std::vector<std::string> changed; // files of the vault not committed
    std::size_t ahead = 0;
    std::size_t behind = 0;
    bool merging = false;
    std::vector<std::string> conflicts; // files to settle
};

struct Pulled {
    bool updated = false;
    std::vector<std::string> merged; // sections kept twice
    std::vector<std::string> conflicts; // left for the user
    std::vector<std::string> notes; // what else to know
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

_nodiscard xsynapse::sync::State state_of(const xsynapse::vault::Vault& vault);
// A repository at `folder` (the vault, or one above it for a group). Nothing is published
void init(const xsynapse::vault::Vault& vault, const std::filesystem::path& folder = {});
// An existing repository of the user. Throws InvalidArgument
void set_remote(const xsynapse::vault::Vault& vault, const std::string& url);
// The message, nullopt: nothing to commit. Throws Override during a merge
std::optional<std::string> commit(const xsynapse::vault::Vault& vault);
// Commits when the vault asks for it and nothing changed for its delay
std::optional<std::string> auto_commit(const xsynapse::vault::Vault& vault);
// What a push would send: commits then files
_nodiscard std::vector<std::string> outgoing(const xsynapse::vault::Vault& vault);
// "file:line kind" of what must not leave
_nodiscard std::vector<std::string> secrets_of(const xsynapse::vault::Vault& vault);
void push(const xsynapse::vault::Vault& vault);
// Conflicts settled as the vault says
_nodiscard xsynapse::sync::Pulled pull(const xsynapse::vault::Vault& vault);
/*
 * A file left in conflict: our version or theirs, the other one stays in the history. What was
 * edited while it waited is kept. The last one ends the merge. What to know is given back
*/
std::vector<std::string> resolve(const xsynapse::vault::Vault& vault, const std::string& file, const bool ours);
// A folder of the vault the repository leaves out
void ignore(const xsynapse::vault::Vault& vault, std::string_view folder);
// A folder of the vault with a repository of its own
void annex(const xsynapse::vault::Vault& vault, std::string_view folder, const std::string& url = "");
// Throws InvalidArgument, Override: `folder` holds something
void clone(const std::string& url, const std::filesystem::path& folder);
// Folders holding a vault, `folder` or three levels below
_nodiscard std::vector<std::filesystem::path> vaults_under(const std::filesystem::path& folder);

} // namespace end

#endif /* SYNC_H */
