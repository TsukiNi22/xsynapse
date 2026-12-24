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
    for (const std::unique_ptr<xsynapse::index::Index>& index: this->_indexes) {
        const std::string name = xsynapse::note::slug(index->vault().name());
        const bool asked = scopes.empty() || std::ranges::any_of(scopes, [&](const xsynapse::agent::Scope& scope) {
            return scope.vault.empty() || scope.vault == name;
        });
        if (asked && xsynapse::access::covers_vault(actor.grant, name)) indexes.push_back(index.get());
    }

    const bool meant = *mode == xsynapse::search::Mode::Auto || *mode == xsynapse::search::Mode::Meaning
        || *mode == xsynapse::search::Mode::All;
    const std::string failed = this->_embedder && meant ? fill_vectors(this->_indexes, *this->_embedder) : "";

    // One folder scope limits the candidates, anything else is sorted out after
    const bool sifted = scopes.size() > 1 || !actor.grant.folders.empty();
    options.mode = *mode;
    options.most = sifted ? request.most * 8 : request.most;
    if (!sifted && scopes.size() == 1 && !scopes.front().folder.empty()) options.folders = {scopes.front().folder};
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

std::string xsynapse::agent::Service::read(xsynapse::agent::Session& session, const xsynapse::agent::Actor& actor,
    std::string_view refs, const bool again)
{
    std::string text;

    this->sync();
    for (const xsynapse::note::Ref& ref: xsynapse::note::parse_refs(refs)) {
        const xsynapse::agent::Located found = this->locate_(actor, ref.note, xsynapse::access::Level::Read);
        const xsynapse::note::Note note = found.index->vault().load(found.path);
        if (ref.sections.empty()) {
            text += read_whole(note, session, again);
            continue;
        }
        text += xsynapse::agent::render_header(note);
        for (const std::string& key: ref.sections) {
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
static void add_links(const xsynapse::index::Index& index, const xsynapse::agent::Actor& actor, const std::string& path,
    const unsigned depth, const unsigned level, std::set<std::string>& seen, std::string& text)
{
    const std::string indent(level * 2, ' ');
    std::vector<std::pair<std::string, std::string>> reached; // arrow, path

    for (const xsynapse::index::Link& link: index.links(path)) {
        if (link.path.empty()) text += indent + "-> ? " + link.target + "\n";
        else reached.emplace_back("->", link.path);
    }
    for (const xsynapse::index::Link& link: index.backlinks(path))
        reached.emplace_back("<-", link.source);
    for (const auto &[arrow, other]: reached) {
        const std::optional<xsynapse::index::NoteInfo> note = index.note(other);
        if (!note || !seen.insert(other).second) continue;
        if (!xsynapse::access::allows(actor.grant, xsynapse::access::Level::Read, index.vault().name(), note->folder)) continue;
        text += indent + arrow + " " + title_line(*note) + "\n";
        if (level + 1 < depth) add_links(index, actor, other, depth, level + 1, seen, text);
    }
}

std::string xsynapse::agent::Service::links(const xsynapse::agent::Actor& actor, std::string_view ref, const unsigned depth)
{
    this->sync();
    const std::vector<xsynapse::note::Ref> refs = xsynapse::note::parse_refs(ref);
    const xsynapse::agent::Located found = this->locate_(actor, refs.front().note, xsynapse::access::Level::Read);
    const std::optional<xsynapse::index::NoteInfo> note = found.index->note(found.path);
    std::set<std::string> seen = {found.path};
    std::string text = note ? title_line(*note) + "\n" : std::string();
    const std::size_t header = text.size();

    add_links(*found.index, actor, found.path, std::clamp(depth, 1U, MOST_DEPTH), 0, seen, text);
    if (text.size() == header) text += "no link\n";
    return text;
}

static std::string list_vaults(const xsynapse::index::Indexes& indexes, const xsynapse::agent::Actor& actor)
{
    std::string text;

    for (const std::unique_ptr<xsynapse::index::Index>& index: indexes) {
        const std::string& vault = index->vault().name();
        std::map<std::string, std::size_t> folders;
        std::size_t total = 0;
        if (!xsynapse::access::covers_vault(actor.grant, vault)) continue;
        for (const xsynapse::index::NoteInfo& note: index->notes()) {
            if (!xsynapse::access::allows(actor.grant, xsynapse::access::Level::Read, vault, note.folder)) continue;
            ++folders[note.folder];
            ++total;
        }
        text += vault + ": " + std::to_string(total) + " notes\n";
        for (const auto &[folder, count]: folders)
            text += "  " + (folder.empty() ? std::string("(root)") : folder + "/") + " " + std::to_string(count) + "\n";
    }
    return text.empty() ? "no vault\n" : text;
}

std::string xsynapse::agent::Service::list(const xsynapse::agent::Actor& actor, std::string_view in)
{
    this->sync();
    const std::vector<xsynapse::agent::Scope> scopes = this->scopes_(in);
    std::string text;
    std::size_t lines = 0;
    std::size_t more = 0;

    if (scopes.empty()) return list_vaults(this->_indexes, actor);
    for (const std::unique_ptr<xsynapse::index::Index>& index: this->_indexes) {
        const std::string& vault = index->vault().name();
        for (const xsynapse::index::NoteInfo& note: index->notes()) {
            if (!in_scopes(scopes, vault, note.folder)
                || !xsynapse::access::allows(actor.grant, xsynapse::access::Level::Read, vault, note.folder)) continue;
            if (lines == MOST_LINES) {
                ++more;
                continue;
            }
            ++lines;
            text += title_line(note) + " [" + std::to_string(note.sections) + "]";
            for (const std::string& tag: note.tags)
                text += " #" + tag;
            // Briefs made by an import: an agent may write better ones
            if (note.automatic > 0) text += " ~";
            text += "\n";
        }
    }
    if (more > 0) text += std::to_string(more) + " more: narrow with \"in\"\n";
    return text.empty() ? "no note\n" : text;
}
