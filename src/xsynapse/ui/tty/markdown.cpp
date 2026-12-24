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
##  Markdown to terminal lines: only what the preview of a note writes
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/ui/tty/markdown.hpp"
#include <x/term/text/layout.hpp>
#include <algorithm>

// A link "[text](target)" starting at `from`: its text added, the place after it given. `from` when it is none
static std::size_t take_link(std::string_view text, const std::size_t from, std::string& out)
{
    const std::size_t close = text.find("](", from + 1);

    if (close == std::string_view::npos) return from;
    const std::size_t end = text.find(')', close + 2);
    if (end == std::string_view::npos) return from;
    out += text.substr(from + 1, close - from - 1);
    return end + 1;
}

std::string xsynapse::tty::plain_inline(std::string_view text)
{
    std::string out;
    std::size_t i = 0;

    while (i < text.size()) {
        if (text[i] == '`') {
            ++i;
        } else if (text.substr(i).starts_with("**")) {
            i += 2;
        } else if (const std::size_t after = text[i] == '[' ? take_link(text, i, out) : i; after != i) {
            i = after;
        } else {
            out += text[i];
            ++i;
        }
    }
    return out;
}

static void add_wrapped(std::vector<xsynapse::tty::Line>& lines, const xsynapse::tty::Line& line, const int width)
{
    for (std::string& part: x::term::wrap_text(line.text, width))
        lines.push_back({std::move(part), line.tone, line.bold});
}

static xsynapse::tty::Line styled(std::string_view raw, const bool unicode)
{
    const std::size_t level = std::min(raw.find_first_not_of('#'), raw.size());

    if (level > 0 && level < raw.size() && raw[level] == ' ')
        return {xsynapse::tty::plain_inline(raw.substr(level + 1)), x::design::Tone::Accent, true};
    if (raw.starts_with("> "))
        return {(unicode ? "│ " : "| ") + xsynapse::tty::plain_inline(raw.substr(2)), x::design::Tone::Muted, false};
    if (raw.starts_with("- ") || raw.starts_with("* "))
        return {(unicode ? "• " : "- ") + xsynapse::tty::plain_inline(raw.substr(2)), x::design::Tone::Normal, false};
    return {xsynapse::tty::plain_inline(raw), x::design::Tone::Normal, false};
}

std::vector<xsynapse::tty::Line> xsynapse::tty::render_markdown(std::string_view markdown, const int width, const bool unicode)
{
    std::vector<xsynapse::tty::Line> lines;
    bool code = false;
    std::size_t start = 0;

    if (width <= 0) return lines;
    while (start < markdown.size()) {
        const std::size_t end = std::min(markdown.find('\n', start), markdown.size());
        std::string_view raw = markdown.substr(start, end - start);

        start = end + 1;
        // Two spaces at the end only ask for the line break already there
        while (!raw.empty() && (raw.back() == ' ' || raw.back() == '\r')) raw.remove_suffix(1);
        if (raw.starts_with("```")) {
            code = !code;
            continue;
        }
        if (code) {
            add_wrapped(lines, {std::string(raw), x::design::Tone::Info, false}, width);
        } else if (raw == "---") {
            std::string rule;
            for (int i = 0; i < width; ++i)
                rule += unicode ? "─" : "-";
            lines.push_back({std::move(rule), x::design::Tone::Muted, false});
        } else if (raw.empty()) {
            lines.push_back({});
        } else {
            add_wrapped(lines, styled(raw, unicode), width);
        }
    }
    return lines;
}
