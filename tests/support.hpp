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
##  @file support.hpp

File Description:
##  A vault in a temporary folder, shared by the tests
\**************************************************************/

#ifndef SUPPORT_H
    #define SUPPORT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                 // _nodiscard
    #include "xsynapse/core/vault/Library.hpp" // xsynapse::vault::Library
    #include "xsynapse/core/index/Index.hpp"   // xsynapse::index::Index
    #include <x/testkit/Sandbox.hpp>           // x::testkit::Sandbox
    #include <string_view>                     // std::string_view
    #include <filesystem>                      // std::filesystem
    #include <string>                          // std::string

    //----------------------------------------------------------------//
    /* CLASS */

namespace xsynapse::test { // namespace start

// One vault "work" registered in folders of its own, nothing of the user is touched
class World {
    private:
        x::testkit::Sandbox _sandbox;

    public:

        // ------------ Function ---------- //

        _nodiscard inline xsynapse::vault::Places places(void) const                    {return {.config = this->_sandbox.path("config"), .data = this->_sandbox.path("data"), .cache = this->_sandbox.path("cache")};};
        _nodiscard inline std::filesystem::path path(const std::string& relative) const {return this->_sandbox.path(relative);};
        _nodiscard inline xsynapse::vault::Library library(void) const                  {return xsynapse::vault::Library(this->places());};
        _nodiscard inline xsynapse::vault::Vault vault(void) const                      {return this->library().open("work");};

        // A note of one section, saved; its path is returned
        std::string note(const std::string& folder, const std::string& title, const std::string& brief, const std::string& detail = "")
        {
            const xsynapse::vault::Vault vault = this->vault();
            xsynapse::note::Note note;

            note.id = xsynapse::note::new_id();
            note.title = title;
            xsynapse::note::Section& section = xsynapse::note::add_section(note, "rule");
            section.brief = brief;
            section.detail = detail;
            const std::string path = vault.pathFor(note, folder);
            vault.save(note, path);
            return path;
        }

        // ---------- Constructor --------- //

        World(void) {this->library().add("work", this->_sandbox.path("vault"));};
};

} // namespace end

#endif /* SUPPORT_H */
