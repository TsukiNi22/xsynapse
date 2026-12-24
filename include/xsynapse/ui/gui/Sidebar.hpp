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
##  @file Sidebar.hpp

File Description:
##  Left column: vaults, folders and notes
\**************************************************************/

#ifndef SIDEBAR_H
    #define SIDEBAR_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../../core/browse/browse.hpp" // xsynapse::browse::Folder
    #include "actions.hpp"                  // xsynapse::gui::OpenNote
    #include <x/design/Texts.hpp>           // x::design::Texts
    #include <QTreeWidget>                  // QTreeWidget, QTreeWidgetItem
    #include <QLineEdit>                    // QLineEdit
    #include <QComboBox>                    // QComboBox
    #include <QWidget>                      // QWidget
    #include <utility>                      // std::pair
    #include <string>                       // std::string
    #include <vector>                       // std::vector
    #include <set>                          // std::set

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::gui { // namespace start

// Where a new note goes
struct Place {
    std::string vault; // "": the default one
    std::string folder;
};

    //----------------------------------------------------------------//
    /* CLASS */

class Sidebar: public QWidget {
    private:
        const x::design::Texts& _texts;
        QLineEdit* _filter = nullptr;
        QComboBox* _tags = nullptr;
        QTreeWidget* _tree = nullptr;
        std::set<std::string> _closed; // keys of the folders folded by the user
        xsynapse::gui::OpenNote _open;

        // ---------- Pre-Function -------- //

        void add_(QTreeWidgetItem* parent, const xsynapse::browse::Folder& folder);
        bool filter_(QTreeWidgetItem* item) const; // true: shown
        void activate_(QTreeWidgetItem* item) const;

    public:

        // ---------- Pre-Function -------- //

        void setTree(const std::vector<xsynapse::browse::Folder>& tree, const std::vector<std::pair<std::string, std::size_t>>& tags);
        void select(const std::string& vault, const std::string& path);
        void applyFilter(void);
        _nodiscard xsynapse::gui::Place place(void) const; // of what is selected

        // ------------ Function ---------- //

        inline void focusFilter(void) {this->_filter->setFocus(); this->_filter->selectAll();};

        // ---------- Constructor --------- //

        Sidebar(const x::design::Texts& texts, xsynapse::gui::OpenNote open, QWidget* parent = nullptr);
};

} // namespace end

#endif /* SIDEBAR_H */
