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
##  @file Library.hpp

File Description:
##  The vaults of this computer
\**************************************************************/

#ifndef LIBRARY_H
    #define LIBRARY_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "places.hpp"       // xsynapse::vault::Places
    #include "Vault.hpp"        // xsynapse::vault::Vault
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <string>           // std::string
    #include <vector>           // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::vault { // namespace start

struct Entry {
    std::string name;
    std::filesystem::path root;
};

    //----------------------------------------------------------------//
    /* CLASS */

// vaults.json of the settings folder, read again at each call: several processes share it
class Library {
    private:
        xsynapse::vault::Places _places;

    public:

        // ---------- Pre-Function -------- //

        _nodiscard std::vector<xsynapse::vault::Entry> entries(void) const; // order of addition
        _nodiscard std::string defaultName(void) const; // "" when there is no vault
        void setDefault(std::string_view name) const; // throws UnknownId
        // Creates the vault when the folder holds none. Throws Override: name or folder already registered
        void add(std::string_view name, const std::filesystem::path& root) const;
        void forget(std::string_view name) const; // the files stay
        _nodiscard xsynapse::vault::Vault open(std::string_view name = "") const; // "": the default one. Throws UnknownId
        _nodiscard std::vector<xsynapse::vault::Vault> openAll(void) const; // vaults whose folder is gone skipped

        // ------------ Function ---------- //

        _nodiscard inline const xsynapse::vault::Places& places(void) const {return this->_places;};

        // ---------- Constructor --------- //

        explicit Library(xsynapse::vault::Places places);
};

} // namespace end

#endif /* LIBRARY_H */
