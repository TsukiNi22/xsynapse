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
##  @file note_actions.cpp

File Description:
##  What the window does to notes: new, rename, move, delete, versions, trash
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsynapse/core/edit/operations.hpp"
#include "xsynapse/ui/gui/MainWindow.hpp"
#include "xsynapse/core/vault/Vault.hpp"
#include "xsynapse/core/note/dates.hpp"
#include "xsynapse/ui/gui/dialogs.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/widgets/basics.hpp>
#include <utility>

void xsynapse::gui::MainWindow::newNote_(void)
{
    this->guard_([this]() {
        const xsynapse::gui::Place place = this->_sidebar->place();
        const QString title = xsynapse::gui::ask_line(this, this->_texts, x::ui::translate(this->_texts, "new"),
            x::ui::translate(this->_texts, "new.title")).value_or(QString());
        if (title.isEmpty() || this->_service->indexes().empty()) return;
        xsynapse::index::Index* index = this->indexOf_(place.vault);
        if (index == nullptr) index = this->_service->indexes().front().get();
        const std::string path = xsynapse::edit::create_note(this->_service->indexes(), *index, title.toStdString(),
            place.folder, this->author_());
        this->views_();
        this->open_(index->vault().name(), path);
    });
}

void xsynapse::gui::MainWindow::rename_(void)
{
    this->guard_([this]() {
        xsynapse::index::Index* index = this->indexOf_(this->_pane->vault());
        const std::string path = this->_pane->path();
        if (index == nullptr || path.empty()) return;
        this->_pane->save(this->author_());
        if (this->_pane->dirty()) return;
        const std::optional<xsynapse::index::NoteInfo> note = index->note(path);
        const QString title = xsynapse::gui::ask_line(this, this->_texts, x::ui::translate(this->_texts, "rename"),
            x::ui::translate(this->_texts, "new.title"),
            note ? QString::fromStdString(note->title) : QString()).value_or(QString());
        if (title.isEmpty()) return;
        const std::string renamed = xsynapse::edit::rename_note(*index, path, title.toStdString(), this->author_());
        this->_pane->clear();
        this->views_();
        this->open_(index->vault().name(), renamed);
    });
}

void xsynapse::gui::MainWindow::move_(void)
{
    this->guard_([this]() {
        xsynapse::index::Index* index = this->indexOf_(this->_pane->vault());
        const std::string path = this->_pane->path();
        if (index == nullptr || path.empty()) return;
        this->_pane->save(this->author_());
        if (this->_pane->dirty()) return;
        const std::optional<xsynapse::index::NoteInfo> note = index->note(path);
        const std::optional<QString> folder = xsynapse::gui::ask_line(this, this->_texts, x::ui::translate(this->_texts, "move"),
            x::ui::translate(this->_texts, "move.title"), note ? QString::fromStdString(note->folder) : QString());
        if (!folder) return;
        const std::string moved = xsynapse::edit::move_note(*index, path, folder->toStdString());
        this->_pane->clear();
        this->views_();
        this->open_(index->vault().name(), moved);
    });
}

void xsynapse::gui::MainWindow::delete_(void)
{
    this->guard_([this]() {
        xsynapse::index::Index* index = this->indexOf_(this->_pane->vault());
        const std::string path = this->_pane->path();
        if (index == nullptr || path.empty()) return;
        if (!x::ui::confirm(this, this->_texts, x::ui::translate(this->_texts, "delete"),
                x::ui::translate(this->_texts, "delete.text").replace("{name}", QString::fromStdString(path)), true)) return;
        xsynapse::edit::delete_note(*index, path);
        this->_pane->clear();
        this->views_();
        x::ui::show_toast(this, x::ui::translate(this->_texts, "deleted"), x::ui::Tone::Ok);
    });
}

void xsynapse::gui::MainWindow::history_(void)
{
    this->guard_([this]() {
        xsynapse::index::Index* index = this->indexOf_(this->_pane->vault());
        const std::string path = this->_pane->path();
        QStringList rows;
        if (index == nullptr || path.empty() || !this->_pane->discard()) return;
        const std::vector<xsynapse::vault::Version> versions = index->vault().archive().versions(index->vault().load(path).id);
        for (const xsynapse::vault::Version& version: versions)
            rows.append(QString::fromStdString(xsynapse::note::stamp_date(version.stamp)));
        const std::optional<int> row = xsynapse::gui::choose_from_list(this, this->_texts,
            x::ui::translate(this->_texts, "history"), rows, x::ui::translate(this->_texts, "history.none"),
            x::ui::translate(this->_texts, "restore"));
        if (!row) return;
        if (!x::ui::confirm(this, this->_texts, x::ui::translate(this->_texts, "history"),
                x::ui::translate(this->_texts, "history.restore").replace("{date}", rows[*row]))) return;
        xsynapse::edit::restore_version(*index, path, versions[static_cast<std::size_t>(*row)].stamp, this->author_());
        this->_pane->clear();
        this->views_();
        this->open_(index->vault().name(), path);
    });
}

void xsynapse::gui::MainWindow::trash_(void)
{
    this->guard_([this]() {
        std::vector<std::pair<std::string, std::string>> entries; // <vault, entry>
        QStringList rows;
        for (const std::unique_ptr<xsynapse::index::Index>& index: this->_service->indexes()) {
            for (const xsynapse::vault::Trashed& trashed: index->vault().archive().trashed()) {
                entries.emplace_back(index->vault().name(), trashed.entry);
                rows.append(QString::fromStdString(index->vault().name() + " / " + trashed.relative));
            }
        }
        const std::optional<int> row = xsynapse::gui::choose_from_list(this, this->_texts,
            x::ui::translate(this->_texts, "trash"), rows, x::ui::translate(this->_texts, "trash.none"),
            x::ui::translate(this->_texts, "restore"));
        if (!row) return;
        const auto &[vault, entry] = entries[static_cast<std::size_t>(*row)];
        xsynapse::index::Index* index = this->indexOf_(vault);
        if (index == nullptr) return;
        const std::string path = xsynapse::edit::restore_trashed(*index, entry);
        this->views_();
        this->open_(vault, path);
        x::ui::show_toast(this, x::ui::translate(this->_texts, "restored"), x::ui::Tone::Ok);
    });
}
