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
##  @file Vault.hpp

File Description:
##  One vault: the notes of a folder, its big details and its attachments
\**************************************************************/

#ifndef VAULT_H
    #define VAULT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "../note/Note.hpp" // xsynapse::note::Note
    #include "Archive.hpp"      // xsynapse::vault::Archive
    #include "places.hpp"       // xsynapse::vault::Places
    #include "config.hpp"       // xsynapse::vault::VaultConfig
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <string>           // std::string
    #include <vector>           // std::vector

    //----------------------------------------------------------------//
    /* CLASS */

namespace xsynapse::vault { // namespace start

// Notes are named by their path in the vault, UTF-8 with '/': "folder/title.syn"
class Vault {
    private:
        std::filesystem::path _root;
        xsynapse::vault::VaultConfig _config;
        xsynapse::vault::Archive _archive;
        std::filesystem::path _index;
        xsynapse::vault::Places _places;

        // ---------- Pre-Function -------- //

        _nodiscard std::string read_part_(const xsynapse::note::Note& note, const xsynapse::note::Section& section, const std::filesystem::path& file) const;
        _nodiscard std::filesystem::path partsFolder_(const std::filesystem::path& file) const;
        void writeParts_(const xsynapse::note::Note& note, const std::filesystem::path& file) const;
        void removeParts_(const xsynapse::note::Note& note, const std::filesystem::path& file) const; // those not used by `note`
        void removeFiles_(const std::string& relative, const std::string& id) const;
        void place_(xsynapse::note::Note& note) const; // where each detail is kept, by its size

        // ------------ Function ---------- //

        _nodiscard inline std::filesystem::path packedFile_(const std::string& id, const unsigned number) const {return this->_root / ".xsynapse" / "store" / (xsynapse::note::slug(id) + "." + std::to_string(number) + ".zst");};

    public:

        // ---------- Pre-Function -------- //

        /* notes */
        _nodiscard std::vector<std::string> notes(void) const; // sorted, links of files and folders skipped
        _nodiscard xsynapse::note::Note load(std::string_view relative) const; // every detail read
        /*
         * The details over 4 KiB leave the file, the version replaced is kept.
         * Nothing changed: nothing is written
        */
        void save(xsynapse::note::Note& note, std::string_view relative) const;
        // Written without reading what is there and no version kept: the caller holds it (a merge)
        void replace(xsynapse::note::Note& note, std::string_view relative) const;
        void remove(std::string_view relative) const; // to the trash
        void move(std::string_view from, std::string_view to) const; // throws Override: `to` exists
        _nodiscard std::string restore(std::string_view entry) const; // of the trash, path given back
        /* names */
        _nodiscard std::string pathFor(const xsynapse::note::Note& note, std::string_view folder) const; // free path
        _nodiscard std::filesystem::path file(std::string_view relative) const; // checked to stay inside
        _nodiscard std::vector<std::string> folders(void) const; // sorted, "" is not in it

        // ------------ Function ---------- //

        /* getter */
        _nodiscard inline const std::filesystem::path& root(void) const          {return this->_root;};
        _nodiscard inline const std::string& name(void) const                    {return this->_config.name;};
        _nodiscard inline const xsynapse::vault::VaultConfig& config(void) const {return this->_config;};
        _nodiscard inline const xsynapse::vault::Archive& archive(void) const    {return this->_archive;};
        _nodiscard inline const std::filesystem::path& index(void) const         {return this->_index;};
        _nodiscard inline const xsynapse::vault::Places& places(void) const      {return this->_places;};

        // ------------ Operator ---------- //

        // Writes the settings into the vault
        void setConfig(const xsynapse::vault::VaultConfig& config);

        // ---------- Constructor --------- //

        // Throws InvalidArgument: no vault at `root`
        Vault(const std::filesystem::path& root, const xsynapse::vault::Places& places);
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

_nodiscard bool is_vault(const std::filesystem::path& root);
// Folder made when missing; a vault already there is left as it is
void create_vault(const std::filesystem::path& root, const xsynapse::vault::VaultConfig& config);

} // namespace end

#endif /* VAULT_H */
