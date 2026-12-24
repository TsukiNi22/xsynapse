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
##  @file transfer.hpp

File Description:
##  An Obsidian vault brought into a vault, and a vault written as Markdown
\**************************************************************/

#ifndef TRANSFER_H
    #define TRANSFER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>    // _nodiscard
    #include "../vault/Vault.hpp" // xsynapse::vault::Vault
    #include <string_view>        // std::string_view
    #include <filesystem>         // std::filesystem::path
    #include <functional>         // std::function
    #include <cstddef>            // std::size_t
    #include <string>             // std::string
    #include <vector>             // std::vector
    #include <map>                // std::map

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::obsidian { // namespace start

struct Imported {
    std::size_t created = 0;
    std::size_t updated = 0;
    std::size_t unchanged = 0;
    std::size_t attachments = 0;
    std::vector<std::string> edited;     // changed here since the import: left as they are
    std::vector<std::string> unresolved; // "note: [[target]]"
    std::vector<std::string> skipped;    // "file: why"
};

struct Import {
    std::filesystem::path source;
    std::string folder; // of the vault, where the notes go
    std::string author;
    std::function<std::string(void)> id; // one that no vault holds
};

struct Exported {
    std::size_t notes = 0;
    std::size_t attachments = 0;
    std::vector<std::string> skipped;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

/*
 * The source is only read. Imported again: changed sources update their note unless it was
 * edited here. Throws InvalidArgument: not a folder, or one inside the other
*/
_nodiscard xsynapse::obsidian::Imported import_vault(const xsynapse::vault::Vault& vault, const xsynapse::obsidian::Import& request);
// Throws Override: the folder is not empty
_nodiscard xsynapse::obsidian::Exported export_vault(const xsynapse::vault::Vault& vault, const std::filesystem::path& destination);
// "[[folder/name]]" made "[[title]]", `titles` by lower case path without ".md"
_nodiscard std::string rewrite_links(std::string_view body, const std::map<std::string, std::string, std::less<>>& titles);
_nodiscard std::string lowered(std::string_view text); // ASCII only

} // namespace end

#endif /* TRANSFER_H */
