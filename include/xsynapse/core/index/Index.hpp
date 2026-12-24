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
##  @file Index.hpp

File Description:
##  The rebuildable SQLite index of a vault: words, names, links and vectors
\**************************************************************/

#ifndef INDEX_H
    #define INDEX_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>    // _nodiscard
    #include "../vault/Vault.hpp" // xsynapse::vault::Vault, xsynapse::note::Note
    #include "Database.hpp"       // xsynapse::index::Database
    #include <string_view>        // std::string_view
    #include <functional>         // std::function
    #include <optional>           // std::optional
    #include <cstdint>            // std::int64_t
    #include <string>             // std::string
    #include <vector>             // std::vector
    #include <memory>             // std::unique_ptr

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::index { // namespace start

struct NoteInfo {
    std::string path; // in the vault
    std::string id;
    std::string title;
    std::string folder;
    std::vector<std::string> tags; // of the header and of the bodies, lower case
    std::string edited;
    std::string editedBy;
    unsigned sections = 0;
    unsigned automatic = 0; // briefs made by an import
    bool imported = false;
};

struct SectionRow {
    std::int64_t row = 0;
    std::string path;
    unsigned number = 0;
    std::string name;
    std::string brief;
    std::string detail;
    std::string hash;
    bool automatic = false;
};

struct Filter {
    std::vector<std::string> folders = {}; // with their sub folders, empty: all
    std::vector<std::string> tags = {}; // every one asked
};

struct Scored {
    std::int64_t row = 0;
    double score = 0; // bigger is better
};

struct Link {
    std::string source; // path of the note
    unsigned section = 0;
    std::string target; // as written
    std::string anchor;
    std::string path; // of the note reached, "" when none
};

struct Broken {
    std::string path;
    std::string error;
};

struct Refresh {
    std::size_t changed = 0;
    std::size_t removed = 0;
    std::vector<xsynapse::index::Broken> broken; // notes that could not be read
};

// A note read from the disk, not written yet
struct Loaded {
    std::string path;
    std::string stamp;
    xsynapse::note::Note note;
};

    //----------------------------------------------------------------//
    /* CLASS */

class Index {
    private:
        xsynapse::vault::Vault _vault;
        xsynapse::index::Database _database;

        // ---------- Pre-Function -------- //

        void create_(void); // the tables, again when their shape changed
        _nodiscard std::string stamp_(const std::string& path) const; // dates and sizes of the files of a note
        void add_(const xsynapse::index::Loaded& loaded);
        std::size_t store_(std::vector<xsynapse::index::Loaded>& batch); // written and emptied; how many
        void drop_(std::string_view path);

    public:

        // ---------- Pre-Function -------- //

        /* writing */
        // Only what changed on disk, written by parts. stop: asked between two notes
        xsynapse::index::Refresh refresh(const std::function<bool(void)>& stop = {});
        xsynapse::index::Refresh rebuild(void); // everything, vectors of unchanged sections kept
        void update(std::string_view path); // after a save
        void erase(std::string_view path); // after a removal
        /* changes */
        _nodiscard std::int64_t version(void) const; // another number once another connection has written
        /* notes */
        _nodiscard std::vector<xsynapse::index::NoteInfo> notes(const xsynapse::index::Filter& filter = {}) const; // sorted by path
        _nodiscard std::optional<xsynapse::index::NoteInfo> note(std::string_view path) const;
        _nodiscard std::optional<std::string> pathOf(std::string_view id) const;
        // Id, title or alias, case and punctuation ignored
        _nodiscard std::optional<std::string> resolve(std::string_view target) const;
        /* sections */
        _nodiscard std::vector<xsynapse::index::SectionRow> sections(std::string_view path) const;
        _nodiscard std::optional<xsynapse::index::SectionRow> section(const std::int64_t row) const;
        void forEachSection(const xsynapse::index::Filter& filter, const std::function<bool(const xsynapse::index::SectionRow&)>& each) const; // false: stop
        /* words */
        // FTS5 query, best first. Throws Parser on a wrong query
        _nodiscard std::vector<xsynapse::index::Scored> match(std::string_view query, const xsynapse::index::Filter& filter, const std::size_t limit) const;
        _nodiscard std::vector<std::string> terms(void) const; // every word indexed
        /* links */
        _nodiscard std::vector<xsynapse::index::Link> links(std::string_view path = "") const; // of one note, "": of all
        _nodiscard std::vector<xsynapse::index::Link> backlinks(std::string_view path) const;
        /* vectors */
        _nodiscard std::vector<xsynapse::index::SectionRow> withoutVector(std::string_view model, const std::size_t limit) const;
        void putVector(const xsynapse::index::SectionRow& section, std::string_view model, std::string_view bytes);
        void forEachVector(std::string_view model, const xsynapse::index::Filter& filter, const std::function<void(const std::int64_t, std::string_view)>& each) const;

        // ------------ Function ---------- //

        _nodiscard inline const xsynapse::vault::Vault& vault(void) const {return this->_vault;};

        // ---------- Constructor --------- //

        explicit Index(xsynapse::vault::Vault vault);
};

// One index by vault, the default one first
using Indexes = std::vector<std::unique_ptr<xsynapse::index::Index>>;

} // namespace end

#endif /* INDEX_H */
