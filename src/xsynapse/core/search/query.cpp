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
##  @file query.cpp

File Description:
##  Reading of a search text
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/search/query.hpp"
#include "xsynapse/core/vault/places.hpp"
#include <algorithm>
#include <cctype>

static constexpr std::size_t SENTENCE = 5; // words from which the meaning is asked
static constexpr std::size_t PREFIX_FROM = 4; // bytes of a word also searched as a beginning

// A word the index can hold: a letter or a digit, in any language
static bool searchable(std::string_view word)
{
    return std::ranges::any_of(word, [](const char c) {
        const unsigned char byte = static_cast<unsigned char>(c);
        return byte >= 0x80 || std::isalnum(byte) != 0;
    });
}

static void add_word(xsynapse::search::Query& query, std::string_view word)
{
    if (word.starts_with("in:") && word.size() > 3) query.filter.folders.push_back(xsynapse::vault::safe_folder(word.substr(3)));
    else if (word.starts_with('#') && word.size() > 1) query.filter.tags.emplace_back(word.substr(1));
    else if (word.starts_with('-') && searchable(word.substr(1))) query.excluded.emplace_back(word.substr(1));
    else if (searchable(word)) {
        query.words.emplace_back(word);
        query.text += (query.text.empty() ? "" : " ") + std::string(word);
    }
}

xsynapse::search::Query xsynapse::search::parse_query(std::string_view text)
{
    xsynapse::search::Query query;

    if (text.size() > 2 && text.front() == '/' && text.back() == '/') {
        query.pattern = text.substr(1, text.size() - 2);
        return query;
    }
    std::size_t i = 0;
    while (i < text.size()) {
        if (std::isspace(static_cast<unsigned char>(text[i]))) {++i; continue;}
        if (text[i] == '"') {
            std::size_t end = text.find('"', i + 1);
            if (end == std::string_view::npos) end = text.size();
            const std::string_view phrase = text.substr(i + 1, end - i - 1);
            if (searchable(phrase)) {
                query.phrases.emplace_back(phrase);
                query.text += (query.text.empty() ? "" : " ") + std::string(phrase);
            }
            i = end + 1;
            continue;
        }
        std::size_t end = i;
        while (end < text.size() && !std::isspace(static_cast<unsigned char>(text[end])))
            ++end;
        add_word(query, text.substr(i, end - i));
        i = end;
    }
    return query;
}

std::string_view xsynapse::search::mode_name(const xsynapse::search::Mode mode)
{
    switch (mode) {
        case xsynapse::search::Mode::Exact:   return "exact";
        case xsynapse::search::Mode::Grep:    return "grep";
        case xsynapse::search::Mode::Fuzzy:   return "fuzzy";
        case xsynapse::search::Mode::Rank:    return "rank";
        case xsynapse::search::Mode::Meaning: return "meaning";
        case xsynapse::search::Mode::All:     return "all";
        default:                              return "auto";
    }
}

std::optional<xsynapse::search::Mode> xsynapse::search::mode_from(std::string_view name)
{
    for (const xsynapse::search::Mode mode: {xsynapse::search::Mode::Auto, xsynapse::search::Mode::Exact,
            xsynapse::search::Mode::Grep, xsynapse::search::Mode::Fuzzy, xsynapse::search::Mode::Rank,
            xsynapse::search::Mode::Meaning, xsynapse::search::Mode::All})
        if (xsynapse::search::mode_name(mode) == name) return mode;
    return std::nullopt;
}

xsynapse::search::Mode xsynapse::search::choose_mode(const xsynapse::search::Query& query, std::string_view text, const bool meaning)
{
    if (!query.pattern.empty()) return xsynapse::search::Mode::Grep;
    if (!query.phrases.empty() && text.find('"') != std::string_view::npos) return xsynapse::search::Mode::Exact;
    if (meaning && query.words.size() >= SENTENCE) return xsynapse::search::Mode::Meaning;
    return xsynapse::search::Mode::Rank;
}

// "..." with its quotes doubled: nothing of the text is read as an FTS5 operator
static std::string fts_term(std::string_view word)
{
    std::string result = "\"";

    for (const char c: word) {
        result += c;
        if (c == '"') result += c;
    }
    return result + "\"";
}

std::string xsynapse::search::fts_query(const xsynapse::search::Query& query, const bool any)
{
    const std::string_view joint = any ? " OR " : " AND ";
    std::string wanted;

    for (const std::string& phrase: query.phrases)
        wanted += (wanted.empty() ? "" : std::string(joint)) + fts_term(phrase);
    for (const std::string& word: query.words) {
        const bool prefix = any && word.size() >= PREFIX_FROM;
        wanted += (wanted.empty() ? "" : std::string(joint)) + fts_term(word) + (prefix ? "*" : "");
    }
    if (wanted.empty()) return "";
    std::string result = "(" + wanted + ")";
    for (const std::string& word: query.excluded)
        result += " NOT " + fts_term(word);
    return result;
}
