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
##  @file sync_dialog.cpp

File Description:
##  The synchronisation of the vaults with git
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/vault/Vault.hpp"
#include "xsynapse/core/sync/sync.hpp"
#include "xsynapse/ui/gui/dialogs.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/widgets/basics.hpp>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#define _Exception
#include <functional>
#include <QDialog>
#include <QLabel>

// One card: the state of a vault and what can be done with it
static QWidget* vault_card(QWidget* dialog, const x::design::Texts& texts, const xsynapse::vault::Library& library,
    const std::string& name)
{
    QVBoxLayout* body = nullptr;
    QFrame* card = x::ui::make_panel(QString::fromStdString(name), body, dialog);
    QLabel* state = x::ui::make_label(QString(), x::ui::Role::Muted, card);
    QHBoxLayout* row = new QHBoxLayout();
    QPushButton* init = x::ui::make_button(x::ui::translate(texts, "sync.init"), x::ui::ButtonKind::Normal, std::nullopt, card);
    QPushButton* commit = x::ui::make_button(x::ui::translate(texts, "sync.commit"), x::ui::ButtonKind::Normal, std::nullopt, card);
    QPushButton* pull = x::ui::make_button(x::ui::translate(texts, "sync.pull"), x::ui::ButtonKind::Normal, std::nullopt, card);
    QPushButton* push = x::ui::make_button(x::ui::translate(texts, "sync.push"), x::ui::ButtonKind::Primary, std::nullopt, card);
    const std::function<void(void)> refresh = [&texts, &library, name, state, init, commit, pull, push]() {
        const xsynapse::sync::State now = xsynapse::sync::state_of(library.open(name));
        QStringList lines;

        init->setVisible(!now.repository);
        for (QPushButton* button: {commit, pull, push})
            button->setVisible(now.repository);
        pull->setEnabled(!now.remote.empty());
        push->setEnabled(!now.remote.empty() && !now.merging);
        commit->setEnabled(!now.merging);
        if (!now.repository) lines.append(x::ui::translate(texts, "sync.none"));
        else {
            lines.append(x::ui::translate(texts, "sync.remote") + ": " + (now.remote.empty() ? "—" : QString::fromStdString(now.remote)));
            lines.append(x::ui::translate(texts, "sync.state").replace("{changed}", QString::number(now.changed.size()))
                .replace("{ahead}", QString::number(now.ahead)).replace("{behind}", QString::number(now.behind)));
        }
        if (now.merging) lines.append(x::ui::translate(texts, "sync.merging"));
        for (const std::string& file: now.conflicts)
            lines.append("· " + QString::fromStdString(file));
        state->setText(lines.join("\n"));
    };
    // What goes wrong is told, then the state read again
    const std::function<void(const std::function<void(void)>&)> guarded = [dialog, refresh](const std::function<void(void)>& action) {
        try {
            action();
            refresh();
        } catch (const utils::exception::IException& e) {
            x::ui::show_toast(dialog, QString::fromStdString(e.info()), x::ui::Tone::Danger, 8000);
        }
    };
    const std::function<void(const char*)> tell = [dialog, &texts](const char* key) {
        x::ui::show_toast(dialog, x::ui::translate(texts, key), x::ui::Tone::Ok);
    };

    for (QPushButton* button: {init, commit, pull, push})
        row->addWidget(button);
    row->addStretch(1);
    body->addWidget(state);
    body->addLayout(row);
    QObject::connect(init, &QPushButton::clicked, card, [&library, name, guarded, tell]() {
        guarded([&]() {
            xsynapse::sync::init(library.open(name));
            tell("sync.done");
        });
    });
    QObject::connect(commit, &QPushButton::clicked, card, [&library, name, guarded, tell]() {
        guarded([&]() {tell(xsynapse::sync::commit(library.open(name)) ? "sync.done" : "sync.clean");});
    });
    QObject::connect(pull, &QPushButton::clicked, card, [&library, name, guarded, tell, dialog]() {
        guarded([&]() {
            const xsynapse::sync::Pulled pulled = xsynapse::sync::pull(library.open(name));
            QStringList lines;
            for (const std::vector<std::string>* list: {&pulled.merged, &pulled.conflicts, &pulled.notes})
                for (const std::string& line: *list)
                    lines.append(QString::fromStdString(line));
            if (lines.isEmpty()) tell("sync.pulled");
            else x::ui::show_toast(dialog, lines.join("\n"), x::ui::Tone::Warn, 10000);
        });
    });
    QObject::connect(push, &QPushButton::clicked, card, [&library, &texts, name, guarded, tell, dialog]() {
        guarded([&]() {
            const xsynapse::vault::Vault vault = library.open(name);
            QStringList lines;
            for (const std::string& line: xsynapse::sync::outgoing(vault))
                lines.append(QString::fromStdString(line));
            if (lines.isEmpty()) {
                tell("sync.push.nothing");
                return;
            }
            const std::vector<std::string> secrets = xsynapse::sync::secrets_of(vault);
            if (!secrets.empty()) {
                lines.append(x::ui::translate(texts, "sync.push.secrets"));
                for (const std::string& secret: secrets)
                    lines.append(QString::fromStdString(secret));
            }
            if (!x::ui::confirm(dialog, texts, x::ui::translate(texts, "sync.push.title"), lines.join("\n"), !secrets.empty())) return;
            xsynapse::sync::push(vault);
            tell("sync.pushed");
        });
    });
    guarded([]() { /* The first reading */ });
    return card;
}

void xsynapse::gui::open_sync(QWidget* parent, const x::design::Texts& texts, const xsynapse::vault::Library& library)
{
    QDialog dialog(parent);
    QVBoxLayout* page = new QVBoxLayout(&dialog);
    QWidget* cards = new QWidget();
    QVBoxLayout* list = new QVBoxLayout(cards);
    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);

    dialog.setWindowTitle(x::ui::translate(texts, "sync"));
    dialog.resize(640, 480);
    for (const xsynapse::vault::Entry& entry: library.entries())
        list->addWidget(vault_card(&dialog, texts, library, entry.name));
    list->addStretch(1);
    buttons->button(QDialogButtonBox::Close)->setText(x::ui::translate(texts, "action.close"));
    page->addWidget(x::ui::scrolled(cards), 1);
    page->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    (void)dialog.exec();
}
