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
##  @file references.cpp

File Description:
##  Reading of the references, links and tags
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/note/references.hpp"
#include <algorithm>
#include <charconv>
#include <cctype>

static constexpr unsigned MAX_RANGE = 100; // sections asked by one "1-N"

static void fail(std::string_view reference)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
        "not a reference (note, note.section, note.1-3): " + std::string(reference));
}

static bool is_id(std::string_view text)
{
    return !text.empty() && text.size() <= 32
        && std::ranges::all_of(text, [](const char c) {return std::isalnum(static_cast<unsigned char>(c)) != 0;});
}

static bool read_number(std::string_view text, unsigned& number)
{
    const std::from_chars_result read = std::from_chars(text.data(), text.data() + text.size(), number);

    return !text.empty() && read.ec == std::errc() && read.ptr == text.data() + text.size();
}

// "2", "check" or "1-3" into the list of sections
static void read_sections(std::string_view text, std::vector<std::string>& sections, std::string_view whole)
{
    const std::size_t dash = text.find('-');
    unsigned first = 0;
    unsigned last = 0;

    if (dash != std::string_view::npos && read_number(text.substr(0, dash), first) && read_number(text.substr(dash + 1), last)) {
        if (first == 0 || last < first || last - first >= MAX_RANGE) fail(whole);
        for (unsigned i = first; i <= last; ++i)
            sections.push_back(std::to_string(i));
        return;
    }
    if (text.empty()) fail(whole);
    sections.emplace_back(text);
}

static void add_reference(std::vector<xsynapse::note::Ref>& refs, std::string_view word)
{
    std::string_view text = word;
    bool append = false;

    if (text.ends_with('+')) {
        append = true;
        text.remove_suffix(1);
    }
    const std::size_t dot = text.find('.');
    const std::string_view id = text.substr(0, dot);
    if (!is_id(id)) fail(word);

    std::vector<std::string> sections;
    if (dot != std::string_view::npos) read_sections(text.substr(dot + 1), sections, word);
    for (xsynapse::note::Ref& ref: refs) {
        if (ref.note != id) continue;
        // The whole note already holds its sections
        if (ref.sections.empty()) return;
        if (sections.empty()) ref.sections.clear();
        else ref.sections.insert(ref.sections.end(), sections.begin(), sections.end());
        return;
    }
    refs.push_back({.note = std::string(id), .sections = std::move(sections), .append = append});
}

std::vector<xsynapse::note::Ref> xsynapse::note::parse_refs(std::string_view text)
{
    std::vector<xsynapse::note::Ref> refs;
    std::size_t start = 0;

    while (start <= text.size()) {
        std::size_t end = text.find(',', start);
        if (end == std::string_view::npos) end = text.size();
        std::string_view word = text.substr(start, end - start);
        while (!word.empty() && word.front() == ' ')
            word.remove_prefix(1);
        while (!word.empty() && word.back() == ' ')
            word.remove_suffix(1);
        if (!word.empty()) add_reference(refs, word);
        start = end + 1;
    }
    if (refs.empty()) fail(text);
    return refs;
}

// Fenced blocks and inline code replaced by spaces: what they hold is not a link nor a tag
static std::string without_code(std::string_view body)
{
    std::string text(body);
    bool fenced = false;
    bool inline_code = false;

    for (std::size_t i = 0; i < text.size(); ++i) {
        const bool line_start = i == 0 || text[i - 1] == '\n';
        if (line_start && text.compare(i, 3, "```") == 0) {
            fenced = !fenced;
            inline_code = false;
            text.replace(i, 3, "   ");
            i += 2;
            continue;
        }
        if (text[i] == '\n') {
            inline_code = false;
            continue;
        }
        const bool tick = text[i] == '`';
        if (fenced || inline_code || tick) text[i] = ' ';
        if (tick && !fenced) inline_code = !inline_code;
    }
    return text;
}

static xsynapse::note::Link read_link(std::string_view inside)
{
    xsynapse::note::Link link;
    const std::size_t bar = inside.find('|');
    std::string_view target = inside.substr(0, bar);

    if (bar != std::string_view::npos) link.text = inside.substr(bar + 1);
    const std::size_t hash = target.find('#');
    if (hash != std::string_view::npos) {
        link.section = target.substr(hash + 1);
        target = target.substr(0, hash);
    } else {
        // "id.2": a section by number
        const std::size_t dot = target.rfind('.');
        unsigned number = 0;
        if (dot != std::string_view::npos && is_id(target.substr(0, dot)) && read_number(target.substr(dot + 1), number)) {
            link.section = target.substr(dot + 1);
            target = target.substr(0, dot);
        }
    }
    link.target = target;
    return link;
}

std::vector<xsynapse::note::Link> xsynapse::note::links_of(std::string_view body)
{
    const std::string text = without_code(body);
    std::vector<xsynapse::note::Link> links;
    std::size_t start = text.find("[[");

    while (start != std::string::npos) {
        const std::size_t end = text.find("]]", start + 2);
        if (end == std::string::npos) break;
        const std::string_view inside = std::string_view(text).substr(start + 2, end - start - 2);
        if (!inside.empty() && inside.find('\n') == std::string_view::npos) links.push_back(read_link(inside));
        start = text.find("[[", end + 2);
    }
    return links;
}

std::vector<std::string> xsynapse::note::tags_of(std::string_view body)
{
    const std::string text = without_code(body);
    std::vector<std::string> tags;

    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] != '#' || (i > 0 && text[i - 1] != ' ' && text[i - 1] != '\n' && text[i - 1] != '(')) continue;
        std::size_t end = i + 1;
        bool letter = false; // "#12" is a number, not a tag
        while (end < text.size()) {
            const unsigned char c = static_cast<unsigned char>(text[end]);
            if (c < 0x80 && !std::isalnum(c) && c != '-' && c != '_' && c != '/') break;
            letter = letter || c >= 0x80 || std::isalpha(c);
            ++end;
        }
        std::string tag = text.substr(i + 1, end - i - 1);
        if (letter && std::ranges::find(tags, tag) == tags.end()) tags.push_back(std::move(tag));
        i = end - 1;
    }
    return tags;
}
