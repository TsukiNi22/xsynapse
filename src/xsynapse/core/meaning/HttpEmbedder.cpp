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
##  @file HttpEmbedder.cpp

File Description:
##  The vectors of a model server: Ollama, or any server of the OpenAI shape
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/meaning/HttpEmbedder.hpp"
#include <x/net/http/client.hpp>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cstdlib>
#include <chrono>
#include <future>
#include <thread>

static constexpr std::size_t MOST_ANSWER = 16 * 1024 * 1024; // bytes
static constexpr std::chrono::seconds MOST_WAIT{120}; // a model loading on a small machine
static constexpr std::chrono::milliseconds POLL{50};  // then `cancelled` is asked again

// fetch has no way out before its answer: it waits on a thread of its own, left behind when nobody waits any more
static x::net::ClientResponse answer_of(x::net::ClientRequest request, const std::string& where,
    const std::function<bool(void)>& cancelled)
{
    if (!cancelled) return x::net::fetch(request);
    if (cancelled()) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, where + "cancelled");

    std::packaged_task<x::net::ClientResponse(void)> task([request = std::move(request)](void) {return x::net::fetch(request);});
    std::future<x::net::ClientResponse> answer = task.get_future();
    std::thread(std::move(task)).detach();
    while (answer.wait_for(POLL) != std::future_status::ready)
        if (cancelled()) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, where + "cancelled");
    return answer.get();
}

static std::string post(const std::string& url, const std::string& body, const std::function<bool(void)>& cancelled)
{
    const std::string where = "model server " + url + ": ";
    const char* key = std::getenv("XSYNAPSE_VECTORS_KEY");
    x::net::ClientRequest request;
    x::net::ClientResponse response;

    request.method = "POST";
    request.url = url;
    request.headers.emplace_back("Content-Type", "application/json");
    if (key != nullptr) request.headers.emplace_back("Authorization", "Bearer " + std::string(key));
    request.body = body;
    request.timeout = MOST_WAIT;
    request.limit = MOST_ANSWER;
    try {
        response = answer_of(std::move(request), where, cancelled);
    } catch (const utils::exception::IException& error) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, where + error.info());
    }
    if (response.status < 200 || response.status >= 300)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read,
            where + "status " + std::to_string(response.status) + " " + response.body.substr(0, 300));
    return std::move(response.body);
}

xsynapse::meaning::Poster xsynapse::meaning::http_post(std::function<bool(void)> cancelled)
{
    return [cancelled = std::move(cancelled)](const std::string& url, const std::string& body) {
        return post(url, body, cancelled);
    };
}

std::string xsynapse::meaning::endpoint(const xsynapse::settings::Vectors& settings)
{
    std::string url = settings.url;

    while (url.ends_with('/'))
        url.pop_back();
    if (settings.api == "ollama") return url + "/api/embed";
    if (url.ends_with("/v1")) return url + "/embeddings";
    return url + "/v1/embeddings";
}

std::string xsynapse::meaning::request_body(const std::string& model, const std::vector<std::string>& texts)
{
    // A broken character of a note is replaced, not a reason to stop
    return nlohmann::json({{"model", model}, {"input", texts}}).dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
}

std::vector<std::vector<float>> xsynapse::meaning::read_answer(std::string_view api, const std::string& answer, const std::size_t expected)
{
    std::vector<std::vector<float>> vectors;

    try {
        const nlohmann::json document = nlohmann::json::parse(answer);
        if (api == "ollama") {
            for (const nlohmann::json& vector: document.at("embeddings"))
                vectors.push_back(vector.get<std::vector<float>>());
        } else {
            for (const nlohmann::json& entry: document.at("data"))
                vectors.push_back(entry.at("embedding").get<std::vector<float>>());
        }
    } catch (const nlohmann::json::exception& error) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, std::string("answer of the model server: ") + error.what());
    }
    if (vectors.size() != expected || std::ranges::any_of(vectors, [](const std::vector<float>& vector) {return vector.empty();}))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "answer of the model server: vectors missing");
    return vectors;
}

bool xsynapse::meaning::is_local(std::string_view url)
{
    const std::size_t scheme = url.find("://");

    if (scheme == std::string_view::npos) return false;
    std::string_view host = url.substr(scheme + 3);
    host = host.substr(0, host.find_first_of("/?#"));
    // A user part or a backslash can make another host look like this one
    if (host.find_first_of("@\\") != std::string_view::npos) return false;
    if (host.starts_with("[")) return host.starts_with("[::1]") && (host.size() == 5 || host[5] == ':');
    host = host.substr(0, host.find(':'));
    if (host == "localhost") return true;
    // An address of 127/8, not a name that starts like one
    return host.starts_with("127.") && host.find_first_not_of("0123456789.") == std::string_view::npos
        && std::ranges::count(host, '.') == 3;
}

std::vector<std::vector<float>> xsynapse::meaning::HttpEmbedder::embed(const std::vector<std::string>& texts)
{
    const std::string answer = this->_post(xsynapse::meaning::endpoint(this->_settings),
        xsynapse::meaning::request_body(this->_settings.model, texts));

    return xsynapse::meaning::read_answer(this->_settings.api, answer, texts.size());
}

std::string xsynapse::meaning::HttpEmbedder::asQuery(std::string_view text) const
{
    // Asked by the model card of the Qwen3 embedding models
    if (this->_settings.model.find("qwen3-embedding") != std::string::npos)
        return "Instruct: Given a search query, retrieve relevant passages that answer the query\nQuery:" + std::string(text);
    return std::string(text);
}
