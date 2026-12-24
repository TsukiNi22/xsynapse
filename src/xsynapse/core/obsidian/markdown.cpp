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
##  @file markdown.cpp

File Description:
##  One Markdown note read as sections, and written back
\**************************************************************/

#include "xsynapse/core/obsidian/markdown.hpp"
#include "xsynapse/core/note/format.hpp"
#include <algorithm>
#include <sstream>
#include <utility>
#include <cctype>

static constexpr std::size_t SHORT = 200; // bytes a brief may keep without being cut
static constexpr std::string_view MARKER = "<!-- detail -->";

static std::string_view stripped(std::string_view text)
{
    while (!text.empty() && std::string_view(" \t\r\n").find(text.front()) != std::string_view::npos)
        text.remove_prefix(1);
    while (!text.empty() && std::string_view(" \t\r\n").find(text.back()) != std::string_view::npos)
        text.remove_suffix(1);
    return text;
}

// Blank lines around, not the indentation of the first one
static std::string_view without_blank_lines(std::string_view text)
{
    while (!text.empty()) {
        const std::size_t end = text.find('\n');
        if (!stripped(text.substr(0, end)).empty()) break;
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
    }
    while (!text.empty() && std::string_view(" \t\r\n").find(text.back()) != std::string_view::npos)
        text.remove_suffix(1);
    return text;
}

static bool is_key_line(std::string_view line)
{
    const std::size_t colon = line.find(": ");

    if (colon == std::string_view::npos || colon == 0 || colon > 30) return false;
    return std::ranges::all_of(line.substr(0, colon), [](const char c) {
        return static_cast<unsigned char>(c) >= 0x80 || std::isalnum(static_cast<unsigned char>(c)) || c == ' ' || c == '_' || c == '-';
    });
}

static bool all_key_lines(std::string_view paragraph)
{
    std::istringstream lines{std::string(paragraph)};
    std::string line;

    while (std::getline(lines, line))
        if (!is_key_line(line)) return false;
    return !paragraph.empty();
}

// A line starting with '!' is a capital fact in a brief: an embed must not become one
static std::string without_capitals(std::string_view brief)
{
    std::string result;

    for (std::size_t i = 0; i < brief.size(); ++i) {
        if (brief[i] == '!' && (i == 0 || brief[i - 1] == '\n') && i + 1 < brief.size() && brief[i + 1] == '[') result += ' ';
        result += brief[i];
    }
    return result;
}

static std::size_t end_of_sentence(std::string_view paragraph)
{
    for (std::size_t i = 0; i + 1 < paragraph.size() && i < SHORT; ++i) {
        const bool stop = paragraph[i] == '.' || paragraph[i] == '!' || paragraph[i] == '?';
        if (stop && (paragraph[i + 1] == ' ' || paragraph[i + 1] == '\n')) return i + 1;
    }
    std::size_t end = paragraph.rfind(' ', SHORT);
    if (end == std::string_view::npos || end == 0) end = std::min(SHORT, paragraph.size());
    // Not in the middle of a UTF-8 character
    while (end > 0 && end < paragraph.size() && (static_cast<unsigned char>(paragraph[end]) & 0xC0) == 0x80)
        --end;
    return end;
}

xsynapse::obsidian::Parts xsynapse::obsidian::split_brief(std::string_view body)
{
    const std::string_view text = without_blank_lines(body);

    if (text.size() <= SHORT) return {without_capitals(text), "", false};
    // A code block cannot be cut in two: everything is detail
    if (text.starts_with("```") || text.starts_with("~~~")) return {"", std::string(text), true};

    const std::size_t blank = text.find("\n\n");
    std::string_view paragraph = text.substr(0, blank);
    std::size_t end = paragraph.size();
    const bool keys = all_key_lines(paragraph);
    if (!keys && paragraph.size() > SHORT) {
        const bool listed = paragraph.starts_with("- ") || paragraph.starts_with("* ") || paragraph.starts_with("|") || paragraph.starts_with("> ");
        end = listed ? std::min(paragraph.find('\n'), paragraph.size()) : end_of_sentence(paragraph);
    }
    return {without_capitals(stripped(text.substr(0, end))), std::string(without_blank_lines(text.substr(end))), true};
}

static std::string unquoted(std::string_view value)
{
    value = stripped(value);
    if (value.size() >= 2 && (value.front() == '"' || value.front() == '\'') && value.back() == value.front())
        value = value.substr(1, value.size() - 2);
    return std::string(value);
}

static void add_values(std::vector<std::string>& into, std::string_view values, const bool tags)
{
    values = stripped(values);
    if (values.starts_with('[') && values.ends_with(']')) values = values.substr(1, values.size() - 2);
    std::size_t start = 0;
    while (start <= values.size()) {
        std::size_t end = values.find_first_of(tags ? ", " : ",", start);
        if (end == std::string_view::npos) end = values.size();
        std::string value = unquoted(values.substr(start, end - start));
        if (tags && value.starts_with('#')) value.erase(0, 1);
        if (!value.empty() && std::ranges::find(into, value) == into.end()) into.push_back(value);
        start = end + 1;
    }
}

// The front matter removed from `text`
static std::string read_front(std::string_view& text, xsynapse::obsidian::Page& page)
{
    if (!text.starts_with("---\n") && !text.starts_with("---\r\n")) return "";
    std::string properties;
    std::string key;
    std::size_t start = text.find('\n') + 1;

    while (start < text.size()) {
        const std::size_t end = std::min(text.find('\n', start), text.size());
        std::string_view line = text.substr(start, end - start);
        if (line.ends_with('\r')) line.remove_suffix(1);
        start = end + 1;
        if (line == "---" || line == "...") {
            text.remove_prefix(std::min(start, text.size()));
            return properties;
        }
        const bool continued = line.starts_with(' ') || line.starts_with('\t') || line.starts_with("- ");
        const std::size_t colon = line.find(':');
        if (!continued && colon != std::string_view::npos) key = line.substr(0, colon);
        const std::string_view value = continued ? stripped(line) : line.substr(colon == std::string_view::npos ? line.size() : colon + 1);
        if (key == "tags" || key == "tag") add_values(page.tags, continued && value.starts_with('-') ? value.substr(1) : value, true);
        else if (key == "aliases" || key == "alias") add_values(page.aliases, continued && value.starts_with('-') ? value.substr(1) : value, false);
        else properties += std::string(line) + "\n";
    }
    // Never closed: a rule line, not a front matter
    page.tags.clear();
    page.aliases.clear();
    return "";
}

static void add_page_section(xsynapse::obsidian::Page& page, std::string name, std::string_view body, const bool titled)
{
    xsynapse::note::Section section;
    const std::size_t marker = body.find(MARKER);

    // Nothing before the first heading
    if (!titled && stripped(body).empty()) return;
    section.name = name.empty() ? "note" : std::move(name);
    if (marker != std::string_view::npos) {
        section.brief = without_blank_lines(body.substr(0, marker));
        section.detail = without_blank_lines(body.substr(marker + MARKER.size()));
    } else {
        xsynapse::obsidian::Parts parts = xsynapse::obsidian::split_brief(body);
        section.brief = std::move(parts.brief);
        section.detail = std::move(parts.detail);
        section.automatic = parts.cut;
    }
    page.sections.push_back(std::move(section));
}

xsynapse::obsidian::Page xsynapse::obsidian::read_markdown(std::string_view text)
{
    xsynapse::obsidian::Page page;

    if (text.starts_with("\xEF\xBB\xBF")) text.remove_prefix(3);
    const std::string properties = read_front(text, page);
    if (!properties.empty())
        page.sections.push_back({.name = "properties", .brief = xsynapse::note::trim_body(properties)});

    std::istringstream lines{std::string(text)};
    std::string line;
    std::string name;
    std::string body;
    std::string fence; // open code block
    bool titled = false;
    while (std::getline(lines, line)) {
        if (line.ends_with('\r')) line.pop_back();
        const std::string_view start = stripped(line);
        if (fence.empty() && (start.starts_with("```") || start.starts_with("~~~"))) {
            fence = start.substr(0, 3);
        } else if (!fence.empty() && start.starts_with(fence)) {
            fence.clear();
        } else if (fence.empty() && (line.starts_with("# ") || line.starts_with("## "))) {
            add_page_section(page, name, body, titled);
            name = stripped(std::string_view(line).substr(line.find(' ') + 1));
            body.clear();
            titled = true;
            continue;
        }
        body += line + "\n";
    }
    add_page_section(page, name, body, titled);
    if (page.sections.empty()) page.sections.push_back({.name = "note"});
    return page;
}

std::string xsynapse::obsidian::write_markdown(const xsynapse::note::Note& note)
{
    std::string front;
    std::string body;

    for (const auto &[key, values]: {std::pair{"tags", &note.tags}, std::pair{"aliases", &note.aliases}}) {
        if (values->empty()) continue;
        front += std::string(key) + ":\n";
        for (const std::string& value: *values)
            front += "  - \"" + value + "\"\n";
    }
    for (std::size_t i = 0; i < note.sections.size(); ++i) {
        const xsynapse::note::Section& section = note.sections[i];
        if (i == 0 && section.name == "properties") {
            front += section.brief + "\n";
            continue;
        }
        if (!body.empty()) body += "\n";
        // A note of one plain text has no heading
        if (!body.empty() || section.name != "note") body += "## " + section.name + "\n\n";
        if (!section.brief.empty()) body += section.brief + "\n";
        body += std::string(MARKER) + "\n";
        if (!section.detail.empty()) body += section.detail + "\n";
    }
    return front.empty() ? body : "---\n" + front + "---\n\n" + body;
}
