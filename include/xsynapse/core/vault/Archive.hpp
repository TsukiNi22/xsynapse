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
##  @file Archive.hpp

File Description:
##  Previous versions of the notes and the trash, outside the vault
\**************************************************************/

#ifndef ARCHIVE_H
    #define ARCHIVE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <cstddef>          // std::size_t
    #include <string>           // std::string
    #include <vector>           // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::vault { // namespace start

struct Version {
    std::string stamp; // milliseconds since 1970, names the version
    std::filesystem::path file;
};

struct Trashed {
    std::string entry; // names it in the trash
    std::string relative; // where it was in the vault
    std::filesystem::path file;
};

    //----------------------------------------------------------------//
    /* CLASS */

// Every text kept here is a whole note, its details inline
class Archive {
    private:
        std::filesystem::path _history;
        std::filesystem::path _trash;
        std::size_t _kept; // versions of one note

    public:

        // ---------- Pre-Function -------- //

        /* history */
        void keep(std::string_view id, std::string_view text) const; // oldest ones dropped
        _nodiscard std::vector<xsynapse::vault::Version> versions(std::string_view id) const; // newest first
        /* trash */
        void discard(std::string_view relative, std::string_view text) const;
        _nodiscard std::vector<xsynapse::vault::Trashed> trashed(void) const; // newest first
        _nodiscard xsynapse::vault::Trashed trashed(std::string_view entry) const; // throws UnknownId
        void forget(std::string_view entry) const; // for good
        std::size_t empty(void) const; // for good, number of notes

        // ---------- Constructor --------- //

        Archive(const std::filesystem::path& data, std::string_view vault, const std::size_t kept = 20);
};

} // namespace end

#endif /* ARCHIVE_H */
