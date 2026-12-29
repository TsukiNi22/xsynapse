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
##  @file format.cpp

File Description:
##  Reading and writing of the .syn text
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/note/format.hpp"
#include <charconv>
#include <vector>

static constexpr std::string_view MAGIC = "syn 1";
static constexpr std::string_view SECTION_MARK = "@@ ";

static void fail(const std::size_t line, const std::string& reason)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::Parser,
        "line " + std::to_string(line + 1) + ": " + reason);
}

static std::vector<std::string_view> split_lines(std::string_view text)
{
    std::vector<std::string_view> lines;
    std::size_t start = 0;

    while (start < text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string_view::npos) end = text.size();
        std::string_view line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        lines.push_back(line);
        start = end + 1;
    }
    return lines;
}

static std::vector<std::string> split_words(std::string_view text, const char separator)
{
    std::vector<std::string> words;
    std::size_t start = 0;

    while (start <= text.size()) {
        std::size_t end = text.find(separator, start);
        if (end == std::string_view::npos) end = text.size();
        std::string_view word = text.substr(start, end - start);
        while (!word.empty() && word.front() == ' ')
            word.remove_prefix(1);
        while (!word.empty() && word.back() == ' ')
            word.remove_suffix(1);
        if (!word.empty()) words.emplace_back(word);
        start = end + 1;
    }
    return words;
}

static void read_stamp(std::string_view value, std::string& date, std::string& author)
{
    const std::size_t space = value.find(' ');

    date = value.substr(0, space);
    if (space != std::string_view::npos) author = value.substr(space + 1);
}

static void read_header(xsynapse::note::Note& note, std::string_view key, std::string_view value)
{
    if (key == "id") note.id = value;
    else if (key == "title") note.title = value;
    else if (key == "tags") note.tags = split_words(value, ' ');
    else if (key == "aliases") note.aliases = split_words(value, '|');
    else if (key == "made") read_stamp(value, note.made, note.madeBy);
    else if (key == "edit") read_stamp(value, note.edited, note.editedBy);
    else if (key == "source") note.source = value;
    else if (key == "next") (void)std::from_chars(value.data(), value.data() + value.size(), note.next);
}

// "@@ 3 ~name": number, '~' when the brief was made by an import, name
static xsynapse::note::Section read_section_line(std::string_view line, const std::size_t at)
{
    xsynapse::note::Section section;
    std::string_view rest = line.substr(SECTION_MARK.size());
    const std::from_chars_result read = std::from_chars(rest.data(), rest.data() + rest.size(), section.number);

    if (read.ec != std::errc() || section.number == 0) fail(at, "section without number");
    rest.remove_prefix(static_cast<std::size_t>(read.ptr - rest.data()));
    while (!rest.empty() && rest.front() == ' ')
        rest.remove_prefix(1);
    if (rest.starts_with('~')) {
        section.automatic = true;
        rest.remove_prefix(1);
    }
    section.name = rest;
    return section;
}

std::string xsynapse::note::unescape_line(std::string_view line)
{
    // Only where escape_body() puts one: a "\frac" typed by hand keeps its backslash
    if (line.starts_with('\\')) {
        const std::string_view rest = line.substr(1);
        if (rest.starts_with(SECTION_MARK) || rest.starts_with("++") || rest.starts_with('\\')) line = rest;
    }
    return std::string(line);
}

std::string xsynapse::note::trim_body(std::string_view body)
{
    std::string result;

    result.reserve(body.size());
    for (const char c: body)
        if (c != '\r') result += c;
    while (!result.empty() && (result.back() == '\n' || result.back() == ' ' || result.back() == '\t'))
        result.pop_back();
    return result;
}

std::string_view xsynapse::note::cut_text(std::string_view text, const std::size_t most)
{
    if (text.size() <= most) return text;
    std::size_t end = most;

    while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xc0) == 0x80)
        --end;
    return text.substr(0, end);
}

std::string xsynapse::note::escape_body(std::string_view body)
{
    std::string result;

    for (const std::string_view line: split_lines(body)) {
        if (line.starts_with(SECTION_MARK) || line.starts_with("++") || line.starts_with('\\')) result += '\\';
        result += line;
        result += '\n';
    }
    return result;
}

xsynapse::note::Note xsynapse::note::parse(std::string_view text)
{
    const std::vector<std::string_view> lines = split_lines(text);
    xsynapse::note::Note note;
    std::size_t i = 1;

    if (lines.empty() || lines.front() != MAGIC) fail(0, "not a note: \"syn 1\" expected");

    // Header: "key value" lines up to the first section
    for (; i < lines.size() && !lines[i].starts_with(SECTION_MARK); ++i) {
        const std::size_t space = lines[i].find(' ');
        if (space == std::string_view::npos) continue;
        read_header(note, lines[i].substr(0, space), lines[i].substr(space + 1));
    }
    if (note.id.empty()) fail(0, "note without id");

    // Sections: brief lines, then after "++" the detail
    std::string* body = nullptr;
    for (; i < lines.size(); ++i) {
        const std::string_view line = lines[i];
        if (line.starts_with(SECTION_MARK)) {
            note.sections.push_back(read_section_line(line, i));
            body = &note.sections.back().brief;
        } else if (line == "++" || line == "++ file" || line == "++ store") {
            xsynapse::note::Section& section = note.sections.back();
            if (line == "++ file") section.place = xsynapse::note::Place::File;
            else if (line == "++ store") section.place = xsynapse::note::Place::Packed;
            body = &section.detail;
        } else {
            *body += xsynapse::note::unescape_line(line);
            *body += '\n';
        }
    }

    for (xsynapse::note::Section& section: note.sections) {
        section.brief = xsynapse::note::trim_body(section.brief);
        section.detail = xsynapse::note::trim_body(section.detail);
        if (section.number >= note.next) note.next = section.number + 1;
    }
    return note;
}

static void append_header(std::string& text, std::string_view key, std::string_view value)
{
    if (value.empty()) return;
    text += key;
    text += ' ';
    // A header value is one line
    for (const char c: value)
        text += c == '\n' || c == '\r' ? ' ' : c;
    text += '\n';
}

static std::string join(const std::vector<std::string>& words, std::string_view separator)
{
    std::string result;

    for (const std::string& word: words) {
        if (!result.empty()) result += separator;
        result += word;
    }
    return result;
}

std::string xsynapse::note::serialize(const xsynapse::note::Note& note)
{
    std::string text = std::string(MAGIC) + "\n";
    unsigned highest = 0;

    append_header(text, "id", note.id);
    append_header(text, "title", note.title);
    append_header(text, "tags", join(note.tags, " "));
    append_header(text, "aliases", join(note.aliases, " | "));
    append_header(text, "made", note.madeBy.empty() ? note.made : note.made + " " + note.madeBy);
    append_header(text, "edit", note.editedBy.empty() ? note.edited : note.edited + " " + note.editedBy);
    append_header(text, "source", note.source);
    for (const xsynapse::note::Section& section: note.sections)
        if (section.number > highest) highest = section.number;
    // Only kept when the last sections were removed: their numbers are not given again
    if (note.next > highest + 1) append_header(text, "next", std::to_string(note.next));

    for (const xsynapse::note::Section& section: note.sections) {
        text += SECTION_MARK;
        text += std::to_string(section.number) + " " + (section.automatic ? "~" : "");
        for (const char c: section.name)
            text += c == '\n' || c == '\r' ? ' ' : c;
        text += '\n';
        text += xsynapse::note::escape_body(section.brief);
        if (section.place == xsynapse::note::Place::File) text += "++ file\n";
        else if (section.place == xsynapse::note::Place::Packed) text += "++ store\n";
        else if (!section.detail.empty()) text += "++\n" + xsynapse::note::escape_body(section.detail);
    }
    return text;
}
