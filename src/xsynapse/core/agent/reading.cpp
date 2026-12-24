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
##  find, read, links and list
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/note/references.hpp"
#include "xsynapse/core/meaning/meaning.hpp"
#include "xsynapse/core/agent/Service.hpp"
#include "xsynapse/core/agent/render.hpp"
#include "xsynapse/core/note/Note.hpp"
#include <algorithm>
#include <optional>
#include <utility>
#include <set>
#include <map>

static constexpr std::size_t LONG_NOTE = 6000; // bytes, about 1500 tokens
static constexpr std::size_t MOST_LINES = 100; // of a list
static constexpr unsigned MOST_DEPTH = 3;      // of the links

static bool in_folder(std::string_view folder, std::string_view scope)
{
    if (scope.empty()) return true;
    if (!folder.starts_with(scope)) return false;
    return folder.size() == scope.size() || folder[scope.size()] == '/';
}

static bool in_scopes(const std::vector<xsynapse::agent::Scope>& scopes, std::string_view vault, std::string_view folder)
{
    if (scopes.empty()) return true;
    return std::ranges::any_of(scopes, [&](const xsynapse::agent::Scope& scope) {
        return (scope.vault.empty() || scope.vault == xsynapse::note::slug(vault)) && in_folder(folder, scope.folder);
    });
}

// Sections given their vector before a search, the rest by `xsynapse index`
static constexpr std::size_t FILL_PER_SEARCH = 64;

void xsynapse::agent::Service::setEmbedder(std::shared_ptr<xsynapse::meaning::IEmbedder> embedder)
{
    this->_embedder = std::move(embedder);
    this->_meaning = this->_embedder ? xsynapse::meaning::ranker(this->_embedder) : xsynapse::search::Ranker();
}

static std::string fill_vectors(const xsynapse::index::Indexes& indexes, xsynapse::meaning::IEmbedder& embedder)
{
    try {
        for (const std::unique_ptr<xsynapse::index::Index>& index: indexes)
            (void)xsynapse::meaning::fill(*index, embedder, FILL_PER_SEARCH);
    } catch (const utils::exception::IException& error) {
        // The words still answer without the model server
        return std::string("no search by meaning: ") + error.info();
    }
    return "";
}

// The folders the candidates are limited to, so that a small shared folder is not lost among the other hits
static std::vector<std::string> candidate_folders(const xsynapse::access::Grant& grant,
    const std::vector<const xsynapse::index::Index*>& indexes, const std::vector<xsynapse::agent::Scope>& scopes,
    std::string_view query)
{
    if (scopes.size() > 1 || indexes.empty()) return {};

    const std::string asked = scopes.empty() ? "" : scopes.front().folder;
    const std::string vault = indexes.front()->vault().name();
    const std::vector<std::string> shared = xsynapse::access::share_of(grant, vault).folders;

    if (indexes.size() > 1) return asked.empty() ? std::vector<std::string>{} : std::vector<std::string>{asked};
    if (!asked.empty() && xsynapse::access::allows(grant, xsynapse::access::Level::Read, vault, asked)) return {asked};
    // Added to the "in:" of the query they would widen it
    if (query.find("in:") != std::string_view::npos) return {};
    return shared;
}

xsynapse::search::Results xsynapse::agent::Service::search(const xsynapse::agent::Actor& actor, const xsynapse::agent::FindRequest& request)
{
    const std::optional<xsynapse::search::Mode> mode = xsynapse::search::mode_from(request.mode.empty() ? "auto" : request.mode);
    std::vector<const xsynapse::index::Index*> indexes;
    xsynapse::search::Options options;

    if (!mode)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "modes: auto, exact, grep, fuzzy, rank, meaning, all");
    this->sync();
    const std::vector<xsynapse::agent::Scope> scopes = this->scopes_(request.in);
    bool narrow = false; // a searched vault is only partly shared
    for (const std::unique_ptr<xsynapse::index::Index>& index: this->_indexes) {
        const std::string name = xsynapse::note::slug(index->vault().name());
        const bool asked = scopes.empty() || std::ranges::any_of(scopes, [&](const xsynapse::agent::Scope& scope) {
            return scope.vault.empty() || scope.vault == name;
        });
        if (!asked || !xsynapse::access::covers_vault(actor.grant, name)) continue;
        indexes.push_back(index.get());
        narrow = narrow || !xsynapse::access::share_of(actor.grant, name).folders.empty();
    }

    const bool meant = *mode == xsynapse::search::Mode::Auto || *mode == xsynapse::search::Mode::Meaning
        || *mode == xsynapse::search::Mode::All;
    const std::string failed = this->_embedder && meant ? fill_vectors(this->_indexes, *this->_embedder) : "";

    // One folder asked or one shared vault limits the candidates, anything else is sorted out after
    const bool sifted = scopes.size() > 1 || narrow;
    options.mode = *mode;
    options.most = sifted ? request.most * 8 : request.most;
    options.folders = candidate_folders(actor.grant, indexes, scopes, request.query);
    xsynapse::search::Results results = xsynapse::search::search(indexes, request.query, options, this->_meaning);

    if (!failed.empty() && results.warnings.empty()) results.warnings.push_back(failed);
    std::erase_if(results.hits, [&](const xsynapse::search::Hit& hit) {
        const std::string folder = xsynapse::agent::folder_of(hit.path);
        return !in_scopes(scopes, hit.vault, folder)
            || !xsynapse::access::allows(actor.grant, xsynapse::access::Level::Read, hit.vault, folder);
    });
    if (results.hits.size() > request.most) results.hits.resize(request.most);
    return results;
}

static std::string read_whole(const xsynapse::note::Note& note, xsynapse::agent::Session& session, const bool again)
{
    std::size_t size = 0;

    for (const xsynapse::note::Section& section: note.sections)
        size += section.brief.size() + section.detail.size();
    if (size > LONG_NOTE && note.sections.size() > 1) return xsynapse::agent::render_outline(note);
    std::string text = xsynapse::agent::render_header(note);
    for (const xsynapse::note::Section& section: note.sections)
        text += xsynapse::agent::render_section(note, section, session, again);
    return text;
}

std::vector<xsynapse::agent::Fetched> xsynapse::agent::Service::fetch(const xsynapse::agent::Actor& actor, std::string_view refs)
{
    std::vector<xsynapse::agent::Fetched> fetched;

    this->sync();
    for (const xsynapse::note::Ref& ref: xsynapse::note::parse_refs(refs)) {
        const xsynapse::agent::Located found = this->locate_(actor, ref.note, xsynapse::access::Level::Read);
        fetched.push_back({found.index->vault().load(found.path), found.index->vault().name(), found.folder, ref.sections});
    }
    return fetched;
}

std::string xsynapse::agent::Service::read(xsynapse::agent::Session& session, const xsynapse::agent::Actor& actor,
    std::string_view refs, const bool again)
{
    std::string text;

    for (const xsynapse::agent::Fetched& entry: this->fetch(actor, refs)) {
        const xsynapse::note::Note& note = entry.note;
        if (entry.keys.empty()) {
            text += read_whole(note, session, again);
            continue;
        }
        text += xsynapse::agent::render_header(note);
        for (const std::string& key: entry.keys) {
            const xsynapse::note::Section* section = xsynapse::note::find_section(note, key);
            if (section == nullptr) text += "! no section " + note.id + "." + key + "\n";
            else text += xsynapse::agent::render_section(note, *section, session, again);
        }
    }
    return text;
}

static std::string title_line(const xsynapse::index::NoteInfo& note)
{
    return note.id + " " + note.title;
}

// Outgoing then incoming links of a note, followed up to `depth`
static void add_ties(const xsynapse::index::Index& index, const xsynapse::agent::Actor& actor, const std::string& path,
    const std::string& from, const unsigned depth, const unsigned level, std::set<std::string>& seen,
    std::vector<xsynapse::agent::Tie>& ties)
{
    std::vector<std::pair<bool, std::string>> reached; // written here, path

    for (const xsynapse::index::Link& link: index.links(path)) {
        if (link.path.empty()) ties.push_back({.out = true, .depth = level + 1, .ref = "", .title = link.target, .from = from});
        else reached.emplace_back(true, link.path);
    }
    for (const xsynapse::index::Link& link: index.backlinks(path))
        reached.emplace_back(false, link.source);
    for (const auto &[out, other]: reached) {
        const std::optional<xsynapse::index::NoteInfo> note = index.note(other);
        if (!note || !seen.insert(other).second) continue;
        if (!xsynapse::access::allows(actor.grant, xsynapse::access::Level::Read, index.vault().name(), note->folder)) continue;
        ties.push_back({.out = out, .depth = level + 1, .ref = note->id, .title = note->title, .from = from});
        if (level + 1 < depth) add_ties(index, actor, other, note->id, depth, level + 1, seen, ties);
    }
}

xsynapse::agent::Ties xsynapse::agent::Service::ties(const xsynapse::agent::Actor& actor, std::string_view ref,
    const unsigned depth)
{
    this->sync();
    const std::vector<xsynapse::note::Ref> refs = xsynapse::note::parse_refs(ref);
    const xsynapse::agent::Located found = this->locate_(actor, refs.front().note, xsynapse::access::Level::Read);
    const std::optional<xsynapse::index::NoteInfo> note = found.index->note(found.path);
    std::set<std::string> seen = {found.path};
    xsynapse::agent::Ties result;

    if (note) result.note = *note;
    add_ties(*found.index, actor, found.path, result.note.id, std::clamp(depth, 1U, MOST_DEPTH), 0, seen, result.ties);
    return result;
}

std::string xsynapse::agent::Service::links(const xsynapse::agent::Actor& actor, std::string_view ref, const unsigned depth)
{
    const xsynapse::agent::Ties result = this->ties(actor, ref, depth);
    std::string text = result.note.id.empty() ? std::string() : title_line(result.note) + "\n";

    if (result.ties.empty()) return text + "no link\n";
    for (const xsynapse::agent::Tie& tie: result.ties) {
        text += std::string((tie.depth - 1) * 2, ' ') + (tie.out ? "->" : "<-");
        text += (tie.ref.empty() ? std::string(" ?") : " " + tie.ref) + " " + tie.title + "\n";
    }
    return text;
}

std::vector<xsynapse::agent::Counts> xsynapse::agent::Service::counts(const xsynapse::agent::Actor& actor)
{
    std::vector<xsynapse::agent::Counts> counts;

    this->sync();
    for (const std::unique_ptr<xsynapse::index::Index>& index: this->_indexes) {
        xsynapse::agent::Counts entry{.vault = index->vault().name(), .notes = 0, .folders = {}};
        if (!xsynapse::access::covers_vault(actor.grant, entry.vault)) continue;
        for (const xsynapse::index::NoteInfo& note: index->notes()) {
            if (!xsynapse::access::allows(actor.grant, xsynapse::access::Level::Read, entry.vault, note.folder)) continue;
            ++entry.folders[note.folder];
            ++entry.notes;
        }
        counts.push_back(std::move(entry));
    }
    return counts;
}

xsynapse::agent::Listing xsynapse::agent::Service::notes(const xsynapse::agent::Actor& actor, std::string_view in)
{
    this->sync();
    const std::vector<xsynapse::agent::Scope> scopes = this->scopes_(in);
    xsynapse::agent::Listing listing;

    for (const std::unique_ptr<xsynapse::index::Index>& index: this->_indexes) {
        const std::string& vault = index->vault().name();
        for (const xsynapse::index::NoteInfo& note: index->notes()) {
            if (!in_scopes(scopes, vault, note.folder)
                || !xsynapse::access::allows(actor.grant, xsynapse::access::Level::Read, vault, note.folder)) continue;
            if (listing.notes.size() == MOST_LINES) ++listing.more;
            else listing.notes.push_back({vault, note});
        }
    }
    return listing;
}

static std::string counts_text(const std::vector<xsynapse::agent::Counts>& counts)
{
    std::string text;

    for (const xsynapse::agent::Counts& entry: counts) {
        text += entry.vault + ": " + std::to_string(entry.notes) + " notes\n";
        for (const auto &[folder, count]: entry.folders)
            text += "  " + (folder.empty() ? std::string("(root)") : folder + "/") + " " + std::to_string(count) + "\n";
    }
    return text.empty() ? "no vault\n" : text;
}

std::string xsynapse::agent::Service::list(const xsynapse::agent::Actor& actor, std::string_view in)
{
    if (in.empty()) return counts_text(this->counts(actor));

    const xsynapse::agent::Listing listing = this->notes(actor, in);
    std::string text;
    for (const xsynapse::agent::Listed& entry: listing.notes) {
        const xsynapse::index::NoteInfo& note = entry.note;
        text += title_line(note) + " [" + std::to_string(note.sections) + "]";
        for (const std::string& tag: note.tags)
            text += " #" + tag;
        // Briefs made by an import: an agent may write better ones
        if (note.automatic > 0) text += " ~";
        text += "\n";
    }
    if (listing.more > 0) text += std::to_string(listing.more) + " more: narrow with \"in\"\n";
    return text.empty() ? "no note\n" : text;
}
