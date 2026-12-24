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
##  @file GraphPage.cpp

File Description:
##  The graph of every vault with its filters
\**************************************************************/

#include "xsynapse/core/browse/browse.hpp"
#include "xsynapse/ui/gui/GraphPage.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/widgets/basics.hpp>
#include <QSignalBlocker>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <algorithm>
#include <optional>
#include <set>

// The choice is kept when it is still offered
static void refill(QComboBox* box, const QString& all, const QStringList& values)
{
    const QString current = box->currentData().toString();
    const QSignalBlocker block(box);

    box->clear();
    box->addItem(all, QString());
    for (const QString& value: values)
        box->addItem(value, value);
    box->setCurrentIndex(std::max(0, box->findData(current)));
}

static void folders_of(const xsynapse::browse::Folder& folder, std::set<std::string>& paths)
{
    for (const xsynapse::browse::Folder& child: folder.folders) {
        paths.insert(child.path);
        folders_of(child, paths);
    }
}

xsynapse::gui::GraphPage::GraphPage(const x::design::Texts& texts, xsynapse::agent::Builder& builder, QWidget* parent)
: QWidget(parent), _texts{texts}, _builder{builder}
{
    QVBoxLayout* page = new QVBoxLayout(this);
    QHBoxLayout* filters = new QHBoxLayout();

    for (const auto &[box, key]: {std::pair{&this->_vaults, "vaults.all"}, std::pair{&this->_folders, "notes"},
            std::pair{&this->_tags, "tags"}, std::pair{&this->_depth, "depth"}}) {
        *box = new QComboBox(this);
        (*box)->setAccessibleName(x::ui::translate(texts, key));
        filters->addWidget(*box);
        QObject::connect(*box, &QComboBox::currentIndexChanged, this, [this]() {this->refresh();});
    }
    for (int depth = 1; depth <= 4; ++depth)
        this->_depth->addItem(x::ui::translate(texts, "depth") + ": " + QString::number(depth), depth);
    this->_text = new QLineEdit(this);
    this->_text->setPlaceholderText(x::ui::translate(texts, "graph.text"));
    this->_text->setAccessibleName(x::ui::translate(texts, "graph.text"));
    this->_text->setClearButtonEnabled(true);
    this->_view = new xsynapse::gui::GraphView(this);
    this->_view->setAccessibleName(x::ui::translate(texts, "graph"));
    this->_view->onCentred([this](const xsynapse::graph::Node& node) {this->center(xsynapse::graph::key_of(node.vault, node.path));});
    QWidget* dimensions = x::ui::make_segmented({{"2", "2D"}, {"3", "3D"}}, "2", [this](const QString& id) {
        this->_view->setDimensions(static_cast<unsigned>(id.toUInt()));
    }, this);
    QPushButton* fit = x::ui::make_button(x::ui::translate(texts, "fit"), x::ui::ButtonKind::Ghost, std::nullopt, this);
    QPushButton* whole = x::ui::make_button(x::ui::translate(texts, "whole"), x::ui::ButtonKind::Ghost, std::nullopt, this);
    QLabel* help = x::ui::make_label(x::ui::translate(texts, "graph.help"), x::ui::Role::Muted, this);
    filters->addWidget(this->_text, 1);
    filters->addWidget(dimensions);
    filters->addWidget(fit);
    filters->addWidget(whole);
    page->addLayout(filters);
    page->addWidget(this->_view, 1);
    page->addWidget(help);
    QObject::connect(this->_text, &QLineEdit::textChanged, this, [this]() {this->refresh();});
    QObject::connect(fit, &QPushButton::clicked, this, [this]() {this->_view->fit();});
    QObject::connect(whole, &QPushButton::clicked, this, [this]() {this->center("");});
}

void xsynapse::gui::GraphPage::setChoices(const std::vector<xsynapse::browse::Folder>& tree,
    const std::vector<std::pair<std::string, std::size_t>>& counted)
{
    QStringList vaults;
    QStringList folders;
    QStringList tags;
    std::set<std::string> paths;

    for (const xsynapse::browse::Folder& vault: tree) {
        vaults.append(QString::fromStdString(vault.name));
        folders_of(vault, paths);
    }
    for (const std::string& path: paths)
        folders.append(QString::fromStdString(path));
    for (const auto &[tag, _]: counted)
        tags.append(QString::fromStdString(tag));
    refill(this->_vaults, x::ui::translate(this->_texts, "vaults.all"), vaults);
    refill(this->_folders, x::ui::translate(this->_texts, "notes"), folders);
    refill(this->_tags, x::ui::translate(this->_texts, "tags.all"), tags);
}

void xsynapse::gui::GraphPage::show_(xsynapse::graph::Graph graph)
{
    this->_view->setGraph(std::move(graph));
    if (!this->_centring) return;
    this->_centring = false;
    this->_view->select(this->_center);
    this->_view->fit();
}

void xsynapse::gui::GraphPage::refresh(void)
{
    xsynapse::graph::View view;

    // The filters tell of their first item while the page is still being made
    if (this->_view == nullptr) return;
    view.vault = this->_vaults->currentData().toString().toStdString();
    const std::string folder = this->_folders->currentData().toString().toStdString();
    const std::string tag = this->_tags->currentData().toString().toStdString();
    if (!folder.empty()) view.folders = {folder};
    if (!tag.empty()) view.tags = {tag};
    view.text = this->_text->text().toStdString();
    view.center = this->_center;
    view.depth = this->_depth->currentData().toUInt();
    this->_depth->setVisible(!this->_center.empty());
    this->_builder.ask("graph", [this, view](const xsynapse::index::Indexes& indexes) -> xsynapse::agent::Show {
        return [this, graph = xsynapse::graph::build_graph(indexes, view)](void) {this->show_(graph);};
    });
}

void xsynapse::gui::GraphPage::center(const std::string& key)
{
    this->_center = key;
    this->_centring = true;
    this->refresh();
}
