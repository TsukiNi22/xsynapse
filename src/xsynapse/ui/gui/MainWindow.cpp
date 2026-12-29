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
##  @file MainWindow.cpp

File Description:
##  The window: folders, the note or the graph, and what is around
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/settings/Settings.hpp"
#include "xsynapse/core/edit/operations.hpp"
#include "xsynapse/core/note/references.hpp"
#include "xsynapse/core/browse/browse.hpp"
#include "xsynapse/ui/gui/MainWindow.hpp"
#include "xsynapse/core/vault/Vault.hpp"
#include "xsynapse/core/sync/sync.hpp"
#include "xsynapse/ui/gui/dialogs.hpp"
#include "xsynapse/ui/gui/texts.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/widgets/keyboard.hpp>
#include <x/ui/widgets/basics.hpp>
#include <x/design/shortcuts.hpp>
#include <x/design/colors.hpp>
#include <QFileDialog>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMetaObject>
#define _Exception
#include <functional>
#include <QSettings>
#include <QShortcut>
#include <QSplitter>
#include <algorithm>
#include <exception>
#include <optional>
#include <utility>

static constexpr int WATCH_EVERY = 3000;      // ms
static constexpr unsigned VAULTS_EVERY = 5;   // ticks: new and forgotten vaults
static constexpr unsigned COMMIT_EVERY = 10;  // ticks

// Size, place and column widths of the window, rebuildable
static QString layout_file(const xsynapse::vault::Places& places)
{
    return QString::fromStdU16String((places.cache / "window.ini").u16string());
}

xsynapse::gui::MainWindow::MainWindow(const xsynapse::vault::Places& places)
: _places{places}, _seeker{places, [this](void) {
    (void)QMetaObject::invokeMethod(this, [this](void) {this->answered_();}, Qt::QueuedConnection);
}}, _refresher{places, [this](void) {
    (void)QMetaObject::invokeMethod(this, [this](void) {this->scanned_();}, Qt::QueuedConnection);
}}, _builder{places, [this](void) {
    (void)QMetaObject::invokeMethod(this, [this](void) {this->built_();}, Qt::QueuedConnection);
}}
{
    QVBoxLayout* page = new QVBoxLayout(this);
    QSplitter* columns = this->_columns = new QSplitter(Qt::Horizontal, this);
    const xsynapse::gui::OpenNote open = [this](const std::string& vault, const std::string& path) {this->open_(vault, path);};
    const xsynapse::gui::IndexOf index = [this](const std::string& vault) {return this->indexOf_(vault);};

    this->_texts.setLanguage(x::design::system_language());
    xsynapse::gui::add_texts(this->_texts);
    this->setWindowTitle("xsynapse");
    this->resize(1280, 800);
    this->_sidebar = new xsynapse::gui::Sidebar(this->_texts, open, columns);
    this->_stack = new QStackedWidget(columns);
    this->_pane = new xsynapse::gui::NotePane(this->_texts, index, this->_stack);
    this->_graph = new xsynapse::gui::GraphPage(this->_texts, this->_builder, this->_stack);
    this->_around = new xsynapse::gui::LinksPanel(this->_texts, open, this->_builder, columns);
    this->_stack->addWidget(this->_pane);
    this->_stack->addWidget(this->_graph);
    columns->setStretchFactor(0, 1);
    columns->setStretchFactor(1, 4);
    columns->setStretchFactor(2, 1);
    columns->setSizes({240, 760, 280});
    this->_palette = new xsynapse::gui::Palette(this->_texts,
        [this](const std::string& query, const std::string& mode) {this->ask_(query, mode);}, open, this);
    page->addWidget(this->topBar_());
    page->addWidget(columns, 1);
    this->noteActions_();
    this->shortcuts_();

    const QSettings kept(layout_file(this->_places), QSettings::IniFormat);
    (void)this->restoreGeometry(kept.value("geometry").toByteArray());
    (void)columns->restoreState(kept.value("columns").toByteArray());
    this->_pane->onFollow([this](const std::string& target) {this->follow(target);});
    this->_graph->onPicked([this](const xsynapse::graph::Node& node) {this->_around->show(node.vault, node.path);});
    this->_watch.setInterval(WATCH_EVERY);
    QObject::connect(&this->_watch, &QTimer::timeout, this, [this]() {this->watch_();});
    this->guard_([this]() {this->reload_();});
    this->_watch.start();
}

void xsynapse::gui::MainWindow::closeEvent(QCloseEvent* event)
{
    if (!this->_pane->discard()) {event->ignore(); return;}

    QSettings kept(layout_file(this->_places), QSettings::IniFormat);
    kept.setValue("geometry", this->saveGeometry());
    kept.setValue("columns", this->_columns->saveState());
}

QWidget* xsynapse::gui::MainWindow::topBar_(void)
{
    QWidget* bar = new QWidget(this);
    QHBoxLayout* row = new QHBoxLayout(bar);
    const std::function<void(const char*, const x::ui::ButtonKind, const std::function<void(void)>&)> button = [this, bar, row](const char* key, const x::ui::ButtonKind kind, const std::function<void(void)>& action) {
        QPushButton* one = x::ui::make_button(x::ui::translate(this->_texts, key), kind, std::nullopt, bar);
        QObject::connect(one, &QPushButton::clicked, this, action);
        row->addWidget(one);
    };

    this->_pages = new QTabBar(bar);
    this->_pages->addTab(x::ui::translate(this->_texts, "notes"));
    this->_pages->addTab(x::ui::translate(this->_texts, "graph"));
    this->_pages->setExpanding(false);
    QObject::connect(this->_pages, &QTabBar::currentChanged, this, [this](const int index) {this->page_(index);});
    row->setContentsMargins(0, 0, 0, 0);
    row->addWidget(x::ui::make_label("xsynapse", x::ui::Role::Title, bar));
    row->addWidget(this->_pages);
    row->addStretch(1);
    button("search", x::ui::ButtonKind::Normal, [this]() {this->_palette->ask();});
    button("new", x::ui::ButtonKind::Primary, [this]() {this->newNote_();});
    button("trash", x::ui::ButtonKind::Ghost, [this]() {this->trash_();});
    button("sync", x::ui::ButtonKind::Ghost, [this]() {
        this->guard_([this]() {
            xsynapse::gui::open_sync(this, this->_texts, this->_service->library());
            this->_refresher.ask(); // what a pull brought
            this->views_();
        });
    });
    button("settings", x::ui::ButtonKind::Ghost, [this]() {
        this->guard_([this]() {
            xsynapse::gui::open_settings(this, this->_texts, this->_service->library(),
                [this](const QString& message) {x::ui::show_toast(this, message, x::ui::Tone::Danger, 8000);});
            this->reload_();
        });
    });
    row->addWidget(x::ui::make_theme_switch(this->_texts, [this](const x::design::Mode mode) {
        this->guard_([this, mode]() {
            xsynapse::settings::Settings settings = xsynapse::settings::load_settings(this->_places.config);
            settings.theme = std::string(x::design::mode_name(mode));
            xsynapse::settings::save_settings(this->_places.config, settings);
        });
    }, bar));
    return bar;
}

void xsynapse::gui::MainWindow::noteActions_(void)
{
    const std::function<void(const char*, const x::ui::ButtonKind, const std::function<void(void)>&)> button = [this](const char* key, const x::ui::ButtonKind kind, const std::function<void(void)>& action) {
        QPushButton* one = x::ui::make_button(x::ui::translate(this->_texts, key), kind, std::nullopt, this->_pane);
        QObject::connect(one, &QPushButton::clicked, this, action);
        this->_pane->bar()->addWidget(one);
    };

    button("save", x::ui::ButtonKind::Primary, [this]() {
        this->guard_([this]() {
            this->_pane->save(this->author_());
            this->views_();
        });
    });
    button("rename", x::ui::ButtonKind::Ghost, [this]() {this->rename_();});
    button("move", x::ui::ButtonKind::Ghost, [this]() {this->move_();});
    button("history", x::ui::ButtonKind::Ghost, [this]() {this->history_();});
    button("delete", x::ui::ButtonKind::Danger, [this]() {this->delete_();});
}

void xsynapse::gui::MainWindow::shortcuts_(void)
{
    const std::function<void(void)> search = [this]() {this->_palette->ask();};

    x::ui::add_shortcut(this, "palette", search);
    QObject::connect(new QShortcut(QKeySequence("Ctrl+P"), this), &QShortcut::activated, this, search);
    x::ui::add_shortcut(this, "search", [this]() {this->_sidebar->focusFilter();});
    x::ui::add_shortcut(this, "new", [this]() {this->newNote_();});
    x::ui::add_shortcut(this, "save", [this]() {
        this->guard_([this]() {
            this->_pane->save(this->author_());
            this->views_();
        });
    });
    x::ui::add_shortcut(this, "refresh", [this]() {this->guard_([this]() {this->reload_();});});
    x::ui::add_shortcut(this, "tab-next", [this]() {this->_pages->setCurrentIndex(1 - this->_pages->currentIndex());});
    x::ui::add_shortcut(this, "close", [this]() {this->close();});
    x::ui::add_shortcut(this, "quit", [this]() {this->close();});
    x::ui::add_shortcut(this, "help", [this]() {
        std::vector<x::design::Shortcut> shortcuts;
        for (const char* id: {"palette", "search", "new", "save", "refresh", "tab-next", "help", "quit"})
            if (const x::design::Shortcut* shortcut = x::design::find_shortcut(id)) shortcuts.push_back(*shortcut);
        x::ui::make_shortcuts_dialog(this->_texts, shortcuts, this)->open();
    });
}

void xsynapse::gui::MainWindow::guard_(const std::function<void(void)>& action)
{
    try {
        action();
    } catch (const utils::exception::IException& e) {
        x::ui::show_toast(this, QString::fromStdString(e.info()), x::ui::Tone::Danger, 8000);
    } catch (const std::exception& e) {
        x::ui::show_toast(this, QString::fromStdString(e.what()), x::ui::Tone::Danger, 8000);
    }
}

xsynapse::index::Index* xsynapse::gui::MainWindow::indexOf_(const std::string& vault) const
{
    if (this->_service == nullptr) return nullptr;
    for (const std::unique_ptr<xsynapse::index::Index>& index: this->_service->indexes())
        if (index->vault().name() == vault) return index.get();
    return nullptr;
}

void xsynapse::gui::MainWindow::reload_(void)
{
    std::unique_ptr<xsynapse::agent::Service> service
        = std::make_unique<xsynapse::agent::Service>(xsynapse::vault::Library(this->_places));

    // A big vault is indexed by another thread, the window shows what is there meanwhile
    service->setScan(false);
    service->sync();
    this->_service = std::move(service);
    this->_seeker.reload(); // its vaults and the model server of the settings
    this->_builder.reload();
    this->_around->setIndexes(&this->_service->indexes());
    (void)this->moved_();
    this->views_();
    this->_refresher.ask();
}

bool xsynapse::gui::MainWindow::moved_(void)
{
    std::vector<std::string> now;

    for (const std::unique_ptr<xsynapse::index::Index>& index: this->_service->indexes())
        now.push_back(index->vault().name() + ":" + std::to_string(index->version()));
    if (now == this->_seen) return false;
    this->_seen = std::move(now);
    return true;
}

void xsynapse::gui::MainWindow::scanned_(void)
{
    const std::string error = this->_refresher.takeError();

    if (!error.empty() && error != this->_scanError)
        x::ui::show_toast(this, QString::fromStdString(error), x::ui::Tone::Warn, 8000);
    this->_scanError = error;
    if (this->_service == nullptr) return;
    this->guard_([this]() {
        if (this->moved_()) this->views_();
    });
    // Read now, or not there: said by follow()
    if (!this->_wanted.empty()) this->follow(std::exchange(this->_wanted, ""));
}

void xsynapse::gui::MainWindow::ask_(const std::string& query, const std::string& mode)
{
    if (query.empty()) {
        this->_seeker.cancel();
        return;
    }
    this->guard_([this, &query, &mode]() {
        const std::size_t most = xsynapse::settings::load_settings(this->_places.config).hits;
        this->_seeker.ask({.name = this->author_()}, {query, mode, "", std::max<std::size_t>(most, 8)});
    });
}

void xsynapse::gui::MainWindow::answered_(void)
{
    const std::optional<xsynapse::agent::Answer> answer = this->_seeker.take();

    if (answer) this->_palette->answer(*answer);
}

void xsynapse::gui::MainWindow::views_(void)
{
    // The tree reads every note: the builder makes it, then the sidebar and the graph follow
    this->_builder.ask("tree", [this](const xsynapse::index::Indexes& indexes) -> xsynapse::agent::Show {
        return [this, tree = xsynapse::browse::tree_of(indexes), tags = xsynapse::browse::tags_of(indexes)](void) {
            this->_sidebar->setTree(tree, tags);
            this->_sidebar->select(this->_pane->vault(), this->_pane->path());
            this->_graph->setChoices(tree, tags);
            this->_graph->refresh();
        };
    });
    this->_pane->reload();
    this->_around->refresh();
}

void xsynapse::gui::MainWindow::built_(void)
{
    this->guard_([this]() {(void)this->_builder.deliver();});
    const std::string error = this->_builder.takeError();
    if (!error.empty()) x::ui::show_toast(this, QString::fromStdString(error), x::ui::Tone::Warn, 8000);
}

void xsynapse::gui::MainWindow::watch_(void)
{
    if (this->_service == nullptr) return;
    ++this->_ticks;
    if (this->_ticks % VAULTS_EVERY == 0) this->guard_([this]() {this->_service->sync();});
    this->_refresher.ask(); // the views follow in scanned_()
    if (this->_ticks % COMMIT_EVERY == 0) this->commit_();
}

void xsynapse::gui::MainWindow::commit_(void)
{
    std::string error;

    try {
        for (const xsynapse::vault::Vault& vault: this->_service->library().openAll())
            (void)xsynapse::sync::auto_commit(vault);
    } catch (const utils::exception::IException& e) {
        error = e.info();
    }
    if (!error.empty() && error != this->_commitError)
        x::ui::show_toast(this, QString::fromStdString(error), x::ui::Tone::Warn, 8000);
    this->_commitError = error;
}

void xsynapse::gui::MainWindow::page_(const int page)
{
    this->_stack->setCurrentIndex(page);
    this->_around->setBeside(page == 1);
    if (page == 1) this->_graph->focusGraph();
    else this->_around->show(this->_pane->vault(), this->_pane->path());
}

void xsynapse::gui::MainWindow::open_(const std::string& vault, const std::string& path)
{
    this->guard_([this, &vault, &path]() {
        // Copied: showing the note refills the list these come from
        const std::string where = vault;
        const std::string what = path;
        if (!this->_pane->open(where, what)) return;
        this->_pages->setCurrentIndex(0);
        this->_around->show(where, what);
        this->_sidebar->select(where, what);
    });
}

void xsynapse::gui::MainWindow::reach(const std::string& note)
{
    if (this->_service == nullptr) return;
    try {
        (void)xsynapse::edit::locate(this->_service->indexes(), note);
        this->follow(note);
    } catch (const utils::exception::IException&) {
        // Maybe newer than the index: shown when the disk is read
        this->_wanted = note;
    }
}

void xsynapse::gui::MainWindow::follow(const std::string& target)
{
    if (this->_service == nullptr) return;
    this->guard_([this, &target]() {
        const std::vector<xsynapse::note::Link> links = xsynapse::note::links_of("[[" + target + "]]");
        const std::string name = links.empty() ? target : links.front().target;
        const xsynapse::index::Index* here = this->indexOf_(this->_pane->vault());
        // The vault of the note read first, then the others
        if (here != nullptr && here->resolve(name)) {
            this->open_(this->_pane->vault(), *here->resolve(name));
            return;
        }
        const xsynapse::edit::Found found = xsynapse::edit::locate(this->_service->indexes(), name);
        this->open_(found.index->vault().name(), found.path);
    });
}

bool xsynapse::gui::MainWindow::ensureVault(void)
{
    const xsynapse::vault::Library library(this->_places);

    while (library.entries().empty()) {
        if (!x::ui::confirm(this, this->_texts, x::ui::translate(this->_texts, "empty.title"),
                x::ui::translate(this->_texts, "empty.text"))) return false;
        const QString folder = QFileDialog::getExistingDirectory(this, x::ui::translate(this->_texts, "empty.choose"));
        if (folder.isEmpty()) continue;
        const QString name = xsynapse::gui::ask_line(this, this->_texts, "xsynapse",
            x::ui::translate(this->_texts, "vault.name"), "notes").value_or(QString());
        if (name.isEmpty()) continue;
        this->guard_([this, &library, &folder, &name]() {
            library.add(name.toStdString(), xsynapse::vault::from_utf8(folder.toStdString()));
            this->reload_();
        });
    }
    return true;
}
