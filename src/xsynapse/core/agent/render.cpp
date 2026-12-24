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
##  @file render.cpp

File Description:
##  Text of the answers
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsynapse/core/agent/render.hpp"
#include <algorithm>

std::string xsynapse::agent::first_line(std::string_view text, const std::size_t length)
{
    std::string_view line = text.substr(0, text.find('\n'));

    if (line.size() <= length) return std::string(line);
    std::size_t end = length;
    // Not in the middle of a UTF-8 character
    while (end > 0 && (static_cast<unsigned char>(line[end]) & 0xC0) == 0x80)
        --end;
    return std::string(line.substr(0, end)) + "...";
}

std::string xsynapse::agent::render_hits(const xsynapse::search::Results& results)
{
    std::string text;

    for (const xsynapse::search::Hit& hit: results.hits) {
        text += hit.id + "." + std::to_string(hit.number) + " " + hit.title;
        if (!hit.section.empty()) text += " > " + hit.section;
        text += " | " + hit.summary + "\n";
    }
    if (results.hits.empty()) text += "no hit\n";
    for (const std::string& warning: results.warnings)
        text += "! " + warning + "\n";
    return text;
}

std::string xsynapse::agent::render_header(const xsynapse::note::Note& note)
{
    std::string text = "# " + note.title + "  " + note.id;

    for (const std::string& tag: note.tags)
        text += " #" + tag;
    // The reader is told where a text does not come from the user or an agent of theirs
    if (!note.source.empty()) text += " (imported)";
    return text + "\n";
}

static std::string key_of(const xsynapse::note::Note& note, const xsynapse::note::Section& section)
{
    return note.id + "." + std::to_string(section.number);
}

static std::string block(std::string_view text)
{
    if (text.empty()) return "";
    std::string lines(text);

    if (lines.back() != '\n') lines += '\n';
    return lines;
}

std::string xsynapse::agent::render_section(const xsynapse::note::Note& note, const xsynapse::note::Section& section,
    xsynapse::agent::Session& session, const bool again)
{
    const std::string key = key_of(note, section);
    const std::string digest = xsynapse::note::digest(section);
    const xsynapse::agent::Seen seen = session.seen(key);
    const bool brief = !again && seen.brief == digest;
    const bool detail = !again && seen.detail == digest;
    std::string text = "== " + std::to_string(section.number) + " " + section.name;

    if (brief && (detail || section.detail.empty())) return text + " (sent)\n";
    text += "\n";
    if (!brief) text += block(section.brief);
    else text += block(xsynapse::note::capital_lines(section));
    if (!detail && !section.detail.empty()) text += "++\n" + block(section.detail);
    session.markBrief(key, digest);
    session.markDetail(key, digest);
    return text;
}

std::string xsynapse::agent::render_outline(const xsynapse::note::Note& note)
{
    std::string text = xsynapse::agent::render_header(note);

    for (const xsynapse::note::Section& section: note.sections) {
        text += note.id + "." + std::to_string(section.number) + " " + section.name
            + " | " + xsynapse::agent::first_line(section.brief.empty() ? section.detail : section.brief, 60) + "\n";
    }
    return text + "long note: read the sections wanted\n";
}
