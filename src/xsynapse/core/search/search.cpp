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
##  @file search.cpp

File Description:
##  The modes of search and their fusion
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/search/search.hpp"
#include "xsynapse/core/search/fuzzy.hpp"
#include "xsynapse/core/search/grep.hpp"
#include <x/app/text.hpp>
#include <algorithm>
#include <optional>
#include <cstdint>
#include <utility>
#include <map>

static constexpr std::size_t POOL = 100; // sections ranked before the cut
static constexpr double CUT = 0.5; // of the best score, below: not worth its tokens
static constexpr double FUSION = 60.0; // constant of the reciprocal rank fusion

// One section of one vault with its score
struct Candidate {
    const xsynapse::index::Index* index = nullptr;
    std::int64_t row = 0;
    double score = 0;
};

static void sort_candidates(std::vector<Candidate>& candidates)
{
    std::ranges::stable_sort(candidates, [](const Candidate& left, const Candidate& right) {return left.score > right.score;});
}

static std::vector<Candidate> ranked(const std::vector<const xsynapse::index::Index*>& indexes, const std::string& fts, const xsynapse::index::Filter& filter)
{
    std::vector<Candidate> candidates;

    if (fts.empty()) return candidates;
    for (const xsynapse::index::Index* index: indexes)
        for (const xsynapse::index::Scored& found: index->match(fts, filter, POOL))
            candidates.push_back({.index = index, .row = found.row, .score = found.score});
    sort_candidates(candidates);
    return candidates;
}

// Words asked replaced by the ones the vaults hold
static std::vector<Candidate> fuzzy(const std::vector<const xsynapse::index::Index*>& indexes, const xsynapse::search::Query& query, const xsynapse::index::Filter& filter)
{
    std::vector<Candidate> candidates;

    for (const xsynapse::index::Index* index: indexes) {
        const std::vector<std::string> terms = index->terms();
        xsynapse::search::Query close = query;
        close.words.clear();
        for (const std::string& word: query.words) {
            const std::vector<std::string> found = xsynapse::search::closest_words(word, terms);
            close.words.insert(close.words.end(), found.begin(), found.end());
        }
        const std::string fts = xsynapse::search::fts_query(close, true);
        if (fts.empty()) continue;
        for (const xsynapse::index::Scored& found: index->match(fts, filter, POOL))
            candidates.push_back({.index = index, .row = found.row, .score = found.score});
    }
    sort_candidates(candidates);
    return candidates;
}

static std::vector<Candidate> meant(const std::vector<const xsynapse::index::Index*>& indexes, const xsynapse::search::Query& query,
    const xsynapse::index::Filter& filter, const xsynapse::search::Ranker& meaning, std::vector<std::string>& warnings)
{
    std::vector<Candidate> candidates;

    if (!meaning || query.text.empty()) return candidates;
    try {
        for (const xsynapse::index::Index* index: indexes)
            for (const xsynapse::index::Scored& found: meaning(*index, query.text, filter, POOL))
                candidates.push_back({.index = index, .row = found.row, .score = found.score});
    } catch (const utils::exception::IException& error) {
        // The words still answer without the model server
        warnings.emplace_back(std::string("no search by meaning: ") + error.info());
        return {};
    }
    sort_candidates(candidates);
    return candidates;
}

static std::vector<Candidate> grep(const std::vector<const xsynapse::index::Index*>& indexes, const std::string& expression, const xsynapse::index::Filter& filter)
{
    const xsynapse::search::Pattern pattern(expression);
    std::vector<Candidate> candidates;

    for (const xsynapse::index::Index* index: indexes) {
        index->forEachSection(filter, [&](const xsynapse::index::SectionRow& section) {
            const double score = 3.0 * static_cast<double>(pattern.count(section.name))
                + 2.0 * static_cast<double>(pattern.count(section.brief)) + static_cast<double>(pattern.count(section.detail));
            if (score > 0) candidates.push_back({.index = index, .row = section.row, .score = score});
            return true;
        });
    }
    sort_candidates(candidates);
    return candidates;
}

// Reciprocal rank fusion: the scores of the lists cannot be compared, the places can
static std::vector<Candidate> fuse(const std::vector<std::vector<Candidate>>& lists)
{
    std::map<std::pair<const xsynapse::index::Index*, std::int64_t>, double> scores;
    std::vector<Candidate> candidates;

    for (const std::vector<Candidate>& list: lists)
        for (std::size_t i = 0; i < list.size(); ++i)
            scores[{list[i].index, list[i].row}] += 1.0 / (FUSION + static_cast<double>(i));
    for (const auto &[key, score]: scores)
        candidates.push_back({.index = key.first, .row = key.second, .score = score});
    sort_candidates(candidates);
    return candidates;
}

std::string xsynapse::search::summary_of(const xsynapse::index::SectionRow& section, const std::vector<std::string>& words, const std::size_t length)
{
    const std::string& body = section.brief.empty() ? section.detail : section.brief;
    std::string_view best;
    std::size_t score = 0;
    std::size_t start = 0;

    while (start < body.size()) {
        std::size_t end = body.find('\n', start);
        if (end == std::string::npos) end = body.size();
        const std::string_view line = std::string_view(body).substr(start, end - start);
        const std::string lowered = x::app::lower(line);
        const std::size_t found = static_cast<std::size_t>(std::ranges::count_if(words,
            [&](const std::string& word) {return lowered.find(x::app::lower(word)) != std::string::npos;}));
        if (!line.empty() && (best.empty() || found > score)) {
            best = line;
            score = found;
        }
        start = end + 1;
    }

    // Cut between two characters of UTF-8
    std::size_t characters = 0;
    for (std::size_t i = 0; i < best.size(); ++i) {
        if ((static_cast<unsigned char>(best[i]) & 0xc0) == 0x80) continue;
        if (characters++ == length) return std::string(best.substr(0, i)) + "…";
    }
    return std::string(best);
}

static std::vector<Candidate> candidates_of(const std::vector<const xsynapse::index::Index*>& indexes, const xsynapse::search::Query& query,
    const xsynapse::index::Filter& filter, xsynapse::search::Results& results, const xsynapse::search::Ranker& meaning)
{
    std::vector<Candidate> found;

    switch (results.used) {
        case xsynapse::search::Mode::Grep:
            return grep(indexes, query.pattern, filter);
        case xsynapse::search::Mode::Exact:
            return ranked(indexes, xsynapse::search::fts_query(query, false), filter);
        case xsynapse::search::Mode::Fuzzy:
            return fuzzy(indexes, query, filter);
        case xsynapse::search::Mode::Meaning:
            found = meant(indexes, query, filter, meaning, results.warnings);
            if (!found.empty()) return found;
            results.used = xsynapse::search::Mode::Rank;
            return ranked(indexes, xsynapse::search::fts_query(query, true), filter);
        case xsynapse::search::Mode::All:
            return fuse({ranked(indexes, xsynapse::search::fts_query(query, true), filter), fuzzy(indexes, query, filter),
                meant(indexes, query, filter, meaning, results.warnings)});
        default:
            return ranked(indexes, xsynapse::search::fts_query(query, true), filter);
    }
}

xsynapse::search::Results xsynapse::search::search(const std::vector<const xsynapse::index::Index*>& indexes, std::string_view text,
    const xsynapse::search::Options& options, const xsynapse::search::Ranker& meaning)
{
    xsynapse::search::Query query = xsynapse::search::parse_query(text);
    xsynapse::search::Results results;

    // A grep asked without its slashes is the whole text
    if (options.mode == xsynapse::search::Mode::Grep && query.pattern.empty()) query.pattern = text;
    query.filter.folders.insert(query.filter.folders.end(), options.folders.begin(), options.folders.end());
    results.used = options.mode != xsynapse::search::Mode::Auto ? options.mode
        : xsynapse::search::choose_mode(query, text, static_cast<bool>(meaning));

    std::vector<Candidate> candidates = candidates_of(indexes, query, query.filter, results, meaning);
    if (candidates.empty() && options.mode == xsynapse::search::Mode::Auto && results.used == xsynapse::search::Mode::Rank) {
        results.used = xsynapse::search::Mode::Fuzzy;
        candidates = candidates_of(indexes, query, query.filter, results, meaning);
    }

    // A match of words or of a pattern is a match: only the ranked ones are cut
    const bool cut = results.used != xsynapse::search::Mode::Exact && results.used != xsynapse::search::Mode::Grep;
    std::vector<std::string> words = query.words;
    words.insert(words.end(), query.phrases.begin(), query.phrases.end());
    for (const Candidate& candidate: candidates) {
        if (results.hits.size() >= options.most) break;
        if (cut && candidate.score < candidates.front().score * CUT) break;
        const std::optional<xsynapse::index::SectionRow> section = candidate.index->section(candidate.row);
        if (!section) continue;
        const std::optional<xsynapse::index::NoteInfo> note = candidate.index->note(section->path);
        if (!note) continue;
        results.hits.push_back({
            .vault = candidate.index->vault().name(), .id = note->id, .path = note->path, .title = note->title,
            .number = section->number, .section = section->name,
            .summary = xsynapse::search::summary_of(*section, words), .score = candidate.score,
        });
    }
    return results;
}
