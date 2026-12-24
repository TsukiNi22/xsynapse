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
##  @file LinksPanel.hpp

File Description:
##  Right column: what a note links to, what links to it and what is around
\**************************************************************/

#ifndef LINKSPANEL_H
    #define LINKSPANEL_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../../core/agent/Builder.hpp" // xsynapse::agent::Builder
    #include "GraphView.hpp"                // xsynapse::gui::GraphView
    #include "actions.hpp"                  // xsynapse::gui::OpenNote, IndexOf
    #include <x/design/Texts.hpp>           // x::design::Texts
    #include <QTextBrowser>                 // QTextBrowser
    #include <QListWidget>                  // QListWidget
    #include <QSpinBox>                     // QSpinBox
    #include <QWidget>                      // QWidget
    #include <QLabel>                       // QLabel
    #include <string>                       // std::string

    //----------------------------------------------------------------//
    /* CLASS */

namespace xsynapse::gui { // namespace start

class LinksPanel: public QWidget {
    private:
        const x::design::Texts& _texts;
        xsynapse::agent::Builder& _builder; // of the graph around
        const xsynapse::index::Indexes* _indexes = nullptr; // of the service shown
        xsynapse::gui::OpenNote _open;
        std::string _vault;
        std::string _path; // "": nothing
        QLabel* _title = nullptr;
        QTextBrowser* _preview = nullptr; // the note beside the graph
        QWidget* _openRow = nullptr;
        QListWidget* _links = nullptr;
        QListWidget* _backlinks = nullptr;
        QSpinBox* _depth = nullptr;
        xsynapse::gui::GraphView* _around = nullptr;
        bool _beside = false;

        // ---------- Pre-Function -------- //

        _nodiscard QListWidget* list_(const QString& title);
        void fill_(void);
        void around_(void); // the graph around the note, shown once built

    public:

        // ---------- Pre-Function -------- //

        void show(const std::string& vault, const std::string& path);
        void setIndexes(const xsynapse::index::Indexes* indexes); // after a reload
        void setBeside(const bool beside); // with a preview: beside the graph

        // ------------ Function ---------- //

        inline void refresh(void) {this->fill_();};

        // ---------- Constructor --------- //

        LinksPanel(const x::design::Texts& texts, xsynapse::gui::OpenNote open, xsynapse::agent::Builder& builder,
            QWidget* parent = nullptr);
};

} // namespace end

#endif /* LINKSPANEL_H */
