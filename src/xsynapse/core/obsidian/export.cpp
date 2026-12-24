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
##  @file export.cpp

File Description:
##  A vault written as Markdown files
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/obsidian/transfer.hpp"
#include "xsynapse/core/obsidian/markdown.hpp"
#include "xsynapse/core/vault/places.hpp"
#include <x/app/paths/files.hpp>
#include <set>

// A title as a file name on every system
static std::string file_name(std::string title)
{
    for (char& c: title)
        if (std::string_view("/\\:*?\"<>|").find(c) != std::string_view::npos || static_cast<unsigned char>(c) < 0x20) c = '-';
    while (title.ends_with('.') || title.ends_with(' '))
        title.pop_back();
    while (title.starts_with('.'))
        title.erase(0, 1);
    if (title.size() > 150) {
        std::size_t end = 150;
        while (end > 0 && (static_cast<unsigned char>(title[end]) & 0xC0) == 0x80)
            --end;
        title.resize(end);
    }
    return title.empty() ? "note" : title;
}

static void copy_files(const xsynapse::vault::Vault& vault, const std::filesystem::path& destination, xsynapse::obsidian::Exported& report)
{
    const std::filesystem::path files = vault.root() / "files";
    std::error_code error;
    std::filesystem::recursive_directory_iterator it(files, std::filesystem::directory_options::skip_permission_denied, error);

    // No attachment
    if (error) return;
    for (; it != std::filesystem::recursive_directory_iterator(); it.increment(error)) {
        if (error) break;
        // A link of a cloned vault may point anywhere
        if (it->is_symlink() || !it->is_regular_file()) continue;
        const std::filesystem::path relative = it->path().lexically_relative(files);
        std::filesystem::create_directories((destination / relative).parent_path(), error);
        if (!std::filesystem::copy_file(it->path(), destination / relative, error))
            report.skipped.push_back(xsynapse::vault::utf8(relative) + ": " + error.message());
        else ++report.attachments;
        error.clear();
    }
}

xsynapse::obsidian::Exported xsynapse::obsidian::export_vault(const xsynapse::vault::Vault& vault, const std::filesystem::path& destination)
{
    xsynapse::obsidian::Exported report;
    std::set<std::string, std::less<>> taken;
    std::error_code error;

    if (std::filesystem::exists(destination, error) && (!std::filesystem::is_directory(destination) || !std::filesystem::is_empty(destination)))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Override, "not an empty folder: " + destination.string());
    for (const std::string& path: vault.notes()) {
        try {
            const xsynapse::note::Note note = vault.load(path);
            const std::filesystem::path folder = xsynapse::vault::from_utf8(path).parent_path();
            const std::string name = file_name(note.title);
            std::filesystem::path relative = folder / xsynapse::vault::from_utf8(name + ".md");
            for (unsigned i = 2; !taken.insert(xsynapse::obsidian::lowered(xsynapse::vault::utf8(relative))).second; ++i)
                relative = folder / xsynapse::vault::from_utf8(name + " (" + std::to_string(i) + ").md");
            x::app::write_file(destination / relative, xsynapse::obsidian::write_markdown(note), x::app::Access::Shared);
            ++report.notes;
        } catch (const utils::exception::IException& failed) {
            report.skipped.push_back(path + ": " + failed.info());
        }
    }
    copy_files(vault, destination, report);
    return report;
}
