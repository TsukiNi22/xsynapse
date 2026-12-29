/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 29/12/2026 by @author TsukiNi

File Name:
##  @file window.cpp

File Description:
##  A picture of every screen of the window, without a display, to look at them
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/vault/places.hpp"
#include "xsynapse/ui/gui/MainWindow.hpp"
#include "xsynapse/ui/gui/texts.hpp"
#include <x/ui/widgets/keyboard.hpp>
#include <x/ui/theme/Theme.hpp>
#include <x/design/colors.hpp>
#include <x/design/Texts.hpp>
#include <QElapsedTimer>
#include <QApplication>
#include <QPushButton>
#include <QEventLoop>
#include <functional>
#include <QLineEdit>
#include <QShortcut>
#include <iostream>
#include <QDialog>
#include <QTabBar>
#include <QTimer>
#include <string>

static constexpr int SETTLE = 1500; // ms: the threads answer, the graph settles

// What the pictures of one run share
struct Run {
    QString folder;
    QString prefix; // <language>-<theme>-<size>
    const x::design::Texts* texts = nullptr;
};

static void pump(const int ms)
{
    QElapsedTimer spent;

    spent.start();
    while (spent.elapsed() < ms)
        QApplication::processEvents(QEventLoop::AllEvents, 50);
}

static void save(const Run& run, QWidget& widget, const char* name)
{
    const QString file = run.folder + "/" + run.prefix + "-" + name + ".png";

    if (!widget.grab().save(file)) std::cerr << "not saved: " << file.toStdString() << std::endl;
}

static QPushButton* button_of(const Run& run, QWidget& window, const char* key)
{
    const QString text = QString::fromStdString(run.texts->get(key));

    for (QPushButton* one: window.findChildren<QPushButton*>())
        if (QString(one->text()).remove('&') == text) return one;
    std::cerr << "no button: " << key << std::endl;
    return nullptr;
}

// Opens a dialog with `open`, pictures it once it is there, then closes it
static void dialog(const Run& run, QWidget& window, const char* name, const std::function<void(void)>& open, const QString& typed = QString())
{
    bool done = false;
    QTimer typing;
    QTimer picturing;

    typing.setSingleShot(true);
    picturing.setSingleShot(true);
    QObject::connect(&typing, &QTimer::timeout, &typing, [&]() {
        QWidget* shown = QApplication::activeModalWidget();
        if (shown == nullptr) shown = QApplication::activeWindow();
        if (shown == nullptr || shown == &window) return;
        if (QLineEdit* field = shown->findChild<QLineEdit*>()) field->setText(typed);
    });
    QObject::connect(&picturing, &QTimer::timeout, &picturing, [&]() {
        for (QWidget* one: QApplication::topLevelWidgets()) {
            QDialog* shown = qobject_cast<QDialog*>(one);
            if (shown == nullptr || !shown->isVisible()) continue;
            save(run, *shown, name);
            shown->reject();
        }
        done = true;
    });
    if (!typed.isEmpty()) typing.start(300);
    picturing.start(SETTLE);
    open();
    while (!done)
        pump(50);
    pump(200);
}

static void click(const Run& run, QWidget& window, const char* key, const char* name)
{
    QPushButton* one = button_of(run, window, key);

    if (one != nullptr) dialog(run, window, name, [one]() {one->click();});
}

static void screens(const Run& run, xsynapse::gui::MainWindow& window)
{
    QTabBar* pages = window.findChild<QTabBar*>();

    pump(SETTLE);
    save(run, window, "01-start");
    window.reach("Release checklist");
    pump(SETTLE);
    save(run, window, "02-note");
    window.reach("Une très longue note");
    pump(SETTLE);
    save(run, window, "03-note-long");
    window.reach("Release checklist");
    pump(SETTLE);
    pages->setCurrentIndex(1);
    pump(SETTLE * 2);
    save(run, window, "04-graph");
    if (QPushButton* three = button_of(run, window, "whole")) three->click();
    pump(SETTLE);
    save(run, window, "05-graph-whole");
    pages->setCurrentIndex(0);
    pump(500);
    if (QPushButton* search = button_of(run, window, "search")) {
        dialog(run, window, "06-search-empty", [search]() {search->click();});
        dialog(run, window, "07-search", [search]() {search->click();}, "release");
        dialog(run, window, "08-search-none", [search]() {search->click();}, "zzzzzz");
    }
    click(run, window, "new", "09-new");
    click(run, window, "rename", "10-rename");
    click(run, window, "move", "11-move");
    click(run, window, "history", "12-history");
    click(run, window, "delete", "13-delete");
    click(run, window, "trash", "14-trash");
    click(run, window, "sync", "15-sync");
    click(run, window, "settings", "16-settings");
    for (QShortcut* shortcut: window.findChildren<QShortcut*>()) {
        const QString keys = shortcut->key().toString();
        if (keys != "F1" && keys != "?" && keys != "Ctrl+?" && keys != "Ctrl+/") continue;
        dialog(run, window, "17-help", [shortcut]() {emit shortcut->activated();});
        break;
    }
}

// shots_window <folder> <prefix> <light|dark> <width> <height> [empty]
int main(int argc, char** argv)
{
    QApplication app(argc, argv);

    if (argc < 6) {
        std::cerr << "usage: shots_window <folder> <prefix> <light|dark> <width> <height> [empty]" << std::endl;
        return KO;
    }
    x::design::Texts texts{x::design::system_language()};
    // Five places in a fixed order, asked by the workflow alone
    const Run run{argv[1], argv[2], &texts}; // xstyle: ignore LU-ARGS

    xsynapse::gui::add_texts(texts);
    x::ui::Theme::apply(app, x::design::parse_mode(argv[3]));
    x::ui::install_keyboard(app);
    xsynapse::gui::MainWindow window(xsynapse::vault::default_places());
    window.resize(std::stoi(argv[4]), std::stoi(argv[5]));
    window.show();
    pump(300);
    if (argc > 6) {
        dialog(run, window, "00-no-vault", [&window]() {(void)window.ensureVault();});
        save(run, window, "00-empty-window");
        return OK;
    }
    screens(run, window);
    return OK;
}
