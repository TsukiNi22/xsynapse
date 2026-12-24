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
    #include <utils/utils.hpp>              // _nodiscard
    #include "../../core/agent/Builder.hpp" // xsynapse::agent::Builder
    #include "../../core/browse/browse.hpp" // xsynapse::browse::Folder
    #include "GraphView.hpp"                // xsynapse::gui::GraphView, NodeAction
    #include <x/design/Texts.hpp>           // x::design::Texts
    #include <QComboBox>                    // QComboBox
    #include <QLineEdit>                    // QLineEdit
    #include <QWidget>                      // QWidget
    #include <utility>                      // std::pair
    #include <string>                       // std::string
    #include <vector>                       // std::vector

    //----------------------------------------------------------------//
    /* CLASS */

namespace xsynapse::gui { // namespace start

class GraphPage: public QWidget {
    private:
        const x::design::Texts& _texts;
        xsynapse::agent::Builder& _builder;
        std::string _center; // key of a note, "": the whole graph
        bool _centring = false; // the next graph shown goes to its center
        QComboBox* _vaults = nullptr;
        QComboBox* _folders = nullptr;
        QComboBox* _tags = nullptr;
        QComboBox* _depth = nullptr;
        QLineEdit* _text = nullptr;
        xsynapse::gui::GraphView* _view = nullptr;

        // ---------- Pre-Function -------- //

        void show_(xsynapse::graph::Graph graph); // once built

    public:

        // ---------- Pre-Function -------- //

        // The vaults, folders and tags the filters offer
        void setChoices(const std::vector<xsynapse::browse::Folder>& vaults,
            const std::vector<std::pair<std::string, std::size_t>>& tags);
        void refresh(void); // the graph again, with the same filters; shown once built
        void center(const std::string& key); // only what is around, "": everything

        // ------------ Function ---------- //

        inline void onPicked(xsynapse::gui::NodeAction action) {this->_view->onPicked(std::move(action));};
        inline void focusGraph(void)                           {this->_view->setFocus();};

        // ---------- Constructor --------- //

        GraphPage(const x::design::Texts& texts, xsynapse::agent::Builder& builder, QWidget* parent = nullptr);
};

} // namespace end

#endif /* GRAPHPAGE_H */
