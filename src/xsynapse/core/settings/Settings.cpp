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
##  @file Settings.cpp

File Description:
##  Reading, writing and checking of the settings
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/settings/Settings.hpp"
#include "xsynapse/core/search/query.hpp"
#include <x/app/settings/Document.hpp>
#include <charconv>

static constexpr unsigned MOST_PORT = 65535;
static constexpr unsigned MOST_HITS = 50;
static constexpr unsigned MOST_DIMENSIONS = 4096;

xsynapse::settings::Settings xsynapse::settings::load_settings(const std::filesystem::path& config)
{
    x::app::Document document(config / "settings.json");
    xsynapse::settings::Settings settings;

    (void)document.load();
    settings.author = document.get("author", settings.author);
    settings.hits = document.get("hits", settings.hits);
    settings.mode = document.get("mode", settings.mode);
    settings.theme = document.get("theme", settings.theme);
    settings.port = document.get("port", settings.port);
    settings.vectors.enabled = document.get("vectors.enabled", settings.vectors.enabled);
    settings.vectors.url = document.get("vectors.url", settings.vectors.url);
    settings.vectors.model = document.get("vectors.model", settings.vectors.model);
    settings.vectors.api = document.get("vectors.api", settings.vectors.api);
    settings.vectors.dimensions = document.get("vectors.dimensions", settings.vectors.dimensions);
    settings.vectors.remote = document.get("vectors.remote", settings.vectors.remote);
    return settings;
}

void xsynapse::settings::save_settings(const std::filesystem::path& config, const xsynapse::settings::Settings& settings)
{
    x::app::Document document(config / "settings.json");

    (void)document.load();
    document.set("author", settings.author);
    document.set("hits", settings.hits);
    document.set("mode", settings.mode);
    document.set("theme", settings.theme);
    document.set("port", settings.port);
    document.set("vectors.enabled", settings.vectors.enabled);
    document.set("vectors.url", settings.vectors.url);
    document.set("vectors.model", settings.vectors.model);
    document.set("vectors.api", settings.vectors.api);
    document.set("vectors.dimensions", settings.vectors.dimensions);
    document.set("vectors.remote", settings.vectors.remote);
    document.save();
}

const std::vector<std::string>& xsynapse::settings::setting_keys(void)
{
    static const std::vector<std::string> KEYS = {
        "author", "hits", "mode", "theme", "port",
        "vectors.enabled", "vectors.url", "vectors.model", "vectors.api", "vectors.dimensions", "vectors.remote",
    };

    return KEYS;
}

static std::string yes_no(const bool value)
{
    return value ? "true" : "false";
}

static void unknown(std::string_view key)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownKey, "no setting " + std::string(key));
}

static void invalid(std::string_view key, std::string_view expected)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
        std::string(key) + ": expected " + std::string(expected));
}

std::string xsynapse::settings::setting(const xsynapse::settings::Settings& settings, std::string_view key)
{
    if (key == "author") return settings.author;
    if (key == "hits") return std::to_string(settings.hits);
    if (key == "mode") return settings.mode;
    if (key == "theme") return settings.theme;
    if (key == "port") return std::to_string(settings.port);
    if (key == "vectors.enabled") return yes_no(settings.vectors.enabled);
    if (key == "vectors.url") return settings.vectors.url;
    if (key == "vectors.model") return settings.vectors.model;
    if (key == "vectors.api") return settings.vectors.api;
    if (key == "vectors.dimensions") return std::to_string(settings.vectors.dimensions);
    if (key == "vectors.remote") return yes_no(settings.vectors.remote);
    unknown(key);
    return "";
}

static unsigned read_number(std::string_view key, std::string_view value, const unsigned least, const unsigned most)
{
    unsigned number = 0;
    const std::from_chars_result result = std::from_chars(value.data(), value.data() + value.size(), number);

    if (result.ec != std::errc() || result.ptr != value.data() + value.size() || number < least || number > most)
        invalid(key, "a number from " + std::to_string(least) + " to " + std::to_string(most));
    return number;
}

static bool read_bool(std::string_view key, std::string_view value)
{
    if (value != "true" && value != "false") invalid(key, "true or false");
    return value == "true";
}

void xsynapse::settings::set_setting(xsynapse::settings::Settings& settings, std::string_view key, std::string_view value)
{
    if (key == "author") {
        if (value.empty() || value.find('\n') != std::string_view::npos) invalid(key, "one line");
        settings.author = value;
    } else if (key == "hits") settings.hits = read_number(key, value, 1, MOST_HITS);
    else if (key == "mode") {
        if (!xsynapse::search::mode_from(value)) invalid(key, "auto, exact, grep, fuzzy, rank, meaning or all");
        settings.mode = value;
    } else if (key == "theme") {
        if (value != "system" && value != "dark" && value != "light") invalid(key, "system, dark or light");
        settings.theme = value;
    } else if (key == "port") settings.port = read_number(key, value, 1, MOST_PORT);
    else if (key == "vectors.enabled") settings.vectors.enabled = read_bool(key, value);
    else if (key == "vectors.url") {
        if (!value.starts_with("http://") && !value.starts_with("https://")) invalid(key, "an http(s) address");
        settings.vectors.url = value;
    } else if (key == "vectors.model") settings.vectors.model = value;
    else if (key == "vectors.api") {
        if (value != "ollama" && value != "openai") invalid(key, "ollama or openai");
        settings.vectors.api = value;
    } else if (key == "vectors.dimensions") settings.vectors.dimensions = read_number(key, value, 0, MOST_DIMENSIONS);
    else if (key == "vectors.remote") settings.vectors.remote = read_bool(key, value);
    else unknown(key);
}
