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
##  @file draft.cpp

File Description:
##  Reading of a written text
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/agent/draft.hpp"
#include "xsynapse/core/note/format.hpp"

static std::string_view trim(std::string_view text)
{
    while (!text.empty() && (text.front() == ' ' || text.front() == '\t'))
        text.remove_prefix(1);
    while (!text.empty() && (text.back() == ' ' || text.back() == '\t' || text.back() == '\r'))
        text.remove_suffix(1);
    return text;
}

// The "#tag" words at the end of the title line are its tags
static void read_title(xsynapse::agent::Draft& draft, std::string_view line)
{
    std::string_view rest = trim(line);

    while (!rest.empty()) {
        const std::size_t space = rest.find_last_of(' ');
        const std::string_view word = space == std::string_view::npos ? rest : rest.substr(space + 1);
        if (word.size() < 2 || word.front() != '#') break;
        draft.tags.insert(draft.tags.begin(), std::string(word.substr(1)));
        rest = space == std::string_view::npos ? std::string_view() : trim(rest.substr(0, space));
    }
    draft.title = std::string(rest);
}

static void close_part(xsynapse::agent::Draft& draft, xsynapse::agent::Part& part, const bool named)
{
    part.brief = xsynapse::note::trim_body(part.brief);
    part.detail = xsynapse::note::trim_body(part.detail);
    if (named || !part.brief.empty() || !part.detail.empty()) draft.parts.push_back(part);
    part = {};
}

xsynapse::agent::Draft xsynapse::agent::parse_draft(std::string_view text)
{
    xsynapse::agent::Draft draft;
    xsynapse::agent::Part part;
    bool named = false;   // the part was opened by "=="
    bool detail = false;  // after "++"
    bool fenced = false;  // in a code block
    bool started = false; // a line that is not blank was read
    std::size_t start = 0;

    while (start < text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string_view::npos) end = text.size();
        std::string_view line = text.substr(start, end - start);
        start = end + 1;
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (!started && trim(line).empty()) continue;
        if (!started && line.starts_with("# ")) {
            started = true;
            read_title(draft, line.substr(2));
            continue;
        }
        started = true;
        if (!fenced && line.starts_with("== ")) {
            close_part(draft, part, named);
            part.name = std::string(trim(line.substr(3)));
            named = true;
            detail = false;
            continue;
        }
        if (!fenced && trim(line) == "++") {
            detail = true;
            continue;
        }
        if (line.starts_with("```")) fenced = !fenced;
        std::string& body = detail ? part.detail : part.brief;
        body.append(line);
        body += '\n';
    }
    close_part(draft, part, named);
    if (draft.title.empty() && draft.parts.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "nothing to write: \"# Title\", then \"== section\", short lines, \"++\", details");
    return draft;
}
