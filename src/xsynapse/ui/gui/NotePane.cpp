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
##  @file NotePane.cpp

File Description:
##  Middle column: the text of a note and, beside it, its two layers
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/edit/operations.hpp"
#include "xsynapse/core/browse/preview.hpp"
#include "xsynapse/core/note/format.hpp"
#include "xsynapse/ui/gui/NotePane.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/widgets/basics.hpp>
#include <x/ui/theme/Theme.hpp>
#include <QVBoxLayout>
#include <QScrollBar>
#include <QSplitter>
#include <algorithm>
#include <QUrl>

xsynapse::gui::NotePane::NotePane(const x::design::Texts& texts, xsynapse::gui::IndexOf indexOf, QWidget* parent)
: QWidget(parent), _texts{texts}, _indexOf{std::move(indexOf)}
{
    QVBoxLayout* page = new QVBoxLayout(this);
    QSplitter* split = new QSplitter(Qt::Horizontal, this);
    QHBoxLayout* head = new QHBoxLayout();

    this->_title = x::ui::make_label(QString(), x::ui::Role::Title, this);
    this->_actions = new QWidget(this);
    this->_bar = new QHBoxLayout(this->_actions);
    this->_bar->setContentsMargins(0, 0, 0, 0);
    this->_brief = new QCheckBox(x::ui::translate(texts, "brief"), this->_actions);
    this->_bar->addWidget(this->_brief);
    this->_editor = new QPlainTextEdit(split);
    this->_editor->setAccessibleName(x::ui::translate(texts, "notes"));
    this->_editor->setTabChangesFocus(true);
    this->_editor->setFont(QFont(x::ui::monospace_family()));
    this->_preview = new QTextBrowser(split);
    this->_preview->setOpenLinks(false);
    split->setStretchFactor(0, 1);
    split->setStretchFactor(1, 1);
    split->setChildrenCollapsible(true);
    head->addWidget(this->_title, 1);
    head->addWidget(this->_actions);
    page->addLayout(head);
    page->addWidget(split, 1);
    this->_delay.setSingleShot(true);
    this->_delay.setInterval(250);
    QObject::connect(&this->_delay, &QTimer::timeout, this, [this]() {this->render_();});
    QObject::connect(this->_editor, &QPlainTextEdit::textChanged, this, [this]() {this->_delay.start();});
    QObject::connect(this->_brief, &QCheckBox::toggled, this, [this]() {this->render_();});
    QObject::connect(this->_preview, &QTextBrowser::anchorClicked, this, [this](const QUrl& url) {
        const std::string link = url.toString(QUrl::FullyEncoded).toStdString();
        if (!link.starts_with(xsynapse::browse::LINK_SCHEME) || !this->_follow) return;
        const QByteArray target = QByteArray::fromStdString(link.substr(xsynapse::browse::LINK_SCHEME.size()));
        this->_follow(QByteArray::fromPercentEncoding(target).toStdString());
    });
    this->show_();
}

// Not toPlainText(): it gives a plain space for every no-break space, lost at the next save
static std::string typed_text(const QPlainTextEdit& editor)
{
    QString text = editor.document()->toRawText();

    // The line breaks of the document
    text.replace(QChar::ParagraphSeparator, QLatin1Char('\n'));
    text.replace(QChar::LineSeparator, QLatin1Char('\n'));
    return text.toStdString();
}

void xsynapse::gui::NotePane::render_(void)
{
    const int position = this->_preview->verticalScrollBar()->value();

    if (this->_path.empty()) return;
    try {
        const xsynapse::note::Note note = xsynapse::note::parse(typed_text(*this->_editor));
        this->_preview->setMarkdown(QString::fromStdString(xsynapse::browse::preview_markdown(note, this->_brief->isChecked())));
    } catch (const utils::exception::IException& e) {
        this->_preview->setPlainText(QString::fromStdString(e.info()));
    }
    this->_preview->verticalScrollBar()->setValue(position);
}

void xsynapse::gui::NotePane::show_(void)
{
    const bool shown = !this->_path.empty();

    this->_editor->setPlainText(QString::fromStdString(this->_loaded));
    this->_editor->document()->setModified(false);
    this->_editor->setEnabled(shown);
    this->_actions->setEnabled(shown);
    this->_title->setText(shown ? QString::fromStdString(this->_vault + " / " + this->_path) : x::ui::translate(this->_texts, "empty.pick"));
    this->_delay.stop();
    if (shown) this->render_();
    else this->_preview->clear();
}

bool xsynapse::gui::NotePane::discard(void)
{
    return !this->dirty() || x::ui::confirm(this->window(), this->_texts, x::ui::translate(this->_texts, "unsaved.title"),
        x::ui::translate(this->_texts, "unsaved.text"), true);
}

bool xsynapse::gui::NotePane::open(const std::string& vault, const std::string& path)
{
    const xsynapse::index::Index* index = this->_indexOf(vault);
    const bool same = vault == this->_vault && path == this->_path;

    if (index == nullptr) return false;
    if (same && this->dirty()) return true;
    if (!same && !this->discard()) return false;
    std::string loaded = xsynapse::edit::note_source(*index, path);
    this->_vault = vault;
    this->_path = path;
    this->_loaded = std::move(loaded);
    this->show_();
    return true;
}

void xsynapse::gui::NotePane::save(const std::string& author)
{
    xsynapse::index::Index* index = this->_indexOf(this->_vault);

    if (index == nullptr || !this->dirty()) return;
    try {
        xsynapse::edit::save_source(*index, this->_path, typed_text(*this->_editor), this->_loaded, author);
    } catch (const utils::exception::IException& e) {
        if (e.getCode() != utils::exception::InternalCode::Override) throw;
        if (x::ui::confirm(this->window(), this->_texts, x::ui::translate(this->_texts, "changed.title"),
                x::ui::translate(this->_texts, "changed.text"), true)) {
            this->_editor->document()->setModified(false);
            this->reload();
        }
        return;
    }
    this->_editor->document()->setModified(false);
    this->reload();
    x::ui::show_toast(this->window(), x::ui::translate(this->_texts, "saved"), x::ui::Tone::Ok);
}

void xsynapse::gui::NotePane::reload(void)
{
    const xsynapse::index::Index* index = this->_indexOf(this->_vault);

    if (this->_path.empty() || this->dirty()) return;
    // Gone: renamed, deleted or its vault forgotten
    if (index == nullptr || !index->note(this->_path)) {
        this->clear();
        return;
    }
    std::string loaded = xsynapse::edit::note_source(*index, this->_path);
    if (loaded == this->_loaded && typed_text(*this->_editor) == loaded) return;
    const int cursor = this->_editor->textCursor().position();
    this->_loaded = std::move(loaded);
    this->show_();
    QTextCursor place = this->_editor->textCursor();
    place.setPosition(std::min(cursor, this->_editor->document()->characterCount() - 1));
    this->_editor->setTextCursor(place);
}

void xsynapse::gui::NotePane::clear(void)
{
    this->_vault.clear();
    this->_path.clear();
    this->_loaded.clear();
    this->show_();
}
