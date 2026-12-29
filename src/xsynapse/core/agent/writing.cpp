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
##  write: a new note, new sections, one section replaced or extended
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/note/references.hpp"
#include "xsynapse/core/edit/operations.hpp"
#include "xsynapse/core/agent/Service.hpp"
#include "xsynapse/core/note/Note.hpp"
#include "xsynapse/core/sync/sync.hpp"
#include <algorithm>
#include <iostream>

static constexpr std::size_t MOST_DUPLICATES = 3; // told in a refusal
static constexpr std::string_view REMOVE = "--";   // alone in place of a section: the section leaves the note

// What waited long enough is committed before something new is written
static void commit_idle(const xsynapse::index::Indexes& indexes)
{
    for (const std::unique_ptr<xsynapse::index::Index>& index: indexes) {
        try {(void)xsynapse::sync::auto_commit(index->vault());}
        // The write still has to happen
        catch (const utils::exception::IException& error) {std::cerr << "xsynapse: not committed: " << error.info() << '\n';}
    }
}

static void refuse(const utils::exception::InternalCode code, const std::string& reason)
{
    throw utils::exception::ErrorException(code, reason);
}

static void require(const xsynapse::agent::Actor& actor, const xsynapse::access::Level needed,
    const std::string& vault, const std::string& folder)
{
    if (!xsynapse::access::allows(actor.grant, needed, vault, folder))
        refuse(utils::exception::InternalCode::UnauthorizedCall,
            "not allowed: needs the right to " + std::string(xsynapse::access::level_name(needed)) + " in " + vault);
}

static bool may_add(const xsynapse::agent::Actor& actor, const xsynapse::index::Index& index)
{
    return xsynapse::access::share_of(actor.grant, index.vault().name()).level >= xsynapse::access::Level::Add;
}

static std::string append_text(const std::string& body, const std::string& more)
{
    if (body.empty()) return more;
    if (more.empty()) return body;
    return body + "\n" + more;
}

static void merge_tags(xsynapse::note::Note& note, const std::vector<std::string>& tags)
{
    for (const std::string& tag: tags)
        if (std::ranges::find(note.tags, tag) == note.tags.end()) note.tags.push_back(tag);
}

// The writer knows what it wrote: not given back by the next read
static void mark_written(xsynapse::agent::Session& session, const xsynapse::note::Note& note, const xsynapse::note::Section& section)
{
    const std::string key = note.id + "." + std::to_string(section.number);
    const std::string digest = xsynapse::note::digest(section);

    session.markBrief(key, digest);
    session.markDetail(key, digest);
}

static xsynapse::note::Section& add_part(xsynapse::note::Note& note, const xsynapse::agent::Part& part)
{
    xsynapse::note::Section& section = xsynapse::note::add_section(note, part.name.empty() ? "note" : part.name);

    section.brief = part.brief;
    section.detail = part.detail;
    return section;
}

static std::string written(const xsynapse::note::Note& note, const std::vector<unsigned>& numbers)
{
    std::string text = "ok " + note.id;

    for (std::size_t i = 0; i < numbers.size(); ++i)
        text += (i == 0 ? "." : "," + note.id + ".") + std::to_string(numbers[i]);
    return text + "\n";
}

std::string xsynapse::agent::Service::create_(xsynapse::agent::Session& session, const xsynapse::agent::Actor& actor,
    const xsynapse::agent::Draft& draft, std::string_view in)
{
    const std::vector<xsynapse::agent::Scope> scopes = this->scopes_(in);
    const xsynapse::agent::Scope scope = scopes.empty() ? xsynapse::agent::Scope{} : scopes.front();
    xsynapse::index::Index* target = nullptr;
    std::string duplicates;
    std::size_t found = 0;

    if (draft.title.empty()) refuse(utils::exception::InternalCode::InvalidArgument, "a new note starts with \"# Title\"");
    for (const std::unique_ptr<xsynapse::index::Index>& index: this->_indexes) {
        // The default vault comes first: left only when the writer may add nothing there
        const bool wanted = scope.vault.empty()
            ? target == nullptr || (!may_add(actor, *target) && may_add(actor, *index))
            : scope.vault == xsynapse::note::slug(index->vault().name());
        if (wanted) target = index.get();
        for (const xsynapse::index::NoteInfo& note: index->notes()) {
            if (found < MOST_DUPLICATES && xsynapse::note::slug(note.title) == xsynapse::note::slug(draft.title)
                && xsynapse::access::allows(actor.grant, xsynapse::access::Level::Read, index->vault().name(), note.folder)) {
                duplicates += " " + note.id;
                ++found;
            }
        }
    }
    if (target == nullptr) refuse(utils::exception::InternalCode::UnknownId, "no vault yet: xsynapse vault create <name> <folder>");
    if (found > 0)
        refuse(utils::exception::InternalCode::Override,
            "same title exists:" + duplicates + " (ref=<id> adds sections, or change the title)");

    const xsynapse::vault::Vault& vault = target->vault();
    const std::vector<std::string> shared = xsynapse::access::share_of(actor.grant, vault.name()).folders;
    // One shared folder and none asked: the note goes there
    const std::string asked = scope.folder.empty() && shared.size() == 1 ? shared.front() : scope.folder;
    const std::string folder = asked.empty() ? "" : xsynapse::vault::safe_folder(asked);
    require(actor, xsynapse::access::Level::Add, vault.name(), folder);

    xsynapse::note::Note note;
    std::vector<unsigned> numbers;
    note.id = xsynapse::edit::free_id(this->_indexes);
    note.title = draft.title;
    note.tags = draft.tags;
    note.made = note.edited = xsynapse::note::now_stamp();
    note.madeBy = note.editedBy = actor.name;
    for (const xsynapse::agent::Part& part: draft.parts) {
        const xsynapse::note::Section& section = add_part(note, part);
        numbers.push_back(section.number);
        mark_written(session, note, section);
    }
    const std::string path = vault.pathFor(note, folder);
    vault.save(note, path);
    target->update(path);
    return written(note, numbers);
}

std::string xsynapse::agent::Service::change_(xsynapse::agent::Session& session, const xsynapse::agent::Actor& actor,
    const xsynapse::agent::Draft& draft, std::string_view ref)
{
    const std::vector<xsynapse::note::Ref> refs = xsynapse::note::parse_refs(ref);

    if (refs.size() != 1 || refs.front().sections.size() > 1)
        refuse(utils::exception::InternalCode::InvalidArgument, "write takes one note, or one section");
    const xsynapse::note::Ref& asked = refs.front();
    const bool replace = !asked.sections.empty() && !asked.append;
    const xsynapse::agent::Located found = this->locate_(actor, asked.note,
        replace ? xsynapse::access::Level::Edit : xsynapse::access::Level::Add);
    const xsynapse::vault::Vault& vault = found.index->vault();
    xsynapse::note::Note note = vault.load(found.path);
    std::vector<unsigned> numbers;

    if (!draft.title.empty() && draft.title != note.title) {
        require(actor, xsynapse::access::Level::Edit, vault.name(), found.folder);
        // Links written with the old title still reach the note
        if (std::ranges::find(note.aliases, note.title) == note.aliases.end()) note.aliases.push_back(note.title);
        note.title = draft.title;
    }
    merge_tags(note, draft.tags);
    if (asked.sections.empty()) {
        for (const xsynapse::agent::Part& part: draft.parts) {
            const xsynapse::note::Section& section = add_part(note, part);
            numbers.push_back(section.number);
            mark_written(session, note, section);
        }
    } else {
        xsynapse::note::Section* section = xsynapse::note::find_section(note, asked.sections.front());
        if (section == nullptr)
            refuse(utils::exception::InternalCode::UnknownId, "no section " + note.id + "." + asked.sections.front());
        if (draft.parts.size() != 1) refuse(utils::exception::InternalCode::InvalidArgument, "one section expected");
        const xsynapse::agent::Part& part = draft.parts.front();
        const std::string key = note.id + "." + std::to_string(section->number);
        if (replace && session.stale(key, xsynapse::note::digest(*section)))
            refuse(utils::exception::InternalCode::Override, key + " changed since it was read: read it again");
        if (replace && part.name.empty() && part.brief == REMOVE && part.detail.empty()) {
            // Its number is not given again: an old ref never reaches another text
            std::erase_if(note.sections, [number = section->number](const xsynapse::note::Section& s) {return s.number == number;});
        } else {
            if (!part.name.empty()) section->name = part.name;
            section->brief = replace ? part.brief : append_text(section->brief, part.brief);
            section->detail = replace ? part.detail : append_text(section->detail, part.detail);
            section->automatic = false;
            numbers.push_back(section->number);
            // After an append, what the section held before may never have been read
            if (replace) mark_written(session, note, *section);
        }
    }
    note.edited = xsynapse::note::now_stamp();
    note.editedBy = actor.name;
    vault.save(note, found.path);
    found.index->update(found.path);
    return written(note, numbers);
}

std::string xsynapse::agent::Service::write(xsynapse::agent::Session& session, const xsynapse::agent::Actor& actor,
    const xsynapse::agent::WriteRequest& request)
{
    const xsynapse::agent::Draft draft = xsynapse::agent::parse_draft(request.text);

    this->sync();
    commit_idle(this->_indexes);
    if (request.ref.empty()) return this->create_(session, actor, draft, request.in);
    return this->change_(session, actor, draft, request.ref);
}
