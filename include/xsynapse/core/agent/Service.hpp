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
##  @file Service.hpp

File Description:
##  The five operations of an agent, the same for the command line, MCP and the web
\**************************************************************/

#ifndef SERVICE_H
    #define SERVICE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../meaning/IEmbedder.hpp" // xsynapse::meaning::IEmbedder
    #include "../access/rights.hpp"     // xsynapse::access::Grant, Level
    #include "../vault/Library.hpp"     // xsynapse::vault::Library
    #include "../search/search.hpp"     // xsynapse::search::Ranker
    #include "../index/Index.hpp"       // xsynapse::index::Index, NoteInfo
    #include "../note/Note.hpp"         // xsynapse::note::Note
    #include "Session.hpp"              // xsynapse::agent::Session
    #include "render.hpp"               // xsynapse::agent::render_hits
    #include "draft.hpp"                // xsynapse::agent::Draft
    #include <string_view>              // std::string_view
    #include <string>                   // std::string
    #include <memory>                   // std::unique_ptr
    #include <vector>                   // std::vector
    #include <map>                      // std::map

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::agent { // namespace start

// Who asks: its name signs what it writes
struct Actor {
    std::string name = "you";
    xsynapse::access::Grant grant{xsynapse::access::Level::Admin, {}, {}};
};

struct FindRequest {
    std::string query;
    std::string mode; // "": automatic
    std::string in;   // "vault", "folder", "vault/folder", several with ','
    std::size_t most = 5;
};

struct WriteRequest {
    std::string text;
    std::string ref; // "": a new note
    std::string in;  // where the new note goes
};

// One part of an "in"
struct Scope {
    std::string vault; // "": any
    std::string folder;
};

// A note that was found
struct Located {
    xsynapse::index::Index* index = nullptr;
    std::string path;
    std::string folder;
};

// A note read, with the sections asked for
struct Fetched {
    xsynapse::note::Note note;
    std::string vault;
    std::string folder;
    std::vector<std::string> keys; // of the sections asked for, empty: the whole note
};

// One link met while following the links of a note, depth first
struct Tie {
    bool out = true;    // written in the note `from`, false: leads to it
    unsigned depth = 1;
    std::string ref;    // "": a link to no note
    std::string title;  // of the note, or of the missing target
    std::string from;   // ref of the note it was met on
};

struct Ties {
    xsynapse::index::NoteInfo note;
    std::vector<xsynapse::agent::Tie> ties;
};

// The notes of a vault counted by folder
struct Counts {
    std::string vault;
    std::size_t notes = 0;
    std::map<std::string, std::size_t> folders; // "": the root
};

struct Listed {
    std::string vault;
    xsynapse::index::NoteInfo note;
};

struct Listing {
    std::vector<xsynapse::agent::Listed> notes;
    std::size_t more = 0; // left out
};

    //----------------------------------------------------------------//
    /* CLASS */

class Service {
    private:
        xsynapse::vault::Library _library;
        xsynapse::index::Indexes _indexes; // the default vault first
        xsynapse::search::Ranker _meaning;
        std::shared_ptr<xsynapse::meaning::IEmbedder> _embedder; // none: words only
        bool _scan = true; // false: another thread brings the indexes up to date

        // ---------- Pre-Function -------- //

        _nodiscard std::vector<xsynapse::agent::Scope> scopes_(std::string_view in) const;
        // A note by id, alias or title. Throws UnknownId, or UnauthorizedCall without the right
        _nodiscard xsynapse::agent::Located locate_(const xsynapse::agent::Actor& actor, std::string_view note, const xsynapse::access::Level needed) const;
        std::string create_(xsynapse::agent::Session& session, const xsynapse::agent::Actor& actor,
            const xsynapse::agent::Draft& draft, std::string_view in);
        std::string change_(xsynapse::agent::Session& session, const xsynapse::agent::Actor& actor,
            const xsynapse::agent::Draft& draft, std::string_view ref);

    public:

        // ---------- Pre-Function -------- //

        // Vaults opened and, unless setScan(false), indexes brought up to date with the disk. Called by every operation
        void sync(void);

        _nodiscard std::string read(xsynapse::agent::Session& session, const xsynapse::agent::Actor& actor,
            std::string_view refs, const bool again = false);
        // The refs written. Throws Override: a note of this title, or the section changed since it was read
        _nodiscard std::string write(xsynapse::agent::Session& session, const xsynapse::agent::Actor& actor,
            const xsynapse::agent::WriteRequest& request);
        _nodiscard std::string links(const xsynapse::agent::Actor& actor, std::string_view ref, const unsigned depth = 1);
        _nodiscard std::string list(const xsynapse::agent::Actor& actor, std::string_view in = "");
        // What read, links and list say, as data
        _nodiscard std::vector<xsynapse::agent::Fetched> fetch(const xsynapse::agent::Actor& actor, std::string_view refs);
        _nodiscard xsynapse::agent::Ties ties(const xsynapse::agent::Actor& actor, std::string_view ref, const unsigned depth = 1);
        _nodiscard std::vector<xsynapse::agent::Counts> counts(const xsynapse::agent::Actor& actor);
        _nodiscard xsynapse::agent::Listing notes(const xsynapse::agent::Actor& actor, std::string_view in);
        // Search by meaning with this model, nullptr: without
        void setEmbedder(std::shared_ptr<xsynapse::meaning::IEmbedder> embedder);

        // The hits as data, for the interfaces of people
        _nodiscard xsynapse::search::Results search(const xsynapse::agent::Actor& actor, const xsynapse::agent::FindRequest& request);

        // ------------ Function ---------- //

        _nodiscard inline const xsynapse::index::Indexes& indexes(void) const                                                {return this->_indexes;};
        _nodiscard inline const xsynapse::vault::Library& library(void) const                                                {return this->_library;};
        inline void setScan(const bool scan)                                                                                 {this->_scan = scan;};
        _nodiscard inline std::string find(const xsynapse::agent::Actor& actor, const xsynapse::agent::FindRequest& request) {return xsynapse::agent::render_hits(this->search(actor, request));};

        // ---------- Constructor --------- //

        explicit Service(xsynapse::vault::Library library): _library{std::move(library)} { /* Nothing */ };
};

// Folder of a path in a vault, "" at its root
_nodiscard inline std::string folder_of(std::string_view path) {return path.rfind('/') == std::string_view::npos ? std::string() : std::string(path.substr(0, path.rfind('/')));};

} // namespace end

#endif /* SERVICE_H */
