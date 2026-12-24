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
##  @file secrets.cpp

File Description:
##  What looks like a password or a key, searched before anything is sent
\**************************************************************/

#include "xsynapse/core/sync/secrets.hpp"
#include <algorithm>
#include <regex>

static constexpr std::size_t LONGEST_LINE = 2000; // bytes searched: the regex of the library recurses

struct Shape {
    const char* kind;
    std::regex pattern;
};

static const std::vector<Shape>& shapes(void)
{
    static const std::vector<Shape> SHAPES = {
        {"private key", std::regex("-----BEGIN [A-Z ]*PRIVATE KEY-----")},
        {"AWS key", std::regex("AKIA[0-9A-Z]{16}")},
        {"GitHub token", std::regex("(gh[pousr]_[A-Za-z0-9]{36}|github_pat_[A-Za-z0-9_]{30,})")},
        {"API key", std::regex("(^|[^A-Za-z0-9_-])sk-[A-Za-z0-9_-]{20,}")},
        {"Slack token", std::regex("xox[baprs]-[A-Za-z0-9-]{10,}")},
        {"password or token", std::regex("(password|passwd|secret|token|api[_-]?key)[\"']?\\s*[:=]\\s*[\"']?[^\\s\"'<>{}$]{8,}", std::regex::icase)},
    };

    return SHAPES;
}

std::vector<xsynapse::sync::Secret> xsynapse::sync::find_secrets(std::string_view text)
{
    std::vector<xsynapse::sync::Secret> found;
    std::size_t start = 0;

    for (std::size_t line = 1; start < text.size(); ++line) {
        const std::size_t end = std::min(text.find('\n', start), text.size());
        const std::string content(text.substr(start, std::min(end - start, LONGEST_LINE)));
        start = end + 1;
        for (const Shape& shape: shapes()) {
            if (!std::regex_search(content, shape.pattern)) continue;
            found.push_back({shape.kind, line});
            break;
        }
    }
    return found;
}
