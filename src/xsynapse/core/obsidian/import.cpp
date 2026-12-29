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
##  @file import.cpp

File Description:
##  An Obsidian vault brought into a vault
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/obsidian/transfer.hpp"
#include "xsynapse/core/obsidian/markdown.hpp"
#include "xsynapse/core/note/references.hpp"
#include "xsynapse/core/vault/places.hpp"
#include <x/security/crypto/bytes.hpp>
#include <x/security/crypto/hash.hpp>
#include <x/app/paths/files.hpp>
#include <algorithm>
#include <optional>
#include <set>

static constexpr std::size_t MOST_NOTE = 4 * 1024 * 1024; // bytes of one Markdown file

// One file of the source that becomes a note
struct Incoming {
    std::string relative; // in the source
    std::string title;
    std::string hash; // of the file
    xsynapse::obsidian::Page page;
};

// A note already imported from this source
struct Known {
    std::string path; // in the vault
    std::string source; // hash of the file it came from
    std::string content; // hash of the note as the import left it
};

std::string xsynapse::obsidian::lowered(std::string_view text)
{
    std::string result(text);

    for (char& c: result)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return result;
}

std::string xsynapse::obsidian::rewrite_links(std::string_view body, const std::map<std::string, std::string, std::less<>>& titles)
{
    std::string result;
    std::size_t done = 0;
    std::size_t start = body.find("[[");

    while (start != std::string_view::npos) {
        const std::size_t end = body.find_first_of("|#]\n", start + 2);
        if (end == std::string_view::npos) break;
        std::string target = xsynapse::obsidian::lowered(body.substr(start + 2, end - start - 2));
        if (target.ends_with(".md")) target.resize(target.size() - 3);
        const auto it = titles.find(target);
        // Only a path or a file name has to change
        const bool written = body.substr(start + 2, end - start - 2).find_first_of("/.") != std::string_view::npos;
        if (written && it != titles.end()) {
            result += body.substr(done, start + 2 - done);
            result += it->second;
            done = end;
        }
        start = body.find("[[", end);
    }
    result += body.substr(done);
    return result;
}

static std::string hash_of(std::string_view content)
{
    return x::security::to_hex(x::security::sha256(content)).substr(0, 16);
}

// What the note says, to see that nobody touched it since
static std::string content_hash(const xsynapse::note::Note& note)
{
    std::string content = note.title;

    for (const std::string& tag: note.tags)
        content += "\n#" + tag;
    for (const std::string& alias: note.aliases)
        content += "\n@" + alias;
    for (const xsynapse::note::Section& section: note.sections)
        content += "\n" + section.name + "\n" + section.brief + "\n" + section.detail;
    return hash_of(content);
}

static void check_apart(const std::filesystem::path& source, const std::filesystem::path& root)
{
    const std::filesystem::path from = std::filesystem::weakly_canonical(source);
    const std::filesystem::path to = std::filesystem::weakly_canonical(root);
    const std::filesystem::path down = to.lexically_relative(from);
    const std::filesystem::path up = from.lexically_relative(to);

    if (!std::filesystem::is_directory(from))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "not a folder: " + source.string());
    if ((!down.empty() && *down.begin() != "..") || (!up.empty() && *up.begin() != ".."))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the source and the vault cannot hold each other");
}

// Every file of the source, hidden folders (".obsidian", ".git", ".trash") and links left out
static std::vector<std::string> files_of(const std::filesystem::path& source)
{
    std::vector<std::string> files;
    std::error_code error;
    std::filesystem::recursive_directory_iterator it(source, std::filesystem::directory_options::skip_permission_denied, error);

    for (; !error && it != std::filesystem::recursive_directory_iterator(); it.increment(error)) {
        if (it->path().filename().string().starts_with('.') || it->is_symlink()) {
            if (it->is_directory()) it.disable_recursion_pending();
            continue;
        }
        if (it->is_regular_file()) files.push_back(xsynapse::vault::utf8(it->path().lexically_relative(source)));
    }
    if (error)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "cannot go through " + source.string() + ": " + error.message());
    std::ranges::sort(files);
    return files;
}

static std::map<std::string, Known, std::less<>> known_of(const xsynapse::vault::Vault& vault, std::set<std::string, std::less<>>& titles)
{
    std::map<std::string, Known, std::less<>> known;

    for (const std::string& path: vault.notes()) {
        try {
            const xsynapse::note::Note note = vault.load(path);
            titles.insert(xsynapse::obsidian::lowered(note.title));
            for (const std::string& alias: note.aliases)
                titles.insert(xsynapse::obsidian::lowered(alias));
            // "obsidian <path> <hash of the source> <hash of the note>"
            const std::size_t content = note.source.rfind(' ');
            const std::size_t source = content == std::string::npos ? content : note.source.rfind(' ', content - 1);
            if (!note.source.starts_with("obsidian ") || source == std::string::npos || source < 9) continue;
            known[note.source.substr(9, source - 9)] = {path, note.source.substr(source + 1, content - source - 1), note.source.substr(content + 1)};
        } catch (const utils::exception::IException&) {
            // An unreadable note is not a reason to stop: `xsynapse index` reports it
        }
    }
    return known;
}

// Two notes of one name in different folders: the folder tells them apart
static std::string free_title(const std::string& relative, std::set<std::string, std::less<>>& titles)
{
    const std::filesystem::path path = xsynapse::vault::from_utf8(relative);
    const std::string stem = xsynapse::vault::utf8(path.stem());
    const std::string folder = xsynapse::vault::utf8(path.parent_path().filename());
    std::string title = stem;

    if (titles.contains(xsynapse::obsidian::lowered(title)) && !folder.empty()) title = stem + " (" + folder + ")";
    for (unsigned i = 2; titles.contains(xsynapse::obsidian::lowered(title)); ++i)
        title = stem + " (" + std::to_string(i) + ")";
    titles.insert(xsynapse::obsidian::lowered(title));
    return title;
}

static void copy_attachment(const xsynapse::vault::Vault& vault, const std::filesystem::path& source,
    const std::string& relative, xsynapse::obsidian::Imported& report)
{
    const std::filesystem::path from = source / xsynapse::vault::from_utf8(relative);
    const std::filesystem::path to = xsynapse::vault::inside(vault.root(), std::filesystem::path("files") / xsynapse::vault::from_utf8(relative));
    std::error_code error;

    if (std::filesystem::exists(to, error)) {
        if (std::filesystem::file_size(to, error) != std::filesystem::file_size(from, error))
            report.skipped.push_back(relative + ": another file of this name is in the vault");
        return;
    }
    std::filesystem::create_directories(to.parent_path(), error);
    if (!std::filesystem::copy_file(from, to, error)) report.skipped.push_back(relative + ": " + error.message());
    else ++report.attachments;
}

static void fill_note(xsynapse::note::Note& note, const Incoming& incoming, const std::map<std::string, std::string, std::less<>>& titles)
{
    note.tags = incoming.page.tags;
    note.aliases = incoming.page.aliases;
    std::vector<xsynapse::note::Section> old = std::move(note.sections);
    note.sections.clear();
    for (xsynapse::note::Section section: incoming.page.sections) {
        section.brief = xsynapse::obsidian::rewrite_links(section.brief, titles);
        section.detail = xsynapse::obsidian::rewrite_links(section.detail, titles);
        // A section keeps its number: refs already given stay right
        const auto it = std::ranges::find(old, section.name, &xsynapse::note::Section::name);
        if (it != old.end()) {
            section.number = it->number;
            old.erase(it);
        } else {
            section.number = note.next++;
        }
        note.sections.push_back(std::move(section));
    }
}

static void write_note(const xsynapse::vault::Vault& vault, const xsynapse::obsidian::Import& request, const Incoming& incoming,
    const Known* known, const std::map<std::string, std::string, std::less<>>& titles, xsynapse::obsidian::Imported& report)
{
    const std::string parent = xsynapse::vault::utf8(xsynapse::vault::from_utf8(incoming.relative).parent_path());
    const std::string folder = request.folder.empty() ? parent : request.folder + (parent.empty() ? "" : "/" + parent);
    xsynapse::note::Note note;
    std::string path;

    if (known != nullptr) {
        note = vault.load(known->path);
        path = known->path;
        if (content_hash(note) != known->content) {
            report.edited.push_back(incoming.relative);
            return;
        }
    } else {
        note.id = request.id();
        note.title = incoming.title;
        note.made = xsynapse::note::now_stamp();
        note.madeBy = request.author;
    }
    fill_note(note, incoming, titles);
    note.edited = xsynapse::note::now_stamp();
    note.editedBy = request.author;
    note.source = "obsidian " + incoming.relative + " " + incoming.hash + " " + content_hash(note);
    if (known == nullptr) path = vault.pathFor(note, folder);
    vault.save(note, path);
    ++(known == nullptr ? report.created : report.updated);
}

static void find_unresolved(const Incoming& incoming, const std::map<std::string, std::string, std::less<>>& paths,
    const std::set<std::string, std::less<>>& names, xsynapse::obsidian::Imported& report)
{
    std::set<std::string> missing;

    for (const xsynapse::note::Section& section: incoming.page.sections) {
        for (const std::string* body: {&section.brief, &section.detail}) {
            for (const xsynapse::note::Link& link: xsynapse::note::links_of(xsynapse::obsidian::rewrite_links(*body, paths))) {
                // "[[#heading]]" is in the note itself
                if (!link.target.empty() && !names.contains(xsynapse::obsidian::lowered(link.target))) missing.insert(link.target);
            }
        }
    }
    for (const std::string& target: missing)
        report.unresolved.push_back(incoming.relative + ": [[" + target + "]]");
}

xsynapse::obsidian::Imported xsynapse::obsidian::import_vault(const xsynapse::vault::Vault& vault, const xsynapse::obsidian::Import& request)
{
    xsynapse::obsidian::Imported report;
    std::set<std::string, std::less<>> names; // what a link may name
    std::map<std::string, std::string, std::less<>> paths; // lower case source path -> title
    std::vector<Incoming> notes;

    check_apart(request.source, vault.root());
    const std::map<std::string, Known, std::less<>> known = known_of(vault, names);
    for (const std::string& relative: files_of(request.source)) {
        const std::string lower = xsynapse::obsidian::lowered(relative);
        const std::filesystem::path file = request.source / xsynapse::vault::from_utf8(relative);
        if (lower.ends_with(".canvas") || lower.ends_with(".base")) {
            report.skipped.push_back(relative + ": Canvas and Bases are not imported");
            continue;
        }
        if (!lower.ends_with(".md")) {
            names.insert(lower);
            names.insert(xsynapse::obsidian::lowered(xsynapse::vault::utf8(file.filename())));
            copy_attachment(vault, request.source, relative, report);
            continue;
        }
        std::optional<std::string> content;
        try {content = x::app::read_file(file, MOST_NOTE);}
        catch (const utils::exception::IException&) {} // it throws: told below, the other notes are imported
        if (!content) {
            report.skipped.push_back(relative + ": unreadable or over 4 MiB");
            continue;
        }
        notes.push_back({relative, "", hash_of(*content), xsynapse::obsidian::read_markdown(*content)});
    }

    // Every title is known before the first link is rewritten
    for (Incoming& incoming: notes) {
        const auto it = known.find(incoming.relative);
        const std::string stem = xsynapse::vault::utf8(xsynapse::vault::from_utf8(incoming.relative).stem());
        incoming.title = it != known.end() ? vault.load(it->second.path).title : free_title(incoming.relative, names);
        const std::string lower = xsynapse::obsidian::lowered(incoming.relative);
        paths[lower.substr(0, lower.size() - 3)] = incoming.title;
        (void)paths.try_emplace(xsynapse::obsidian::lowered(stem), incoming.title);
        for (const std::string& alias: incoming.page.aliases)
            names.insert(xsynapse::obsidian::lowered(alias));
    }

    for (const Incoming& incoming: notes) {
        const auto it = known.find(incoming.relative);
        if (it != known.end() && it->second.source == incoming.hash) {
            ++report.unchanged;
        } else {
            try {write_note(vault, request, incoming, it == known.end() ? nullptr : &it->second, paths, report);}
            catch (const utils::exception::IException& error) {report.skipped.push_back(incoming.relative + ": " + error.info());}
        }
        find_unresolved(incoming, paths, names, report);
    }
    return report;
}
