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
##  @file texts.cpp

File Description:
##  The texts of the terminal interface, English and French
\**************************************************************/

#include "xsynapse/ui/tty/texts.hpp"
#include <array>

struct Text {
    const char* key;
    const char* en;
    const char* fr;
};

static constexpr std::array TEXTS = {
    Text{"hint.search", "search", "chercher"},
    Text{"hint.panel", "panel", "volet"},
    Text{"hint.edit", "edit", "éditer"},
    Text{"hint.new", "new", "créer"},
    Text{"hint.graph", "graph", "graphe"},
    Text{"hint.full", "full", "tout"},
    Text{"hint.keys", "keys", "aide"},
    Text{"hint.quit", "quit", "quitter"},
    Text{"vaults", "Vaults", "Coffres"},
    Text{"note", "Note", "Note"},
    Text{"full", "full", "entier"},
    Text{"brief", "brief", "court"},
    Text{"note.none", "Choose a note, or press / to search.", "Choisissez une note, ou / pour chercher."},
    Text{"links", "Links", "Liens"},
    Text{"around", "Around, depth {n}", "Autour, profondeur {n}"},
    Text{"new.title", "Title of the new note", "Titre de la nouvelle note"},
    Text{"rename.title", "New title", "Nouveau titre"},
    Text{"move.title", "Move to the folder", "Déplacer dans le dossier"},
    Text{"delete.title", "Delete this note?", "Supprimer cette note ?"},
    Text{"delete.text", "It goes to the trash.", "Elle va dans la corbeille."},
    Text{"keys.title", "Keys", "Touches"},
    Text{"keys.search", "search", "chercher"},
    Text{"keys.panel", "next panel", "volet suivant"},
    Text{"keys.open", "open", "ouvrir"},
    Text{"keys.back", "note seen before", "note vue avant"},
    Text{"keys.full", "brief or full", "court ou entier"},
    Text{"keys.edit", "edit", "éditer"},
    Text{"keys.new", "new note", "nouvelle note"},
    Text{"keys.change", "rename, move, delete", "renommer, déplacer, supprimer"},
    Text{"keys.graph", "graph around the note", "graphe autour de la note"},
    Text{"keys.depth", "depth of the graph", "profondeur du graphe"},
    Text{"keys.quit", "quit", "quitter"},
    Text{"created", "created: {name}", "créée : {name}"},
    Text{"trashed", "in the trash", "dans la corbeille"},
    Text{"unchanged", "unchanged", "inchangée"},
    Text{"saved", "saved", "enregistrée"},
    Text{"back.none", "nothing before", "rien avant"},
    Text{"note.missing", "no note {name}", "aucune note {name}"},
    Text{"link.missing", "no note called {name}", "aucune note nommée {name}"},
    Text{"save.editor", "not saved, the editor ended with {code}: {file}", "non enregistrée, code {code} de l'éditeur : {file}"},
    Text{"save.failed", "not saved, your text is in {file}: {reason}", "non enregistrée, votre texte est dans {file} : {reason}"},
    Text{"commit.failed", "not committed, {vault}: {reason}", "pas de commit, {vault} : {reason}"},
    Text{"search", "Search", "Recherche"},
    Text{"search.none", "nothing found", "rien trouvé"},
    Text{"search.running", "searching…", "recherche…"},
    Text{"search.keys", "tab: mode · enter: open · esc: close", "tab : mode · entrée : ouvrir · échap : fermer"},
};

void xsynapse::tty::add_texts(x::design::Texts& texts)
{
    for (const Text& text: TEXTS)
        texts.add(text.key, text.en, text.fr);
}
