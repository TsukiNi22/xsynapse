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
##  @file Settings.hpp

File Description:
##  Settings of the user, settings.json of the settings folder
\**************************************************************/

#ifndef SETTINGS_H
    #define SETTINGS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <string>           // std::string
    #include <vector>           // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::settings { // namespace start

// The model server of the search by meaning
struct Vectors {
    bool enabled = false;
    std::string url = "http://127.0.0.1:11434"; // Ollama, or any OpenAI compatible server
    std::string model;
    std::string api = "ollama"; // "ollama" or "openai"
    unsigned dimensions = 0;    // 0: the ones of the model
    bool remote = false;        // agreed: texts leave the computer
};

struct Settings {
    std::string author = "you"; // signs the notes written by hand
    unsigned hits = 5;
    std::string mode = "auto";
    std::string theme = "system"; // "system", "dark" or "light"
    unsigned port = 47610;        // of the web interface when shared
    xsynapse::settings::Vectors vectors;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// No file: the defaults. Throws Parser
_nodiscard xsynapse::settings::Settings load_settings(const std::filesystem::path& config);
void save_settings(const std::filesystem::path& config, const xsynapse::settings::Settings& settings);

// "author", "hits", "vectors.model"...
_nodiscard const std::vector<std::string>& setting_keys(void);
_nodiscard std::string setting(const xsynapse::settings::Settings& settings, std::string_view key); // throws UnknownKey
// Throws UnknownKey, or InvalidArgument: not a value of this key
void set_setting(xsynapse::settings::Settings& settings, std::string_view key, std::string_view value);

} // namespace end

#endif /* SETTINGS_H */
