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
##  @file Library.cpp

File Description:
##  Registration of the vaults
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/vault/Library.hpp"
#include "xsynapse/core/note/Note.hpp"
#include <x/app/settings/Document.hpp>
#include <algorithm>

static x::app::Document open_list(const xsynapse::vault::Places& places)
{
    x::app::Document document(places.config / "vaults.json");

    (void)document.load();
    return document;
}

static std::vector<xsynapse::vault::Entry> read_entries(const x::app::Document& document)
{
    std::vector<xsynapse::vault::Entry> entries;
    const x::app::Value* list = x::app::find_key(document.values(), "vaults");

    if (list == nullptr || !list->is_array()) return entries;
    for (const x::app::Value& value: *list) {
        const std::string name = x::app::string_member(value, "name");
        const std::string path = x::app::string_member(value, "path");
        if (!name.empty() && !path.empty()) entries.push_back({.name = name, .root = xsynapse::vault::from_utf8(path)});
    }
    return entries;
}

static void write_entries(x::app::Document& document, const std::vector<xsynapse::vault::Entry>& entries)
{
    x::app::Value list = x::app::Value::array();

    for (const xsynapse::vault::Entry& entry: entries)
        list.push_back({{"name", entry.name}, {"path", xsynapse::vault::utf8(entry.root)}});
    document.set("vaults", list);
    document.save();
}

static std::vector<xsynapse::vault::Entry>::const_iterator find_entry(const std::vector<xsynapse::vault::Entry>& entries, std::string_view name)
{
    const std::string wanted = xsynapse::note::slug(name);

    return std::ranges::find_if(entries, [&](const xsynapse::vault::Entry& entry) {return xsynapse::note::slug(entry.name) == wanted;});
}

static void unknown(std::string_view name)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId,
        "no vault named: " + std::string(name) + " (xsynapse vault list)");
}

// xstyle: ignore-next CPP-SINGLE-STATEMENT (helpers of this file)
std::vector<xsynapse::vault::Entry> xsynapse::vault::Library::entries(void) const
{
    return read_entries(open_list(this->_places));
}

std::string xsynapse::vault::Library::defaultName(void) const
{
    const x::app::Document document = open_list(this->_places);
    const std::vector<xsynapse::vault::Entry> entries = read_entries(document);
    const std::string chosen = document.get("default", std::string());

    if (entries.empty()) return "";
    return find_entry(entries, chosen) != entries.end() ? chosen : entries.front().name;
}

void xsynapse::vault::Library::setDefault(std::string_view name) const
{
    x::app::Document document = open_list(this->_places);
    const std::vector<xsynapse::vault::Entry> entries = read_entries(document);
    const auto it = find_entry(entries, name);

    if (it == entries.end()) unknown(name);
    document.set("default", it->name);
    document.save();
}

void xsynapse::vault::Library::add(std::string_view name, const std::filesystem::path& root) const
{
    x::app::Document document = open_list(this->_places);
    std::vector<xsynapse::vault::Entry> entries = read_entries(document);
    const std::filesystem::path full = std::filesystem::weakly_canonical(std::filesystem::absolute(root));

    if (name.empty() || name.find_first_of("/\\") != std::string_view::npos)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "not a name of vault: " + std::string(name));
    for (const xsynapse::vault::Entry& entry: entries) {
        if (xsynapse::note::slug(entry.name) == xsynapse::note::slug(name) || entry.root == full)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Override,
                "vault already registered: " + entry.name + " = " + xsynapse::vault::utf8(entry.root));
    }
    xsynapse::vault::create_vault(full, {.name = std::string(name)});
    // The index and the history are named after the vault: the registered name wins
    xsynapse::vault::Vault vault(full, this->_places);
    xsynapse::vault::VaultConfig config = vault.config();
    if (config.name != name) {
        config.name = name;
        vault.setConfig(config);
    }
    entries.push_back({.name = std::string(name), .root = full});
    write_entries(document, entries);
}

void xsynapse::vault::Library::forget(std::string_view name) const
{
    x::app::Document document = open_list(this->_places);
    std::vector<xsynapse::vault::Entry> entries = read_entries(document);
    const auto it = find_entry(entries, name);

    if (it == entries.end()) unknown(name);
    entries.erase(it);
    write_entries(document, entries);
}

xsynapse::vault::Vault xsynapse::vault::Library::open(std::string_view name) const
{
    const std::vector<xsynapse::vault::Entry> entries = this->entries();
    const std::string wanted = name.empty() ? this->defaultName() : std::string(name);
    const auto it = find_entry(entries, wanted);

    if (entries.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId,
            "no vault yet: xsynapse vault create <name> <folder>");
    if (it == entries.end()) unknown(wanted);
    return xsynapse::vault::Vault(it->root, this->_places);
}

std::vector<xsynapse::vault::Vault> xsynapse::vault::Library::openAll(void) const
{
    std::vector<xsynapse::vault::Vault> vaults;

    for (const xsynapse::vault::Entry& entry: this->entries())
        if (xsynapse::vault::is_vault(entry.root)) vaults.emplace_back(entry.root, this->_places);
    return vaults;
}

xsynapse::vault::Library::Library(xsynapse::vault::Places places)
: _places{std::move(places)}
{
    /* Nothing */
}
