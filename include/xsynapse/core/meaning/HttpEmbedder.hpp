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
##  @file HttpEmbedder.hpp

File Description:
##  The vectors of a model server: Ollama, or any server of the OpenAI shape
\**************************************************************/

#ifndef HTTPEMBEDDER_H
    #define HTTPEMBEDDER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../settings/Settings.hpp" // xsynapse::settings::Vectors
    #include "IEmbedder.hpp"            // xsynapse::meaning::IEmbedder
    #include <string_view>              // std::string_view
    #include <functional>               // std::function
    #include <filesystem>               // std::filesystem::path
    #include <string>                   // std::string
    #include <vector>                   // std::vector

    //----------------------------------------------------------------//
    /* TYPEDEF */

namespace xsynapse::meaning { // namespace start

// The answer to a JSON body posted to an address
using Poster = std::function<std::string(const std::string&, const std::string&)>;

    //----------------------------------------------------------------//
    /* CLASS */

class HttpEmbedder: public xsynapse::meaning::IEmbedder {
    private:
        xsynapse::settings::Vectors _settings;
        xsynapse::meaning::Poster _post;

    public:

        // ---------- Pre-Function -------- //

        _nodiscard std::vector<std::vector<float>> embed(const std::vector<std::string>& texts) override;
        _nodiscard std::string asQuery(std::string_view text) const override;

        // ------------ Function ---------- //

        _nodiscard std::string key(void) const override     {return this->_settings.model + "@" + std::to_string(this->_settings.dimensions);};
        _nodiscard unsigned dimensions(void) const override {return this->_settings.dimensions;};

        // ---------- Constructor --------- //

        HttpEmbedder(xsynapse::settings::Vectors settings, xsynapse::meaning::Poster post): _settings{std::move(settings)}, _post{std::move(post)} { /* Nothing */ };
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// Where the texts are posted
_nodiscard std::string endpoint(const xsynapse::settings::Vectors& settings);
_nodiscard std::string request_body(const std::string& model, const std::vector<std::string>& texts);
// Throws Parser: not an answer of this shape, or not `expected` vectors
_nodiscard std::vector<std::vector<float>> read_answer(std::string_view api, const std::string& answer, const std::size_t expected);
// The address of this computer: nothing of a note leaves it
_nodiscard bool is_local(std::string_view url);
/*
 * Posts with curl, the body passing by a private file of `folder`. XSYNAPSE_VECTORS_KEY is the key of the server.
 * `cancelled` is asked while the answer is waited for: true ends the request, which then throws
*/
_nodiscard xsynapse::meaning::Poster curl_post(const std::filesystem::path& folder, std::function<bool(void)> cancelled = {});

} // namespace end

#endif /* HTTPEMBEDDER_H */
