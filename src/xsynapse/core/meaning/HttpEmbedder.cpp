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
#include <x/app/process/Command.hpp>
#include <x/app/paths/files.hpp>
#include <nlohmann/json.hpp>
#include <x/app/system.hpp>
#include <algorithm>
#include <cstdlib>
#include <atomic>

static constexpr std::size_t MOST_ANSWER = 16 * 1024 * 1024; // bytes
static constexpr std::chrono::seconds MOST_WAIT{120}; // a model loading on a small machine

// Removed whatever happens
class Passing {
    private:
        std::filesystem::path _file;

    public:

        inline const std::filesystem::path& file(void) const {return this->_file;};

        Passing(const std::filesystem::path& folder, const char* kind, std::string_view content);

        ~Passing(void)
        {
            std::error_code error;

            (void)std::filesystem::remove(this->_file, error);
        };

        Passing(const Passing&) = delete;
        Passing& operator=(const Passing&) = delete;
};

Passing::Passing(const std::filesystem::path& folder, const char* kind, std::string_view content)
{
    static std::atomic<unsigned> counter = 0;

    this->_file = folder / (std::string(kind) + "." + std::to_string(x::app::process_id()) + "." + std::to_string(counter++));
    x::app::write_file(this->_file, content);
}

static std::string post(const std::filesystem::path& folder, const std::string& url, const std::string& body)
{
    const Passing request(folder, "request", body);
    const char* key = std::getenv("XSYNAPSE_VECTORS_KEY");
    // The key is never an argument: other users can read those
    const Passing header(folder, "header", key == nullptr ? "" : "Authorization: Bearer " + std::string(key) + "\n");
    std::vector<std::string> arguments = {
        "--silent", "--show-error", "--fail-with-body", "--proto", "=http,https",
        "--header", "Content-Type: application/json", "--data-binary", "@" + request.file().string(),
    };

    if (key != nullptr) arguments.insert(arguments.end(), {"--header", "@" + header.file().string()});
    arguments.insert(arguments.end(), {"--url", url});
    const x::app::CommandResult result = x::app::run_command("curl", arguments, {.timeout = MOST_WAIT, .limit = MOST_ANSWER});
    if (result.code != 0 || result.truncated)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read,
            "model server " + url + ": " + (result.timedOut ? std::string("no answer") : result.output.substr(0, 300)));
    return result.output;
}

xsynapse::meaning::Poster xsynapse::meaning::curl_post(const std::filesystem::path& folder)
{
    return [folder](const std::string& url, const std::string& body) {return post(folder, url, body);};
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
