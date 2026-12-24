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
##  @file GraphPage.hpp

File Description:
##  The graph of every vault with its filters
\**************************************************************/

#ifndef GRAPHPAGE_H
    #define GRAPHPAGE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>    // _nodiscard
    #include "GraphView.hpp"      // xsynapse::gui::GraphView, NodeAction
    #include <x/design/Texts.hpp> // x::design::Texts
    #include <QComboBox>          // QComboBox
    #include <QLineEdit>          // QLineEdit
    #include <QWidget>            // QWidget
    #include <string>             // std::string

    //----------------------------------------------------------------//
    /* CLASS */

namespace xsynapse::gui { // namespace start

class GraphPage: public QWidget {
    private:
        const x::design::Texts& _texts;
        const xsynapse::index::Indexes* _indexes = nullptr;
        std::string _center; // key of a note, "": the whole graph
        QComboBox* _vaults = nullptr;
        QComboBox* _folders = nullptr;
        QComboBox* _tags = nullptr;
        QComboBox* _depth = nullptr;
        QLineEdit* _text = nullptr;
        xsynapse::gui::GraphView* _view = nullptr;

        // ---------- Pre-Function -------- //

        void choices_(void); // vaults, folders and tags of the indexes

    public:

        // ---------- Pre-Function -------- //

        void setIndexes(const xsynapse::index::Indexes* indexes);
        void refresh(void); // the graph again, with the same filters
        void center(const std::string& key); // only what is around, "": everything

        // ------------ Function ---------- //

        inline void onPicked(xsynapse::gui::NodeAction action) {this->_view->onPicked(std::move(action));};
        inline void focusGraph(void)                           {this->_view->setFocus();};

        // ---------- Constructor --------- //

        explicit GraphPage(const x::design::Texts& texts, QWidget* parent = nullptr);
};

} // namespace end

#endif /* GRAPHPAGE_H */
