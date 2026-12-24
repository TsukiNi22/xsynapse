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
##  @file writing.cpp

File Description:
##  Filling of the index
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/note/references.hpp"
#include "xsynapse/core/index/Index.hpp"
#include <x/app/paths/files.hpp>
#include <x/app/text.hpp>
#include <unordered_map>
#include <system_error>
#include <filesystem>
#include <algorithm>
#include <set>

static constexpr std::int64_t SCHEMA = 1;
static constexpr std::size_t BATCH = 64; // notes written at once: the other writers pass in between

static constexpr const char* TABLES =
    "DROP TABLE IF EXISTS notes; DROP TABLE IF EXISTS sections; DROP TABLE IF EXISTS names;"
    "DROP TABLE IF EXISTS links; DROP TABLE IF EXISTS terms; DROP TABLE IF EXISTS words; DROP TABLE IF EXISTS vectors;"
    "CREATE TABLE notes(path TEXT PRIMARY KEY, id TEXT NOT NULL, title TEXT, folder TEXT, tags TEXT, edited TEXT,"
    " editedBy TEXT, imported INTEGER, stamp TEXT);"
    "CREATE INDEX notes_id ON notes(id);"
    "CREATE TABLE sections(row INTEGER PRIMARY KEY, path TEXT, number INTEGER, name TEXT, brief TEXT, detail TEXT,"
    " hash TEXT, automatic INTEGER);"
    "CREATE INDEX sections_path ON sections(path);"
    "CREATE TABLE names(key TEXT, path TEXT, rank INTEGER);"
    "CREATE INDEX names_key ON names(key);"
    "CREATE TABLE links(path TEXT, section INTEGER, target TEXT, anchor TEXT, key TEXT);"
    "CREATE INDEX links_path ON links(path); CREATE INDEX links_key ON links(key);"
    "CREATE VIRTUAL TABLE words USING fts5(title, tags, name, brief, detail, tokenize = 'unicode61 remove_diacritics 2');"
    "CREATE VIRTUAL TABLE terms USING fts5vocab(words, 'row');"
    // Named by the content: a moved or rebuilt note keeps its vectors
    "CREATE TABLE vectors(hash TEXT, model TEXT, data BLOB, PRIMARY KEY(hash, model));";

// Shape of the tables that are there, 0 for none
static std::int64_t shape_of(const xsynapse::index::Database& database)
{
    xsynapse::index::Statement row = database.prepare("PRAGMA user_version");

    return row.step() ? row.integer(0) : 0;
}

void xsynapse::index::Index::create_(void)
{
    this->_database.execute("PRAGMA journal_mode = WAL; PRAGMA synchronous = NORMAL;");
    // Opening an index that is there never waits for who writes it
    if (shape_of(this->_database) == SCHEMA) return;

    xsynapse::index::Transaction transaction(this->_database);
    if (shape_of(this->_database) == SCHEMA) return; // made meanwhile
    this->_database.execute(TABLES);
    this->_database.execute("PRAGMA user_version = " + std::to_string(SCHEMA));
    transaction.commit();
}

// Size and time of a file, what tells it changed
static std::string state_of(const std::filesystem::path& file)
{
    std::error_code error;
    const std::uintmax_t size = std::filesystem::file_size(file, error);
    const std::filesystem::file_time_type time = std::filesystem::last_write_time(file, error);

    return std::to_string(size) + ":" + std::to_string(time.time_since_epoch().count());
}

std::string xsynapse::index::Index::stamp_(const std::string& path) const
{
    const std::filesystem::path file = this->_vault.file(path);
    std::filesystem::path parts = file;
    std::error_code error;
    std::vector<std::string> states;

    std::string stamp = state_of(file);
    parts.replace_extension(".parts");
    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(parts, error))
        states.push_back(state_of(entry.path()));
    std::ranges::sort(states);
    for (const std::string& part: states)
        stamp += "," + part;
    return stamp;
}

void xsynapse::index::Index::drop_(std::string_view path)
{
    (void)this->_database.prepare("DELETE FROM words WHERE rowid IN (SELECT row FROM sections WHERE path = ?1)")
        .bind(1, path).step();
    for (const std::string_view table: {"notes", "sections", "names", "links"})
        (void)this->_database.prepare("DELETE FROM " + std::string(table) + " WHERE path = ?1").bind(1, path).step();
}

static std::vector<std::string> all_tags(const xsynapse::note::Note& note)
{
    std::set<std::string> tags;

    for (const std::string& tag: note.tags)
        tags.insert(x::app::lower(tag));
    for (const xsynapse::note::Section& section: note.sections) {
        for (const std::string& tag: xsynapse::note::tags_of(section.brief))
            tags.insert(x::app::lower(tag));
        for (const std::string& tag: xsynapse::note::tags_of(section.detail))
            tags.insert(x::app::lower(tag));
    }
    return {tags.begin(), tags.end()};
}

void xsynapse::index::Index::add_(const xsynapse::index::Loaded& loaded)
{
    const std::string& path = loaded.path;
    const xsynapse::note::Note& note = loaded.note;
    const std::size_t slash = path.rfind('/');
    const std::string folder = slash == std::string::npos ? "" : path.substr(0, slash);
    std::string tags = " ";

    // Spaces around every tag: one is found whole
    for (const std::string& tag: all_tags(note))
        tags += tag + " ";
    this->drop_(path);
    this->_database.prepare("INSERT INTO notes VALUES(?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9)")
        .bind(1, path).bind(2, note.id).bind(3, note.title).bind(4, folder).bind(5, tags).bind(6, note.edited)
        .bind(7, note.editedBy).bind(8, static_cast<std::int64_t>(!note.source.empty())).bind(9, loaded.stamp).run();

    // An id wins over a title, a title over an alias
    xsynapse::index::Statement name = this->_database.prepare("INSERT INTO names VALUES(?1, ?2, ?3)");
    name.bind(1, xsynapse::note::slug(note.id)).bind(2, path).bind(3, std::int64_t{0}).run();
    name.bind(1, xsynapse::note::slug(note.title)).bind(3, std::int64_t{1}).run();
    for (const std::string& alias: note.aliases)
        name.bind(1, xsynapse::note::slug(alias)).bind(3, std::int64_t{2}).run();

    xsynapse::index::Statement section = this->_database.prepare("INSERT INTO sections VALUES(NULL, ?1, ?2, ?3, ?4, ?5, ?6, ?7)");
    xsynapse::index::Statement words = this->_database.prepare(
        "INSERT INTO words(rowid, title, tags, name, brief, detail) VALUES(?1, ?2, ?3, ?4, ?5, ?6)");
    xsynapse::index::Statement link = this->_database.prepare("INSERT INTO links VALUES(?1, ?2, ?3, ?4, ?5)");
    std::string titles = note.title;
    for (const std::string& alias: note.aliases)
        titles += " " + alias;

    for (const xsynapse::note::Section& part: note.sections) {
        section.bind(1, path).bind(2, static_cast<std::int64_t>(part.number)).bind(3, part.name).bind(4, part.brief)
            .bind(5, part.detail).bind(6, xsynapse::note::digest(part))
            .bind(7, static_cast<std::int64_t>(part.automatic)).run();
        words.bind(1, this->_database.lastRow()).bind(2, titles).bind(3, tags).bind(4, part.name).bind(5, part.brief)
            .bind(6, part.detail).run();
        for (const std::string* body: {&part.brief, &part.detail}) {
            for (const xsynapse::note::Link& found: xsynapse::note::links_of(*body))
                link.bind(1, path).bind(2, static_cast<std::int64_t>(part.number)).bind(3, found.target)
                    .bind(4, found.section).bind(5, xsynapse::note::slug(found.target)).run();
        }
    }
}

std::size_t xsynapse::index::Index::store_(std::vector<xsynapse::index::Loaded>& batch)
{
    const std::size_t stored = batch.size();

    if (batch.empty()) return 0;
    xsynapse::index::Transaction transaction(this->_database);
    for (const xsynapse::index::Loaded& loaded: batch)
        this->add_(loaded);
    transaction.commit();
    batch.clear();
    return stored;
}

void xsynapse::index::Index::update(std::string_view path)
{
    const std::string name(path);
    const xsynapse::index::Loaded loaded = {.path = name, .stamp = this->stamp_(name), .note = this->_vault.load(name)};
    xsynapse::index::Transaction transaction(this->_database);

    this->add_(loaded);
    transaction.commit();
}

void xsynapse::index::Index::erase(std::string_view path)
{
    xsynapse::index::Transaction transaction(this->_database);

    this->drop_(path);
    transaction.commit();
}

xsynapse::index::Refresh xsynapse::index::Index::refresh(const std::function<bool(void)>& stop)
{
    std::unordered_map<std::string, std::string> known;
    std::vector<xsynapse::index::Loaded> batch;
    std::vector<std::string> lost;
    xsynapse::index::Refresh result;

    // Nothing is locked while nothing differs; the notes are read between two writes
    xsynapse::index::Statement rows = this->_database.prepare("SELECT path, stamp FROM notes");
    while (rows.step())
        known.emplace(rows.text(0), rows.text(1));
    rows.reset();

    for (const std::string& path: this->_vault.notes()) {
        if (stop && stop()) return result; // the notes not looked at are not removed ones
        const auto it = known.find(path);
        const bool indexed = it != known.end();
        const std::string before = indexed ? it->second : "";
        if (indexed) known.erase(it);
        try {
            const std::string stamp = this->stamp_(path);
            if (indexed && stamp == before) continue;
            batch.push_back({.path = path, .stamp = stamp, .note = this->_vault.load(path)});
        } catch (const utils::exception::IException& error) {
            // One damaged note does not hide the others
            if (indexed) lost.push_back(path);
            result.broken.push_back({.path = path, .error = error.info()});
        }
        if (batch.size() == BATCH) result.changed += this->store_(batch);
    }
    result.changed += this->store_(batch);
    result.removed = known.size();
    for (const auto &[path, _]: known)
        lost.push_back(path);
    if (lost.empty()) return result;

    xsynapse::index::Transaction transaction(this->_database);
    for (const std::string& path: lost)
        this->drop_(path);
    transaction.commit();
    return result;
}

xsynapse::index::Refresh xsynapse::index::Index::rebuild(void)
{
    this->_database.execute("DELETE FROM words; DELETE FROM sections; DELETE FROM names; DELETE FROM links; DELETE FROM notes;");
    return this->refresh();
}

xsynapse::index::Index::Index(xsynapse::vault::Vault vault)
: _vault{std::move(vault)}, _database{[this]() {
    x::app::make_private_folder(this->_vault.index().parent_path());
    return this->_vault.index();
}()}
{
    this->create_();
}
