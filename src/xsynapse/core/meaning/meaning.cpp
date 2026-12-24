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
##  @file meaning.cpp

File Description:
##  Vectors of the sections and search by meaning
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/meaning/HttpEmbedder.hpp"
#include "xsynapse/core/meaning/meaning.hpp"
#include "xsynapse/core/meaning/codec.hpp"
#include <algorithm>
#include <cstdint>

static constexpr std::size_t BATCH = 32; // sections of one request
static constexpr std::size_t LONGEST = 4000; // bytes of a section read by the model

struct LastQuestion {
    std::string text;
    std::string vector;
};

static std::string text_of(const xsynapse::index::SectionRow& section)
{
    std::string text = section.name + "\n" + section.brief + "\n" + section.detail;

    if (text.size() <= LONGEST) return text;
    std::size_t end = LONGEST;
    // Not in the middle of a UTF-8 character
    while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xC0) == 0x80)
        --end;
    text.resize(end);
    return text;
}

std::size_t xsynapse::meaning::fill(xsynapse::index::Index& index, xsynapse::meaning::IEmbedder& embedder, const std::size_t most)
{
    const std::string key = embedder.key();
    std::size_t done = 0;

    while (done < most) {
        const std::vector<xsynapse::index::SectionRow> sections = index.withoutVector(key, std::min(BATCH, most - done));
        // Every section has its vector
        if (sections.empty()) break;
        std::vector<std::string> texts;
        for (const xsynapse::index::SectionRow& section: sections)
            texts.push_back(text_of(section));
        const std::vector<std::vector<float>> vectors = embedder.embed(texts);
        if (vectors.size() != sections.size())
            throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "model: one vector by text expected");
        for (std::size_t i = 0; i < sections.size(); ++i)
            index.putVector(sections[i], key, xsynapse::meaning::quantize(vectors[i], embedder.dimensions()));
        done += sections.size();
    }
    return done;
}

static std::vector<xsynapse::index::Scored> closest(const xsynapse::index::Index& index, const std::string& key,
    const std::string& question, const xsynapse::index::Filter& filter, const std::size_t limit)
{
    std::vector<xsynapse::index::Scored> found;

    index.forEachVector(key, filter, [&](const std::int64_t row, std::string_view bytes) {
        found.push_back({row, xsynapse::meaning::similarity(question, bytes)});
    });
    const std::size_t kept = std::min(limit, found.size());
    std::ranges::partial_sort(found, found.begin() + static_cast<std::ptrdiff_t>(kept),
        [](const xsynapse::index::Scored& a, const xsynapse::index::Scored& b) {return a.score > b.score;});
    found.resize(kept);
    return found;
}

xsynapse::search::Ranker xsynapse::meaning::ranker(std::shared_ptr<xsynapse::meaning::IEmbedder> embedder)
{
    // Every vault is asked the same question: the model is called once
    const std::shared_ptr<LastQuestion> last = std::make_shared<LastQuestion>();

    return [embedder, last](const xsynapse::index::Index& index, const std::string& text,
        const xsynapse::index::Filter& filter, const std::size_t limit) {
        if (last->text != text || last->vector.empty()) {
            const std::vector<std::vector<float>> vectors = embedder->embed({embedder->asQuery(text)});
            if (vectors.empty())
                throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "model: no vector for the question");
            last->vector = xsynapse::meaning::quantize(vectors.front(), embedder->dimensions());
            last->text = text;
        }
        return closest(index, embedder->key(), last->vector, filter, limit);
    };
}

std::shared_ptr<xsynapse::meaning::IEmbedder> xsynapse::meaning::embedder_of(const xsynapse::settings::Vectors& settings,
    const std::filesystem::path& cache, std::function<bool(void)> cancelled)
{
    if (!settings.enabled || settings.model.empty()) return nullptr;
    if (!settings.remote && !xsynapse::meaning::is_local(settings.url))
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnauthorizedCall,
            "the text of the notes would be sent to " + settings.url + ": agree with `xsynapse settings vectors.remote true`");
    return std::make_shared<xsynapse::meaning::HttpEmbedder>(settings, xsynapse::meaning::curl_post(cache, std::move(cancelled)));
}
