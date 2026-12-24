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
##  @file pull.cpp

File Description:
##  What the repository of the user has, brought in and its conflicts settled
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/vault/places.hpp"
#include "xsynapse/core/sync/settle.hpp"
#include "xsynapse/core/sync/Repo.hpp"
#include "xsynapse/core/sync/sync.hpp"
#include <algorithm>
#include <map>

static xsynapse::sync::Merging merging_of(const xsynapse::vault::Vault& vault)
{
    std::optional<xsynapse::sync::Repo> repo = xsynapse::sync::Repo::of(vault.root());

    if (!repo)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            vault.name() + " is in no repository (xsynapse sync init)");
    const std::string scope = repo->relative(vault.root());
    return {vault, std::move(*repo), scope.empty() ? "" : scope + "/"};
}

// The folder of a vault from its prefix, without the closing '/' that would put every file outside
static std::filesystem::path folder_of(const xsynapse::sync::Repo& repo, const std::string& prefix)
{
    return (repo.root() / xsynapse::vault::from_utf8(prefix)).parent_path();
}

// Each vault of the repository settles its files with its own settings
static void settle_vaults(const xsynapse::sync::Merging& merging, const std::vector<std::string>& files, xsynapse::sync::Pulled& pulled)
{
    std::map<std::string, std::vector<std::string>> vaults; // prefix, its files

    for (const std::string& file: files) {
        const std::optional<std::string> prefix = xsynapse::sync::vault_of(merging.repo, file);
        if (prefix) vaults[*prefix].push_back(file);
        else pulled.notes.push_back(file + ": in no vault, left in conflict");
    }
    for (const auto &[prefix, own]: vaults) {
        if (prefix == merging.prefix) {
            xsynapse::sync::settle(merging, own, pulled);
            continue;
        }
        try {
            const xsynapse::vault::Vault other(folder_of(merging.repo, prefix), merging.vault.places());
            xsynapse::sync::settle({other, merging.repo, prefix}, own, pulled);
        } catch (const utils::exception::IException& e) {
            pulled.notes.push_back(prefix + ": left in conflict, " + e.info());
        }
    }
}

// What was staged while settling, nothing else
static void finish(const xsynapse::sync::Repo& repo)
{
    (void)repo.check({"commit", "--no-edit"});
}

xsynapse::sync::Pulled xsynapse::sync::pull(const xsynapse::vault::Vault& vault)
{
    const xsynapse::sync::Merging merging = merging_of(vault);
    xsynapse::sync::Pulled pulled;

    if (merging.repo.merging())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Override,
            "a merge waits for its conflicts to be settled (xsynapse sync resolve)");
    // What is not committed could not be merged
    (void)xsynapse::sync::commit(vault);
    (void)merging.repo.check({"fetch"});
    const std::string before = merging.repo.check({"rev-parse", "HEAD"});
    const xsynapse::sync::Done done = merging.repo.run({"merge", "--no-edit", "@{u}"});
    if (done.code != 0) {
        const std::vector<std::string> files = xsynapse::sync::unmerged_of(merging.repo);
        if (files.empty())
            throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "git merge failed:\n" + done.output);
        settle_vaults(merging, files, pulled);
        // git says what is left
        pulled.conflicts = xsynapse::sync::unmerged_of(merging.repo);
        if (pulled.conflicts.empty()) finish(merging.repo);
    }
    pulled.updated = merging.repo.check({"rev-parse", "HEAD"}) != before;
    return pulled;
}

std::vector<std::string> xsynapse::sync::resolve(const xsynapse::vault::Vault& vault, const std::string& file, const bool ours)
{
    const xsynapse::sync::Merging merging = merging_of(vault);
    const std::vector<std::string> files = xsynapse::sync::unmerged_of(merging.repo);

    if (std::ranges::find(files, file) == files.end())
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "no conflict on " + file);
    const std::optional<std::string> prefix = xsynapse::sync::vault_of(merging.repo, file);
    std::optional<xsynapse::vault::Vault> other;
    if (prefix && *prefix != merging.prefix) {
        try {
            other.emplace(folder_of(merging.repo, *prefix), vault.places());
        } catch (const utils::exception::IException&) {
            // Its settings are what is in conflict: settled as a plain file
        }
    }
    const std::vector<std::string> said = other ? xsynapse::sync::take_side({*other, merging.repo, *prefix}, file, ours)
        : prefix && *prefix == merging.prefix ? xsynapse::sync::take_side(merging, file, ours)
        : xsynapse::sync::take_file(merging.repo, file, ours);
    if (xsynapse::sync::unmerged_of(merging.repo).empty()) finish(merging.repo);
    return said;
}
