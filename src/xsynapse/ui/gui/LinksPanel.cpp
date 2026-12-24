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
##  @file LinksPanel.cpp

File Description:
##  Right column: what a note links to, what links to it and what is around
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/browse/preview.hpp"
#include "xsynapse/core/browse/browse.hpp"
#include "xsynapse/ui/gui/LinksPanel.hpp"
#include <x/ui/widgets/basics.hpp>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <functional>
#include <optional>
#include <memory>

enum {
    PathRole = Qt::UserRole, // "" when no note is reached
};

xsynapse::gui::LinksPanel::LinksPanel(const x::design::Texts& texts, xsynapse::gui::OpenNote open,
    xsynapse::agent::Builder& builder, QWidget* parent)
: QWidget(parent), _texts{texts}, _builder{builder}, _open{std::move(open)}
{
    QVBoxLayout* page = new QVBoxLayout(this);
    QHBoxLayout* open_row = nullptr;
    QHBoxLayout* depth = new QHBoxLayout();

    this->_title = x::ui::make_label(QString(), x::ui::Role::Subtitle, this);
    this->_openRow = new QWidget(this);
    open_row = new QHBoxLayout(this->_openRow);
    open_row->setContentsMargins(0, 0, 0, 0);
    QPushButton* button = x::ui::make_button(x::ui::translate(texts, "open"), x::ui::ButtonKind::Primary, std::nullopt, this->_openRow);
    open_row->addStretch(1);
    open_row->addWidget(button);
    this->_preview = new QTextBrowser(this);
    this->_preview->setOpenLinks(false);
    page->addWidget(this->_title);
    page->addWidget(this->_openRow);
    page->addWidget(this->_preview, 2);
    this->_links = this->list_(x::ui::translate(texts, "links"));
    this->_backlinks = this->list_(x::ui::translate(texts, "backlinks"));
    this->_depth = new QSpinBox(this);
    this->_depth->setRange(1, 5);
    this->_depth->setAccessibleName(x::ui::translate(texts, "depth"));
    this->_depth->setToolTip(x::ui::translate(texts, "depth"));
    depth->addWidget(x::ui::make_label(x::ui::translate(texts, "around"), x::ui::Role::Subtitle, this), 1);
    depth->addWidget(this->_depth);
    page->addLayout(depth);
    this->_around = new xsynapse::gui::GraphView(this);
    this->_around->setAccessibleName(x::ui::translate(texts, "around"));
    this->_around->onPicked([this](const xsynapse::graph::Node& node) {this->_open(node.vault, node.path);});
    this->_around->onCentred([this](const xsynapse::graph::Node& node) {this->_open(node.vault, node.path);});
    page->addWidget(this->_around, 2);
    QObject::connect(button, &QPushButton::clicked, this, [this]() {if (!this->_path.empty()) this->_open(this->_vault, this->_path);});
    QObject::connect(this->_depth, &QSpinBox::valueChanged, this, [this]() {this->fill_();});
    this->setBeside(false);
}

QListWidget* xsynapse::gui::LinksPanel::list_(const QString& title)
{
    QListWidget* list = new QListWidget(this);
    QVBoxLayout* page = static_cast<QVBoxLayout*>(this->layout());
    const std::function<void(const QListWidgetItem*)> activate = [this](const QListWidgetItem* item) {
        const QString path = item->data(PathRole).toString();
        if (!path.isEmpty()) this->_open(this->_vault, path.toStdString());
    };

    list->setAccessibleName(title);
    x::ui::decorate_view(list);
    page->addWidget(x::ui::make_label(title, x::ui::Role::Subtitle, this));
    page->addWidget(list, 1);
    QObject::connect(list, &QListWidget::itemClicked, this, activate);
    QObject::connect(list, &QListWidget::itemActivated, this, activate);
    return list;
}

void xsynapse::gui::LinksPanel::fill_(void)
{
    const xsynapse::index::Index* index = nullptr;

    this->_links->clear();
    this->_backlinks->clear();
    this->_title->clear();
    this->_preview->clear();
    if (this->_indexes != nullptr)
        for (const std::unique_ptr<xsynapse::index::Index>& one: *this->_indexes)
            if (one->vault().name() == this->_vault) index = one.get();
    const std::optional<xsynapse::index::NoteInfo> info = index != nullptr ? index->note(this->_path) : std::nullopt;
    if (!info) {
        this->_builder.drop("around");
        this->_around->setGraph({});
        return;
    }
    const xsynapse::browse::Around around = xsynapse::browse::around(*index, this->_path);
    for (const auto &[list, neighbours]: {std::pair{this->_links, &around.links}, std::pair{this->_backlinks, &around.backlinks}}) {
        for (const xsynapse::browse::Neighbour& neighbour: *neighbours) {
            const QString title = QString::fromStdString(neighbour.title);
            QListWidgetItem* item = new QListWidgetItem(neighbour.path.empty()
                ? x::ui::translate(this->_texts, "missing").replace("{name}", title) : title, list);
            item->setData(PathRole, QString::fromStdString(neighbour.path));
        }
    }
    this->_title->setText(QString::fromStdString(info->title));
    // Called from Qt: the note may have left the disk since it was indexed
    try {
        if (this->_beside)
            this->_preview->setMarkdown(QString::fromStdString(xsynapse::browse::preview_markdown(index->vault().load(this->_path))));
    } catch (const utils::exception::IException& e) {
        this->_preview->setPlainText(QString::fromStdString(e.info()));
    }
    this->around_();
}

void xsynapse::gui::LinksPanel::around_(void)
{
    xsynapse::graph::View view;

    view.vault = this->_vault;
    view.center = xsynapse::graph::key_of(this->_vault, this->_path);
    view.depth = static_cast<unsigned>(this->_depth->value());
    this->_builder.ask("around", [this, view](const xsynapse::index::Indexes& indexes) -> xsynapse::agent::Show {
        return [this, center = view.center, graph = xsynapse::graph::build_graph(indexes, view)](void) {
            this->_around->setGraph(graph);
            this->_around->select(center);
        };
    });
}

void xsynapse::gui::LinksPanel::show(const std::string& vault, const std::string& path)
{
    this->_vault = vault;
    this->_path = path;
    this->fill_();
}

void xsynapse::gui::LinksPanel::setIndexes(const xsynapse::index::Indexes* indexes)
{
    this->_indexes = indexes;
    this->fill_();
}

void xsynapse::gui::LinksPanel::setBeside(const bool beside)
{
    this->_beside = beside;
    this->_preview->setVisible(beside);
    this->_openRow->setVisible(beside);
    this->fill_();
}
