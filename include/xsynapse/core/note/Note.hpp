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
##  @file Note.hpp

File Description:
##  A note: a header and sections of two layers, the facts and what only the detail adds
\**************************************************************/

#ifndef NOTE_H
    #define NOTE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <cstddef>          // std::size_t
    #include <string>           // std::string
    #include <vector>           // std::vector

    //----------------------------------------------------------------//
    /* ENUM */

namespace xsynapse::note { // namespace start

// Where the detail of a section is kept
enum class Place {
    Inline, // in the note file
    File,   // <slug>.parts/<number>, plain text
    Packed, // .xsynapse/store/, compressed
};

    //----------------------------------------------------------------//
    /* STRUCT */

struct Section {
    unsigned number = 0; // given once, never reused
    std::string name; // one line
    std::string brief = {}; // the facts: what an agent gets first
    std::string detail = {}; // only what the brief does not say
    bool automatic = false; // brief cut out by an import, to rewrite
    xsynapse::note::Place place = xsynapse::note::Place::Inline;
};

struct Note {
    std::string id;
    std::string title;
    std::vector<std::string> tags;
    std::vector<std::string> aliases;
    std::string made; // "2026-12-24T10:00Z"
    std::string madeBy;
    std::string edited;
    std::string editedBy;
    std::string source; // of an imported note: "obsidian <path> <hash of the source> <hash of the note>"
    unsigned next = 1; // number of the next section
    std::vector<xsynapse::note::Section> sections;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// A device of Windows (con, nul, com1..., whatever the extension): never the name of a file, a vault goes from one system to another
_nodiscard bool device_name(std::string_view name);
_nodiscard bool has_name(std::string_view text); // false: slug() has only its default to give
_nodiscard std::string slug(std::string_view text); // lower case, spaces and punctuation as one '-', never a device name
_nodiscard std::string new_id(const std::size_t length = 4); // random, [a-z0-9] without look alikes
_nodiscard std::string now_stamp(void); // UTC, to the minute
/* sections */
_nodiscard xsynapse::note::Section* find_section(xsynapse::note::Note& note, std::string_view key); // number or name, nullptr: none
_nodiscard const xsynapse::note::Section* find_section(const xsynapse::note::Note& note, std::string_view key);
xsynapse::note::Section& add_section(xsynapse::note::Note& note, std::string name); // numbered, at the end
// Lines of the brief starting with '!': capital, repeated with the detail
_nodiscard std::string capital_lines(const xsynapse::note::Section& section);
// Stable digest of what a section says, to see that it changed since it was read
_nodiscard std::string digest(const xsynapse::note::Section& section);

} // namespace end

#endif /* NOTE_H */
