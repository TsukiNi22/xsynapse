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
##  @file Palette.cpp

File Description:
##  The search over every vault, from anywhere in the window
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/ui/gui/Palette.hpp"
#include <x/ui/widgets/basics.hpp>
#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <utility>
#include <array>

enum {
    VaultRole = Qt::UserRole,
    PathRole,
};

xsynapse::gui::Palette::Palette(const x::design::Texts& texts, xsynapse::gui::Question question,
    xsynapse::gui::OpenNote open, QWidget* parent)
: QDialog(parent), _texts{texts}, _question{std::move(question)}, _open{std::move(open)}
{
    static constexpr std::array MODES = {"auto", "exact", "grep", "fuzzy", "rank", "meaning", "all"};
    QVBoxLayout* page = new QVBoxLayout(this);
    QHBoxLayout* head = new QHBoxLayout();

    this->setWindowTitle(x::ui::translate(texts, "search"));
    this->resize(640, 420);
    this->_query = new QLineEdit(this);
    this->_query->setPlaceholderText(x::ui::translate(texts, "search.hint"));
    this->_query->setAccessibleName(x::ui::translate(texts, "search"));
    this->_query->installEventFilter(this);
    this->_mode = new QComboBox(this);
    this->_mode->setAccessibleName(x::ui::translate(texts, "search.mode"));
    this->_mode->setToolTip(x::ui::translate(texts, "search.mode"));
    for (const char* mode: MODES)
        this->_mode->addItem(mode, QString(mode));
    this->_hits = new QListWidget(this);
    this->_hits->setAccessibleName(x::ui::translate(texts, "search"));
    x::ui::decorate_view(this->_hits);
    this->_message = x::ui::make_label(QString(), x::ui::Role::Muted, this);
    head->addWidget(this->_query, 1);
    head->addWidget(this->_mode);
    page->addLayout(head);
    page->addWidget(this->_hits, 1);
    page->addWidget(this->_message);
    this->_delay.setSingleShot(true);
    this->_delay.setInterval(180);
    QObject::connect(&this->_delay, &QTimer::timeout, this, [this]() {this->run_();});
    QObject::connect(this->_query, &QLineEdit::textChanged, this, [this]() {
        this->_opening = false;
        this->_delay.start();
    });
    QObject::connect(this->_query, &QLineEdit::returnPressed, this, [this]() {this->accept_();});
    QObject::connect(this->_mode, &QComboBox::currentIndexChanged, this, [this]() {this->run_();});
    QObject::connect(this->_hits, &QListWidget::itemActivated, this, [this](const QListWidgetItem* item) {this->choose_(item);});
    // Closed: the search under way is of no use
    QObject::connect(this, &QDialog::finished, this, [this]() {
        this->_delay.stop();
        this->_opening = false;
        if (!std::exchange(this->_waiting, false)) return;
        this->_question("", "");
    });
}

void xsynapse::gui::Palette::run_(void)
{
    const std::string query = this->_query->text().trimmed().toStdString();

    this->_delay.stop();
    this->_opening = false;
    this->_waiting = !query.empty();
    // The hits shown stay until the next ones are there
    if (this->_waiting) this->_message->setText(x::ui::translate(this->_texts, "search.running"));
    else {
        this->_hits->clear();
        this->_message->clear();
    }
    this->_question(query, this->_mode->currentData().toString().toStdString());
}

void xsynapse::gui::Palette::answer(const xsynapse::agent::Answer& answer)
{
    QStringList messages;

    if (!this->_waiting) return;
    this->_waiting = false;
    this->_hits->clear();
    for (const xsynapse::search::Hit& hit: answer.results.hits) {
        QListWidgetItem* item = new QListWidgetItem(QString::fromStdString(hit.title + " — " + hit.section + "\n" + hit.summary), this->_hits);
        item->setData(VaultRole, QString::fromStdString(hit.vault));
        item->setData(PathRole, QString::fromStdString(hit.path));
    }
    for (const std::string& warning: answer.results.warnings)
        messages.append(QString::fromStdString(warning));
    // A query half written is often not one yet
    if (!answer.error.empty()) messages.append(QString::fromStdString(answer.error));
    else if (answer.results.hits.empty()) messages.append(x::ui::translate(this->_texts, "search.none"));
    this->_hits->setCurrentRow(0);
    this->_message->setText(messages.join(" · "));
    if (std::exchange(this->_opening, false)) this->choose_(this->_hits->currentItem());
}

void xsynapse::gui::Palette::accept_(void)
{
    // Return before the delay: search first
    if (this->_delay.isActive()) this->run_();
    if (this->_waiting) this->_opening = true;
    else this->choose_(this->_hits->currentItem());
}

void xsynapse::gui::Palette::choose_(const QListWidgetItem* item)
{
    if (item == nullptr) return;
    // Read before the dialog is closed
    const std::string vault = item->data(VaultRole).toString().toStdString();
    const std::string path = item->data(PathRole).toString().toStdString();
    this->accept();
    this->_open(vault, path);
}

bool xsynapse::gui::Palette::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == this->_query && event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent*>(event)->key();
        if (key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_PageUp || key == Qt::Key_PageDown) {
            (void)QApplication::sendEvent(this->_hits, event);
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}

void xsynapse::gui::Palette::ask(void)
{
    this->_query->selectAll();
    this->_query->setFocus();
    this->run_();
    this->open();
}
