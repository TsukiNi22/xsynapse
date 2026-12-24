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
##  @file rights.cpp

File Description:
##  Levels, scopes and ways, kept in rights.json
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/access/rights.hpp"
#include "xsynapse/core/note/Note.hpp"
#include <x/security/crypto/random.hpp>
#include <x/app/settings/Document.hpp>
#include <x/security/crypto/bytes.hpp>
#include <x/security/crypto/hash.hpp>
#include <algorithm>
#include <array>

static constexpr std::array<std::string_view, 5> LEVEL_NAMES = {"none", "read", "add", "edit", "admin"};
static constexpr std::array<std::string_view, 8> WAY_NAMES = {
    "local", "lan", "tailscale", "upnp", "bore", "cloudflared", "ngrok", "manual",
};
static constexpr std::size_t KEY_BYTES = 24;

// xstyle: ignore-next CPP-SINGLE-STATEMENT (the names are private to this file)
std::string_view xsynapse::access::level_name(const xsynapse::access::Level level)
{
    return LEVEL_NAMES[static_cast<std::size_t>(level)];
}

std::optional<xsynapse::access::Level> xsynapse::access::level_from(std::string_view name)
{
    const auto it = std::ranges::find(LEVEL_NAMES, name);

    if (it == LEVEL_NAMES.end()) return std::nullopt;
    return static_cast<xsynapse::access::Level>(it - LEVEL_NAMES.begin());
}

// xstyle: ignore-next CPP-SINGLE-STATEMENT (the names are private to this file)
std::string_view xsynapse::access::way_name(const xsynapse::access::Way way)
{
    return WAY_NAMES[static_cast<std::size_t>(way)];
}

std::optional<xsynapse::access::Way> xsynapse::access::way_from(std::string_view name)
{
    const auto it = std::ranges::find(WAY_NAMES, name);

    if (it == WAY_NAMES.end()) return std::nullopt;
    return static_cast<xsynapse::access::Way>(it - WAY_NAMES.begin());
}

// `folder` is `scope` or below it
static bool within(std::string_view folder, std::string_view scope)
{
    if (!folder.starts_with(scope)) return false;
    return folder.size() == scope.size() || folder[scope.size()] == '/';
}

xsynapse::access::Share xsynapse::access::share_of(const xsynapse::access::Grant& grant, std::string_view vault)
{
    const std::string wanted = xsynapse::note::slug(vault);
    const auto it = grant.perVault.find(wanted);

    if (it != grant.perVault.end()) return it->second;
    if (!grant.vaults.empty()
        && std::ranges::none_of(grant.vaults, [&](const std::string& name) {return xsynapse::note::slug(name) == wanted;}))
        return {};
    return {.level = grant.level, .folders = grant.folders};
}

xsynapse::access::Level xsynapse::access::lowest_level(const xsynapse::access::Grant& grant)
{
    xsynapse::access::Level level = grant.level;

    for (const auto &[_, share]: grant.perVault)
        level = std::min(level, share.level);
    return level;
}

xsynapse::access::Level xsynapse::access::highest_level(const xsynapse::access::Grant& grant)
{
    xsynapse::access::Level level = grant.level;

    for (const auto &[_, share]: grant.perVault)
        level = std::max(level, share.level);
    return level;
}

std::optional<xsynapse::access::Grant> xsynapse::access::narrowed(const xsynapse::access::Grant& grant, std::string_view vault,
    std::string_view folder)
{
    xsynapse::access::Share share = xsynapse::access::share_of(grant, vault);

    if (share.level == xsynapse::access::Level::None) return std::nullopt;
    if (!folder.empty()) {
        const bool inside = share.folders.empty()
            || std::ranges::any_of(share.folders, [&](const std::string& scope) {return within(folder, scope);});

        // Asked for more than what is shared: only the shared folders below the one asked stay
        if (inside) share.folders = {std::string(folder)};
        else std::erase_if(share.folders, [&](const std::string& scope) {return !within(scope, folder);});
        if (share.folders.empty()) return std::nullopt;
    }
    return xsynapse::access::Grant{.level = share.level, .vaults = {std::string(vault)}, .folders = share.folders};
}

bool xsynapse::access::allows(const xsynapse::access::Grant& grant, const xsynapse::access::Level needed,
    std::string_view vault, std::string_view folder)
{
    const xsynapse::access::Share share = xsynapse::access::share_of(grant, vault);

    if (share.level == xsynapse::access::Level::None || share.level < needed) return false;
    if (share.folders.empty()) return true;
    return std::ranges::any_of(share.folders, [&](const std::string& scope) {return within(folder, scope);});
}

xsynapse::access::Grant xsynapse::access::lower(xsynapse::access::Grant grant, const xsynapse::access::Level ceiling)
{
    grant.level = std::min(grant.level, ceiling);
    for (auto &[_, share]: grant.perVault)
        share.level = std::min(share.level, ceiling);
    return grant;
}

static std::vector<std::string> texts_of(const x::app::Value& object, const char* key)
{
    std::vector<std::string> texts;

    if (!object.is_object() || !object.contains(key) || !object.at(key).is_array()) return texts;
    for (const x::app::Value& value: object.at(key))
        if (value.is_string()) texts.push_back(value.get<std::string>());
    return texts;
}

// An unreadable level grants nothing
static xsynapse::access::Level level_of(const x::app::Value& value)
{
    return xsynapse::access::level_from(x::app::string_member(value, "level")).value_or(xsynapse::access::Level::None);
}

static xsynapse::access::Grant grant_of(const x::app::Value& value)
{
    xsynapse::access::Grant grant{.level = level_of(value), .vaults = texts_of(value, "vaults"), .folders = texts_of(value, "folders")};

    if (!value.is_object() || !value.contains("perVault") || !value.at("perVault").is_object()) return grant;
    for (const auto &[vault, share]: value.at("perVault").items())
        grant.perVault[xsynapse::note::slug(vault)] = {.level = level_of(share), .folders = texts_of(share, "folders")};
    return grant;
}

static x::app::Value value_of(const xsynapse::access::Grant& grant)
{
    x::app::Value value = {
        {"level", std::string(xsynapse::access::level_name(grant.level))}, {"vaults", grant.vaults}, {"folders", grant.folders},
    };

    for (const auto &[vault, share]: grant.perVault)
        value["perVault"][vault] = {{"level", std::string(xsynapse::access::level_name(share.level))}, {"folders", share.folders}};
    return value;
}

void xsynapse::access::Rights::load(void)
{
    x::app::Document document(this->_file);

    if (!document.load()) return;
    const x::app::Value& values = document.values();
    if (values.contains("agent")) this->_agent = grant_of(values.at("agent"));
    this->_ceilings.clear();
    this->_devices.clear();
    this->_keys.clear();
    if (values.contains("ways") && values.at("ways").is_object()) {
        for (const auto &[name, level]: values.at("ways").items()) {
            const std::optional<xsynapse::access::Way> way = xsynapse::access::way_from(name);
            if (way && level.is_string())
                this->_ceilings[*way] = xsynapse::access::level_from(level.get<std::string>()).value_or(xsynapse::access::Level::None);
        }
    }
    if (values.contains("devices") && values.at("devices").is_object()) {
        for (const auto &[id, grant]: values.at("devices").items())
            this->_devices[id] = grant_of(grant);
    }
    if (values.contains("keys") && values.at("keys").is_array()) {
        for (const x::app::Value& key: values.at("keys"))
            this->_keys.push_back({x::app::string_member(key, "name"), x::app::string_member(key, "hash"), grant_of(key)});
    }
}

void xsynapse::access::Rights::save(void) const
{
    x::app::Document document(this->_file);
    x::app::Value ways = x::app::Value::object();
    x::app::Value devices = x::app::Value::object();
    x::app::Value keys = x::app::Value::array();

    (void)document.load();
    for (const auto &[way, level]: this->_ceilings)
        ways[std::string(xsynapse::access::way_name(way))] = std::string(xsynapse::access::level_name(level));
    for (const auto &[id, grant]: this->_devices)
        devices[id] = value_of(grant);
    for (const xsynapse::access::Key& key: this->_keys) {
        x::app::Value value = value_of(key.grant);
        value["name"] = key.name;
        value["hash"] = key.hash;
        keys.push_back(value);
    }
    document.set("agent", value_of(this->_agent));
    document.set("ways", ways);
    document.set("devices", devices);
    document.set("keys", keys);
    document.save();
}

// xstyle: ignore-next CPP-SINGLE-STATEMENT (the header would need the note one)
void xsynapse::access::Rights::setAgentShare(std::string_view vault, const xsynapse::access::Share& share)
{
    this->_agent.perVault[xsynapse::note::slug(vault)] = share;
}

// xstyle: ignore-next CPP-SINGLE-STATEMENT (the header would need the note one)
bool xsynapse::access::Rights::resetAgentShare(std::string_view vault)
{
    return this->_agent.perVault.erase(xsynapse::note::slug(vault)) != 0;
}

xsynapse::access::Level xsynapse::access::Rights::ceiling(const xsynapse::access::Way way) const
{
    const auto it = this->_ceilings.find(way);

    if (it != this->_ceilings.end()) return it->second;
    return way == xsynapse::access::Way::Local ? xsynapse::access::Level::Admin : xsynapse::access::Level::Edit;
}

xsynapse::access::Grant xsynapse::access::Rights::device(std::string_view id, const xsynapse::access::Way way) const
{
    const auto it = this->_devices.find(std::string(id));

    return xsynapse::access::lower(it == this->_devices.end() ? this->_agent : it->second, this->ceiling(way));
}

std::string xsynapse::access::Rights::addKey(std::string_view name, const xsynapse::access::Grant& grant)
{
    if (name.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "a key needs a name");
    for (const xsynapse::access::Key& key: this->_keys)
        if (key.name == name)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Override, "key already there: " + key.name);
    const std::string secret = x::security::to_hex(x::security::random_bytes(KEY_BYTES));

    this->_keys.push_back({std::string(name), x::security::to_hex(x::security::sha256(secret)), grant});
    return secret;
}

bool xsynapse::access::Rights::removeKey(std::string_view name)
{
    return std::erase_if(this->_keys, [&](const xsynapse::access::Key& key) {return key.name == name;}) != 0;
}

bool xsynapse::access::Rights::setKey(std::string_view name, const xsynapse::access::Grant& grant)
{
    for (xsynapse::access::Key& key: this->_keys) {
        if (key.name != name) continue;
        key.grant = grant;
        return true;
    }
    return false;
}

const xsynapse::access::Key* xsynapse::access::Rights::findKey(std::string_view secret) const
{
    const std::string hash = x::security::to_hex(x::security::sha256(secret));

    for (const xsynapse::access::Key& key: this->_keys)
        if (x::security::constant_equal(key.hash, hash)) return &key;
    return nullptr;
}
