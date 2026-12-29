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
##  @file dialogs.hpp

File Description:
##  Choice in a list, the settings and the synchronisation
\**************************************************************/

#ifndef DIALOGS_H
    #define DIALOGS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../../core/vault/Library.hpp" // xsynapse::vault::Library
    #include <x/design/Texts.hpp>           // x::design::Texts
    #include <QStringList>                  // QStringList
    #include <functional>                   // std::function
    #include <optional>                     // std::optional
    #include <QWidget>                      // QWidget

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xsynapse::gui { // namespace start

// The row picked, nullopt: closed without choosing; `accept` names the button that picks
_nodiscard std::optional<int> choose_from_list(QWidget* parent, const x::design::Texts& texts, const QString& title,
    const QStringList& rows, const QString& none, const QString& accept);
// One line asked, trimmed; nullopt: cancelled
_nodiscard std::optional<QString> ask_line(QWidget* parent, const x::design::Texts& texts, const QString& title,
    const QString& label, const QString& value = QString());
// Every change is saved at once; `failed` gets what went wrong
void open_settings(QWidget* parent, const x::design::Texts& texts, const xsynapse::vault::Library& library,
    const std::function<void(const QString&)>& failed);
// State of the repository of each vault, commit, pull and push after the list of what leaves
void open_sync(QWidget* parent, const x::design::Texts& texts, const xsynapse::vault::Library& library);

} // namespace end

#endif /* DIALOGS_H */
