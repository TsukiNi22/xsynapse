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
##  @file fuzzy.cpp

File Description:
##  Closest words of the vocabulary
\**************************************************************/

#define _Attribute
#define _C2DMP
#include <utils/utils.hpp>
#include "xsynapse/core/search/fuzzy.hpp"
#include <x/app/text.hpp>
#include <algorithm>
#include <utility>

static constexpr std::size_t LENGTH_GAP = 3; // bytes between a word and a candidate
static constexpr std::size_t SHORTEST = 3; // a shorter word has no useful neighbour

std::vector<std::string> xsynapse::search::closest_words(std::string_view word, const std::vector<std::string>& terms, const std::size_t most)
{
    const std::string wanted = x::app::lower(word);
    std::vector<std::pair<float, const std::string*>> close;
    std::vector<std::string> result;

    for (const std::string& term: terms)
        if (term.starts_with(wanted)) return {wanted};
    if (wanted.size() < SHORTEST) return result;

    for (const std::string& term: terms) {
        const std::size_t gap = term.size() > wanted.size() ? term.size() - wanted.size() : wanted.size() - term.size();
        if (gap > LENGTH_GAP || term.size() < SHORTEST) continue;
        // Lower is closer: identical is about -2 per character, unrelated words are not below 0
        const float distance = utils::algorithms::c2dmp::c2dmp<>(wanted, term);
        if (distance < -static_cast<float>(wanted.size()) / 2) close.emplace_back(distance, &term);
    }
    std::ranges::sort(close, [](const std::pair<float, const std::string*>& left, const std::pair<float, const std::string*>& right) {
        return left.first != right.first ? left.first < right.first : *left.second < *right.second;
    });
    for (std::size_t i = 0; i < close.size() && i < most; ++i)
        result.push_back(*close[i].second);
    return result;
}
