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
##  @file config.hpp

File Description:
##  Settings of a vault, kept inside it and shared with its copies
\**************************************************************/

#ifndef CONFIG_H
    #define CONFIG_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <optional>         // std::optional
    #include <string>           // std::string

    //----------------------------------------------------------------//
    /* ENUM */

namespace xsynapse::vault { // namespace start

enum class Storage {
    Files, // big details as plain text beside the note
    Packed, // compressed in .xsynapse/store/
};

enum class Conflicts {
    Merge, // by section, both kept when the same one changed
    Newest, // the last edit wins
    Ask,
};

    //----------------------------------------------------------------//
    /* STRUCT */

// Nothing here gives a right or names a server: a cloned vault cannot grant itself anything
struct VaultConfig {
    std::string name;
    xsynapse::vault::Storage storage = xsynapse::vault::Storage::Files;
    xsynapse::vault::Conflicts conflicts = xsynapse::vault::Conflicts::Merge;
    bool autoCommit = true;
    unsigned idle = 60; // seconds without change before a commit
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

_nodiscard inline std::filesystem::path config_file(const std::filesystem::path& root) {return root / ".xsynapse" / "vault.toml";};
_nodiscard xsynapse::vault::VaultConfig load_config(const std::filesystem::path& root); // throws Parser
void save_config(const std::filesystem::path& root, const xsynapse::vault::VaultConfig& config);
/* names of the settings */
_nodiscard inline std::string_view storage_name(const xsynapse::vault::Storage storage) {return storage == xsynapse::vault::Storage::Packed ? "packed" : "files";};
_nodiscard std::string_view conflicts_name(const xsynapse::vault::Conflicts conflicts);
_nodiscard std::optional<xsynapse::vault::Storage> storage_from(std::string_view name);
_nodiscard std::optional<xsynapse::vault::Conflicts> conflicts_from(std::string_view name);

} // namespace end

#endif /* CONFIG_H */
