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
##  @file reading.cpp

File Description:
##  Questions asked to the index
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsynapse/core/index/Index.hpp"
#include "xsynapse/core/note/Note.hpp"
#include <x/app/text.hpp>

static constexpr std::string_view NOTE_COLUMNS =
    "SELECT notes.path, notes.id, notes.title, notes.folder, notes.tags, notes.edited, notes.editedBy, notes.imported,"
    " (SELECT COUNT(*) FROM sections WHERE sections.path = notes.path),"
    " (SELECT COUNT(*) FROM sections WHERE sections.path = notes.path AND sections.automatic) FROM notes";
static constexpr std::string_view SECTION_COLUMNS =
    "SELECT sections.row, sections.path, sections.number, sections.name, sections.brief, sections.detail, sections.hash,"
    " sections.automatic FROM sections JOIN notes ON notes.path = sections.path";
static constexpr std::string_view LINK_COLUMNS =
    "SELECT links.path, links.section, links.target, links.anchor,"
    " (SELECT names.path FROM names WHERE names.key = links.key ORDER BY names.rank, names.path LIMIT 1) FROM links";

// Added to `values`, its placeholder returned
static std::string parameter(std::vector<std::string>& values, const std::size_t first, const std::string& value)
{
    values.push_back(value);
    return "?" + std::to_string(first + values.size());
}

/*
 * Condition of the filter on the table notes, its values appended to `values`:
 * parameters numbered after the `first` ones already there
*/
static std::string filtered(const xsynapse::index::Filter& filter, std::vector<std::string>& values, const std::size_t first)
{
    std::string condition = " 1";
    std::string folders;

    for (const std::string& folder: filter.folders) {
        const std::string name = parameter(values, first, folder);
        const std::string prefix = parameter(values, first, folder + "/");
        folders += (folders.empty() ? "" : " OR ") + ("notes.folder = " + name)
            + " OR substr(notes.folder, 1, length(" + prefix + ")) = " + prefix;
    }
    if (!folders.empty()) condition += " AND (" + folders + ")";
    for (const std::string& tag: filter.tags)
        condition += " AND instr(notes.tags, " + parameter(values, first, " " + x::app::lower(tag) + " ") + ") > 0";
    return condition;
}

static std::vector<std::string> split_tags(std::string_view text)
{
    std::vector<std::string> tags;
    std::size_t start = 0;

    while (start < text.size()) {
        std::size_t end = text.find(' ', start);
        if (end == std::string_view::npos) end = text.size();
        if (end > start) tags.emplace_back(text.substr(start, end - start));
        start = end + 1;
    }
    return tags;
}

static xsynapse::index::NoteInfo read_note(const xsynapse::index::Statement& row)
{
    return {
        .path = row.text(0), .id = row.text(1), .title = row.text(2), .folder = row.text(3),
        .tags = split_tags(row.text(4)), .edited = row.text(5), .editedBy = row.text(6),
        .sections = static_cast<unsigned>(row.integer(8)), .automatic = static_cast<unsigned>(row.integer(9)),
        .imported = row.integer(7) != 0,
    };
}

static xsynapse::index::SectionRow read_section(const xsynapse::index::Statement& row)
{
    return {
        .row = row.integer(0), .path = row.text(1), .number = static_cast<unsigned>(row.integer(2)),
        .name = row.text(3), .brief = row.text(4), .detail = row.text(5), .hash = row.text(6),
        .automatic = row.integer(7) != 0,
    };
}

static xsynapse::index::Link read_link(const xsynapse::index::Statement& row)
{
    return {
        .source = row.text(0), .section = static_cast<unsigned>(row.integer(1)), .target = row.text(2),
        .anchor = row.text(3), .path = row.text(4),
    };
}

std::int64_t xsynapse::index::Index::version(void) const
{
    xsynapse::index::Statement row = this->_database.prepare("PRAGMA data_version");

    return row.step() ? row.integer(0) : 0;
}

std::vector<xsynapse::index::NoteInfo> xsynapse::index::Index::notes(const xsynapse::index::Filter& filter) const
{
    std::vector<std::string> values;
    const std::string condition = filtered(filter, values, 0);
    xsynapse::index::Statement row = this->_database.prepare(
        std::string(NOTE_COLUMNS) + " WHERE" + condition + " ORDER BY notes.path");
    std::vector<xsynapse::index::NoteInfo> notes;

    for (std::size_t i = 0; i < values.size(); ++i)
        row.bind(static_cast<int>(i + 1), values[i]);
    while (row.step())
        notes.push_back(read_note(row));
    return notes;
}

std::optional<xsynapse::index::NoteInfo> xsynapse::index::Index::note(std::string_view path) const
{
    xsynapse::index::Statement row = this->_database.prepare(std::string(NOTE_COLUMNS) + " WHERE notes.path = ?1");

    row.bind(1, path);
    if (!row.step()) return std::nullopt;
    return read_note(row);
}

std::optional<std::string> xsynapse::index::Index::pathOf(std::string_view id) const
{
    xsynapse::index::Statement row = this->_database.prepare("SELECT path FROM notes WHERE id = ?1 ORDER BY path LIMIT 1");

    row.bind(1, id);
    if (!row.step()) return std::nullopt;
    return row.text(0);
}

std::optional<std::string> xsynapse::index::Index::resolve(std::string_view target) const
{
    const std::string key = xsynapse::note::slug(target);
    xsynapse::index::Statement row = this->_database.prepare(
        "SELECT path FROM names WHERE key = ?1 ORDER BY rank, path LIMIT 1");

    row.bind(1, key);
    if (!row.step()) return std::nullopt;
    return row.text(0);
}

std::vector<xsynapse::index::SectionRow> xsynapse::index::Index::sections(std::string_view path) const
{
    xsynapse::index::Statement row = this->_database.prepare(
        std::string(SECTION_COLUMNS) + " WHERE sections.path = ?1 ORDER BY sections.row");
    std::vector<xsynapse::index::SectionRow> sections;

    row.bind(1, path);
    while (row.step())
        sections.push_back(read_section(row));
    return sections;
}

std::optional<xsynapse::index::SectionRow> xsynapse::index::Index::section(const std::int64_t at) const
{
    xsynapse::index::Statement row = this->_database.prepare(std::string(SECTION_COLUMNS) + " WHERE sections.row = ?1");

    row.bind(1, at);
    if (!row.step()) return std::nullopt;
    return read_section(row);
}

void xsynapse::index::Index::forEachSection(const xsynapse::index::Filter& filter, const std::function<bool(const xsynapse::index::SectionRow&)>& each) const
{
    std::vector<std::string> values;
    const std::string condition = filtered(filter, values, 0);
    xsynapse::index::Statement row = this->_database.prepare(
        std::string(SECTION_COLUMNS) + " WHERE" + condition + " ORDER BY sections.path, sections.row");

    for (std::size_t i = 0; i < values.size(); ++i)
        row.bind(static_cast<int>(i + 1), values[i]);
    while (row.step())
        if (!each(read_section(row))) return;
}

std::vector<xsynapse::index::Scored> xsynapse::index::Index::match(std::string_view query, const xsynapse::index::Filter& filter, const std::size_t limit) const
{
    std::vector<std::string> values;
    const std::string condition = filtered(filter, values, 2);
    // Weights: title, tags, name of the section, brief, detail
    xsynapse::index::Statement row = this->_database.prepare(
        "SELECT words.rowid, -bm25(words, 8.0, 5.0, 4.0, 3.0, 1.0) AS score FROM words"
        " JOIN sections ON sections.row = words.rowid JOIN notes ON notes.path = sections.path"
        " WHERE words MATCH ?1 AND" + condition + " ORDER BY score DESC, words.rowid LIMIT ?2");
    std::vector<xsynapse::index::Scored> found;

    row.bind(1, query).bind(2, static_cast<std::int64_t>(limit));
    for (std::size_t i = 0; i < values.size(); ++i)
        row.bind(static_cast<int>(i + 3), values[i]);
    while (row.step())
        found.push_back({.row = row.integer(0), .score = row.real(1)});
    return found;
}

std::vector<std::string> xsynapse::index::Index::terms(void) const
{
    xsynapse::index::Statement row = this->_database.prepare("SELECT term FROM terms");
    std::vector<std::string> terms;

    while (row.step())
        terms.push_back(row.text(0));
    return terms;
}

std::vector<xsynapse::index::Link> xsynapse::index::Index::links(std::string_view path) const
{
    xsynapse::index::Statement row = this->_database.prepare(
        std::string(LINK_COLUMNS) + " WHERE ?1 = '' OR links.path = ?1 ORDER BY links.path, links.section");
    std::vector<xsynapse::index::Link> links;

    row.bind(1, path);
    while (row.step())
        links.push_back(read_link(row));
    return links;
}

std::vector<xsynapse::index::Link> xsynapse::index::Index::backlinks(std::string_view path) const
{
    xsynapse::index::Statement row = this->_database.prepare(
        std::string(LINK_COLUMNS) + " WHERE links.key IN (SELECT key FROM names WHERE path = ?1)"
        " AND links.path <> ?1 ORDER BY links.path, links.section");
    std::vector<xsynapse::index::Link> links;

    row.bind(1, path);
    while (row.step()) {
        xsynapse::index::Link link = read_link(row);
        // A name shared by two notes reaches only the first
        if (link.path == path) links.push_back(std::move(link));
    }
    return links;
}

std::vector<xsynapse::index::SectionRow> xsynapse::index::Index::withoutVector(std::string_view model, const std::size_t limit) const
{
    xsynapse::index::Statement row = this->_database.prepare(std::string(SECTION_COLUMNS)
        + " WHERE NOT EXISTS (SELECT 1 FROM vectors WHERE vectors.hash = sections.hash AND vectors.model = ?1)"
        " ORDER BY sections.row LIMIT ?2");
    std::vector<xsynapse::index::SectionRow> sections;

    row.bind(1, model).bind(2, static_cast<std::int64_t>(limit));
    while (row.step())
        sections.push_back(read_section(row));
    return sections;
}

void xsynapse::index::Index::putVector(const xsynapse::index::SectionRow& section, std::string_view model, std::string_view bytes)
{
    this->_database.prepare("INSERT OR REPLACE INTO vectors VALUES(?1, ?2, ?3)")
        .bind(1, section.hash).bind(2, model).bindBlob(3, bytes).run();
}

void xsynapse::index::Index::forEachVector(std::string_view model, const xsynapse::index::Filter& filter, const std::function<void(const std::int64_t, std::string_view)>& each) const
{
    std::vector<std::string> values;
    const std::string condition = filtered(filter, values, 1);
    xsynapse::index::Statement row = this->_database.prepare(
        "SELECT sections.row, vectors.data FROM sections JOIN notes ON notes.path = sections.path"
        " JOIN vectors ON vectors.hash = sections.hash AND vectors.model = ?1 WHERE" + condition);

    row.bind(1, model);
    for (std::size_t i = 0; i < values.size(); ++i)
        row.bind(static_cast<int>(i + 2), values[i]);
    while (row.step()) {
        const std::string data = row.text(1);
        each(row.integer(0), data);
    }
}
