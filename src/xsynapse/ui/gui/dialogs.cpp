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
##  @file dialogs.cpp

File Description:
##  Choice in a list, the settings and the synchronisation
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/settings/Settings.hpp"
#include "xsynapse/core/vault/Vault.hpp"
#include "xsynapse/core/sync/sync.hpp"
#include "xsynapse/ui/gui/dialogs.hpp"
#include <x/ui/widgets/SettingsForm.hpp>
#include <x/ui/widgets/basics.hpp>
#include <QDialogButtonBox>
#include <QInputDialog>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QHBoxLayout>
#define _Exception
#include <functional>
#include <QDialog>
#include <QLabel>

std::optional<int> xsynapse::gui::choose_from_list(QWidget* parent, const x::design::Texts& texts, const QString& title,
    const QStringList& rows, const QString& none, const QString& accept)
{
    QDialog dialog(parent);
    QVBoxLayout* page = new QVBoxLayout(&dialog);
    QListWidget* list = new QListWidget(&dialog);
    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);

    dialog.setWindowTitle(title);
    dialog.resize(520, 360);
    list->addItems(rows);
    list->setAccessibleName(title);
    list->setCurrentRow(0);
    x::ui::decorate_view(list);
    if (rows.isEmpty()) page->addWidget(x::ui::make_label(none, x::ui::Role::Muted, &dialog));
    page->addWidget(list, 1);
    page->addWidget(buttons);
    // Qt's own buttons stay in English: each one is named here
    buttons->button(QDialogButtonBox::Ok)->setText(accept);
    buttons->button(QDialogButtonBox::Ok)->setEnabled(!rows.isEmpty());
    buttons->button(QDialogButtonBox::Cancel)->setText(x::ui::translate(texts, "action.cancel"));
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(list, &QListWidget::itemActivated, &dialog, &QDialog::accept);
    if (dialog.exec() != QDialog::Accepted || list->currentRow() < 0) return std::nullopt;
    return list->currentRow();
}

std::optional<QString> xsynapse::gui::ask_line(QWidget* parent, const x::design::Texts& texts, const QString& title,
    const QString& label, const QString& value)
{
    QInputDialog dialog(parent);

    dialog.setWindowTitle(title);
    dialog.setLabelText(label);
    dialog.setTextValue(value);
    dialog.setOkButtonText(x::ui::translate(texts, "action.ok"));
    dialog.setCancelButtonText(x::ui::translate(texts, "action.cancel"));
    if (dialog.exec() != QDialog::Accepted) return std::nullopt;
    return dialog.textValue().trimmed();
}

// The section of one vault: its own file, inside it
static void add_vault(x::ui::SettingsForm* form, const x::design::Texts& texts, const xsynapse::vault::Library& library,
    const std::string& name, const std::function<void(const QString&)>& failed)
{
    const xsynapse::vault::VaultConfig config = library.open(name).config();
    const std::function<void(const std::function<void(xsynapse::vault::VaultConfig&)>&)> change = [&library, name, failed](const std::function<void(xsynapse::vault::VaultConfig&)>& apply) {
        try {
            xsynapse::vault::Vault vault = library.open(name);
            xsynapse::vault::VaultConfig changed = vault.config();
            apply(changed);
            vault.setConfig(changed);
        } catch (const utils::exception::IException& e) {
            failed(QString::fromStdString(e.info()));
        }
    };

    form->section(x::ui::translate(texts, "settings.vault").replace("{name}", QString::fromStdString(name)));
    form->addChoice(x::ui::translate(texts, "settings.storage"),
        {{"files", x::ui::translate(texts, "settings.files")}, {"packed", x::ui::translate(texts, "settings.packed")}},
        QString::fromStdString(std::string(xsynapse::vault::storage_name(config.storage))), [change](const QString& id) {
            change([&id](xsynapse::vault::VaultConfig& changed) {
                changed.storage = xsynapse::vault::storage_from(id.toStdString()).value_or(changed.storage);
            });
        });
    form->addChoice(x::ui::translate(texts, "settings.conflicts"),
        {{"merge", x::ui::translate(texts, "settings.merge")}, {"newest", x::ui::translate(texts, "settings.newest")},
            {"ask", x::ui::translate(texts, "settings.ask")}},
        QString::fromStdString(std::string(xsynapse::vault::conflicts_name(config.conflicts))), [change](const QString& id) {
            change([&id](xsynapse::vault::VaultConfig& changed) {
                changed.conflicts = xsynapse::vault::conflicts_from(id.toStdString()).value_or(changed.conflicts);
            });
        });
    form->addCheck(x::ui::translate(texts, "settings.commit"), config.autoCommit, [change](const bool value) {
        change([value](xsynapse::vault::VaultConfig& changed) {changed.autoCommit = value;});
    });
    form->addNumber(x::ui::translate(texts, "settings.idle"), static_cast<int>(config.idle), 5, 86400, [change](const int value) {
        change([value](xsynapse::vault::VaultConfig& changed) {changed.idle = static_cast<unsigned>(value);});
    });
}

void xsynapse::gui::open_settings(QWidget* parent, const x::design::Texts& texts, const xsynapse::vault::Library& library,
    const std::function<void(const QString&)>& failed)
{
    QDialog dialog(parent);
    QVBoxLayout* page = new QVBoxLayout(&dialog);
    x::ui::SettingsForm* form = new x::ui::SettingsForm();
    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    const std::filesystem::path config = library.places().config;
    const xsynapse::settings::Settings settings = xsynapse::settings::load_settings(config);
    // Read again at each change: the command line may write it meanwhile
    const std::function<void(const std::string&, const std::string&)> change = [config, failed](const std::string& key, const std::string& value) {
        try {
            xsynapse::settings::Settings changed = xsynapse::settings::load_settings(config);
            xsynapse::settings::set_setting(changed, key, value);
            xsynapse::settings::save_settings(config, changed);
        } catch (const utils::exception::IException& e) {
            failed(QString::fromStdString(e.info()));
        }
    };
    const std::function<std::function<void(const QString&)>(const char*)> text = [change](const char* key) {
        return [change, key](const QString& value) {change(key, value.toStdString());};
    };
    const std::function<std::function<void(bool)>(const char*)> check = [change](const char* key) {
        return [change, key](const bool value) {change(key, value ? "true" : "false");};
    };

    dialog.setWindowTitle(x::ui::translate(texts, "settings"));
    dialog.resize(620, 640);
    form->section(x::ui::translate(texts, "settings.you"));
    form->addText(x::ui::translate(texts, "settings.author"), QString::fromStdString(settings.author), text("author"));
    form->addNumber(x::ui::translate(texts, "settings.hits"), static_cast<int>(settings.hits), 1, 50,
        [change](const int value) {change("hits", std::to_string(value));});
    form->section(x::ui::translate(texts, "settings.vectors"));
    form->addCheck(x::ui::translate(texts, "settings.enabled"), settings.vectors.enabled, check("vectors.enabled"));
    form->addText(x::ui::translate(texts, "settings.url"), QString::fromStdString(settings.vectors.url), text("vectors.url"));
    form->addText(x::ui::translate(texts, "settings.model"), QString::fromStdString(settings.vectors.model), text("vectors.model"));
    form->addCheck(x::ui::translate(texts, "settings.remote"), settings.vectors.remote, check("vectors.remote"));
    for (const xsynapse::vault::Entry& entry: library.entries()) {
        try {
            add_vault(form, texts, library, entry.name, failed);
        } catch (const utils::exception::IException& e) {
            failed(QString::fromStdString(e.info()));
        }
    }
    buttons->button(QDialogButtonBox::Close)->setText(x::ui::translate(texts, "action.close"));
    page->addWidget(x::ui::scrolled(form), 1);
    page->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    (void)dialog.exec();
}
