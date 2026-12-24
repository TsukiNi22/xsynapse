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
##  @file Sidebar.cpp

File Description:
##  Left column: vaults, folders and notes
\**************************************************************/

#include "xsynapse/ui/gui/Sidebar.hpp"
#include <x/ui/widgets/basics.hpp>
#include <QSignalBlocker>
#include <QHeaderView>
#include <QVBoxLayout>
#include <algorithm>

enum {
    VaultRole = Qt::UserRole,
    PathRole,   // of a note, "" for a folder
    FolderRole, // where the item is
    TagsRole,
};

// Names a folder across two fills of the tree
static std::string key_of(const QTreeWidgetItem* item)
{
    return (item->data(0, VaultRole).toString() + "/" + item->data(0, FolderRole).toString()).toStdString();
}

xsynapse::gui::Sidebar::Sidebar(const x::design::Texts& texts, xsynapse::gui::OpenNote open, QWidget* parent)
: QWidget(parent), _texts{texts}, _open{std::move(open)}
{
    QVBoxLayout* page = new QVBoxLayout(this);

    this->_filter = new QLineEdit(this);
    this->_filter->setPlaceholderText(x::ui::translate(texts, "filter"));
    this->_filter->setAccessibleName(x::ui::translate(texts, "filter"));
    this->_filter->setClearButtonEnabled(true);
    this->_tags = new QComboBox(this);
    this->_tags->setAccessibleName(x::ui::translate(texts, "tags"));
    this->_tree = new QTreeWidget(this);
    this->_tree->setAccessibleName(x::ui::translate(texts, "notes"));
    this->_tree->setHeaderHidden(true);
    x::ui::decorate_view(this->_tree);
    page->addWidget(this->_filter);
    page->addWidget(this->_tags);
    page->addWidget(this->_tree, 1);
    QObject::connect(this->_filter, &QLineEdit::textChanged, this, [this]() {this->applyFilter();});
    QObject::connect(this->_tags, &QComboBox::currentIndexChanged, this, [this]() {this->applyFilter();});
    QObject::connect(this->_tree, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* item) {this->activate_(item);});
    QObject::connect(this->_tree, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem* item) {this->activate_(item);});
    QObject::connect(this->_tree, &QTreeWidget::itemCollapsed, this, [this](QTreeWidgetItem* item) {this->_closed.insert(key_of(item));});
    QObject::connect(this->_tree, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem* item) {this->_closed.erase(key_of(item));});
}

void xsynapse::gui::Sidebar::activate_(QTreeWidgetItem* item) const
{
    const QString path = item->data(0, PathRole).toString();

    if (!path.isEmpty()) this->_open(item->data(0, VaultRole).toString().toStdString(), path.toStdString());
}

void xsynapse::gui::Sidebar::add_(QTreeWidgetItem* parent, const xsynapse::browse::Folder& folder)
{
    QTreeWidgetItem* item = parent != nullptr ? new QTreeWidgetItem(parent) : new QTreeWidgetItem(this->_tree);

    item->setText(0, QString::fromStdString(folder.name));
    item->setData(0, VaultRole, QString::fromStdString(folder.vault));
    item->setData(0, FolderRole, QString::fromStdString(folder.path));
    for (const xsynapse::browse::Folder& child: folder.folders)
        this->add_(item, child);
    for (const xsynapse::index::NoteInfo& note: folder.notes) {
        QTreeWidgetItem* leaf = new QTreeWidgetItem(item);
        QStringList tags;
        for (const std::string& tag: note.tags)
            tags.append(QString::fromStdString(tag));
        leaf->setText(0, QString::fromStdString(note.title));
        leaf->setToolTip(0, QString::fromStdString(note.id + " · " + note.path));
        leaf->setData(0, VaultRole, QString::fromStdString(folder.vault));
        leaf->setData(0, PathRole, QString::fromStdString(note.path));
        leaf->setData(0, FolderRole, QString::fromStdString(folder.path));
        leaf->setData(0, TagsRole, tags);
    }
    item->setExpanded(!this->_closed.contains(key_of(item)));
}

void xsynapse::gui::Sidebar::setTree(const std::vector<xsynapse::browse::Folder>& tree,
    const std::vector<std::pair<std::string, std::size_t>>& tags)
{
    const QString tag = this->_tags->currentData().toString();
    const QTreeWidgetItem* current = this->_tree->currentItem();
    const std::string vault = current != nullptr ? current->data(0, VaultRole).toString().toStdString() : "";
    const std::string path = current != nullptr ? current->data(0, PathRole).toString().toStdString() : "";
    const std::set<std::string> closed = this->_closed;
    const QSignalBlocker blockTree(this->_tree);
    const QSignalBlocker blockTags(this->_tags);

    this->_tree->clear();
    this->_closed = closed;
    for (const xsynapse::browse::Folder& folder: tree)
        this->add_(nullptr, folder);
    this->_tags->clear();
    this->_tags->addItem(x::ui::translate(this->_texts, "tags.all"), QString());
    for (const auto &[name, count]: tags)
        this->_tags->addItem(QString("#%1 (%2)").arg(QString::fromStdString(name)).arg(count), QString::fromStdString(name));
    this->_tags->setCurrentIndex(std::max(0, this->_tags->findData(tag)));
    this->applyFilter();
    this->select(vault, path);
}

bool xsynapse::gui::Sidebar::filter_(QTreeWidgetItem* item) const
{
    const QString text = this->_filter->text();
    const QString tag = this->_tags->currentData().toString();
    bool shown = false;

    if (item->data(0, PathRole).toString().isEmpty()) {
        for (int i = 0; i < item->childCount(); ++i)
            shown = this->filter_(item->child(i)) || shown;
        // Empty folders are shown only when nothing is filtered
        shown = shown || (text.isEmpty() && tag.isEmpty());
    } else
        shown = item->text(0).contains(text, Qt::CaseInsensitive)
            && (tag.isEmpty() || item->data(0, TagsRole).toStringList().contains(tag));
    item->setHidden(!shown);
    return shown;
}

void xsynapse::gui::Sidebar::applyFilter(void)
{
    for (int i = 0; i < this->_tree->topLevelItemCount(); ++i)
        (void)this->filter_(this->_tree->topLevelItem(i));
}

void xsynapse::gui::Sidebar::select(const std::string& vault, const std::string& path)
{
    if (path.empty()) return;
    for (QTreeWidgetItemIterator it(this->_tree); *it != nullptr; ++it) {
        if ((*it)->data(0, PathRole).toString().toStdString() != path || (*it)->data(0, VaultRole).toString().toStdString() != vault) continue;
        this->_tree->setCurrentItem(*it);
        this->_tree->scrollToItem(*it);
        return;
    }
}

xsynapse::gui::Place xsynapse::gui::Sidebar::place(void) const
{
    const QTreeWidgetItem* item = this->_tree->currentItem();

    if (item == nullptr) return {};
    return {item->data(0, VaultRole).toString().toStdString(), item->data(0, FolderRole).toString().toStdString()};
}
