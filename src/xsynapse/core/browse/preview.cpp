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
##  @file preview.cpp

File Description:
##  The two layers of a note as Markdown, shown while it is written
\**************************************************************/

#include "xsynapse/core/browse/preview.hpp"
#include <algorithm>
#include <cctype>

// Kept readable in an address: the rest as %XX
static std::string escaped(std::string_view text)
{
    static constexpr std::string_view DIGITS = "0123456789ABCDEF";
    std::string result;

    for (const char c: text) {
        const unsigned char byte = static_cast<unsigned char>(c);
        if (std::isalnum(byte) || c == '-' || c == '_' || c == '.' || c == '#') result += c;
        else result += {'%', DIGITS[byte >> 4], DIGITS[byte & 0xF]};
    }
    return result;
}

// One line outside of code blocks, `code` kept
static std::string linked(std::string_view line)
{
    std::string result;
    bool code = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '`') code = !code;
        const std::size_t end = !code && line.substr(i).starts_with("[[") ? line.find("]]", i + 2) : std::string_view::npos;
        if (end == std::string_view::npos) {
            result += line[i];
            continue;
        }
        const std::string_view inside = line.substr(i + 2, end - i - 2);
        const std::size_t bar = inside.find('|');
        const std::string_view target = inside.substr(0, bar);
        const std::string_view text = bar == std::string_view::npos ? target : inside.substr(bar + 1);
        result += '[';
        result += text;
        result += "](";
        result += xsynapse::browse::LINK_SCHEME;
        result += escaped(target) + ")";
        i = end + 1;
    }
    return result;
}

std::string xsynapse::browse::markdown_links(std::string_view body)
{
    std::string result;
    bool fenced = false;
    std::size_t start = 0;

    while (start <= body.size()) {
        const std::size_t end = std::min(body.find('\n', start), body.size());
        const std::string_view line = body.substr(start, end - start);
        const bool fence = line.starts_with("```") || line.starts_with("~~~");
        if (start > 0) result += '\n';
        result += fence || fenced ? std::string(line) : linked(line);
        if (fence) fenced = !fenced;
        start = end + 1;
    }
    return result;
}

std::string xsynapse::browse::preview_markdown(const xsynapse::note::Note& note, const bool brief_only)
{
    std::string text = "# " + note.title + "\n\n";

    if (!note.tags.empty()) {
        for (const std::string& tag: note.tags)
            text += "`#" + tag + "` ";
        text += "\n\n";
    }
    for (const xsynapse::note::Section& section: note.sections) {
        text += "## " + std::to_string(section.number) + " · " + section.name + "\n\n";
        if (section.automatic) text += "*Brief cut out by an import: to rewrite.*\n\n";
        // Each line stays a line
        for (const char c: xsynapse::browse::markdown_links(section.brief))
            text += c == '\n' ? std::string("  \n") : std::string(1, c);
        text += "\n\n";
        if (brief_only || section.detail.empty()) continue;
        text += "---\n\n" + xsynapse::browse::markdown_links(section.detail) + "\n\n";
    }
    return text;
}
