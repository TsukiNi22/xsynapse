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
##  The texts of the window, English and French
\**************************************************************/

#include "xsynapse/ui/gui/texts.hpp"
#include <array>

struct Text {
    const char* key;
    const char* en;
    const char* fr;
};

static constexpr std::array TEXTS = {
    Text{"notes", "Notes", "Notes"},
    Text{"graph", "Graph", "Graphe"},
    Text{"search", "Search", "Rechercher"},
    Text{"search.hint", "Words, \"exact text\", /regex/, #tag", "Mots, \"texte exact\", /regex/, #tag"},
    Text{"search.mode", "How to search", "Façon de chercher"},
    Text{"search.none", "Nothing found", "Rien trouvé"},
    Text{"search.running", "Searching…", "Recherche…"},
    Text{"new", "New note", "Nouvelle note"},
    Text{"new.title", "Title of the note", "Titre de la note"},
    Text{"save", "Save", "Enregistrer"},
    Text{"saved", "Saved", "Enregistré"},
    Text{"rename", "Rename", "Renommer"},
    Text{"move", "Move", "Déplacer"},
    Text{"move.title", "Folder, empty for the root", "Dossier, vide pour la racine"},
    Text{"delete", "Delete", "Supprimer"},
    Text{"delete.text", "\"{name}\" goes to the trash of the vault.", "« {name} » va dans la corbeille du coffre."},
    Text{"deleted", "In the trash", "Dans la corbeille"},
    Text{"history", "Versions", "Versions"},
    Text{"history.none", "No older version", "Pas d'ancienne version"},
    Text{"history.restore", "Bring back the version of {date}? The text shown is kept as a version.",
        "Revenir à la version du {date} ? Le texte affiché est gardé comme version."},
    Text{"brief", "Short only", "Court seulement"},
    Text{"filter", "Filter the notes", "Filtrer les notes"},
    Text{"tags", "Tags", "Tags"},
    Text{"tags.all", "Every tag", "Tous les tags"},
    Text{"vaults.all", "Every vault", "Tous les coffres"},
    Text{"links", "Links", "Liens"},
    Text{"backlinks", "Linked from", "Lié depuis"},
    Text{"around", "Around", "Autour"},
    Text{"depth", "Links away", "Liens d'écart"},
    Text{"open", "Open", "Ouvrir"},
    Text{"missing", "{name} (no note yet)", "{name} (pas encore de note)"},
    Text{"fit", "Fit", "Ajuster"},
    Text{"whole", "Whole graph", "Graphe entier"},
    Text{"graph.text", "Title holds", "Le titre contient"},
    Text{"graph.help", "Click: open beside · double click: centre · drag: move · space: pin · arrows, +, -, 0",
        "Clic : ouvrir à côté · double clic : centrer · glisser : déplacer · espace : épingler · flèches, +, -, 0"},
    Text{"settings", "Settings", "Réglages"},
    Text{"settings.you", "You", "Vous"},
    Text{"settings.author", "Name on your notes", "Nom sur vos notes"},
    Text{"settings.hits", "Search results", "Résultats de recherche"},
    Text{"settings.vectors", "Search by meaning", "Recherche par le sens"},
    Text{"settings.enabled", "Use a local model server", "Utiliser un serveur de modèle local"},
    Text{"settings.url", "Server", "Serveur"},
    Text{"settings.model", "Model", "Modèle"},
    Text{"settings.remote", "Allow a server on another computer (texts leave this one)",
        "Autoriser un serveur sur un autre ordinateur (les textes quittent celui-ci)"},
    Text{"settings.vault", "Vault {name}", "Coffre {name}"},
    Text{"settings.storage", "Long details", "Longs détails"},
    Text{"settings.files", "Text files", "Fichiers texte"},
    Text{"settings.packed", "Compressed", "Compressés"},
    Text{"settings.conflicts", "Same section changed twice", "Même section changée deux fois"},
    Text{"settings.merge", "Keep both", "Garder les deux"},
    Text{"settings.newest", "Newest wins", "Le plus récent gagne"},
    Text{"settings.ask", "Ask", "Demander"},
    Text{"settings.commit", "Commit by itself", "Commit automatique"},
    Text{"settings.idle", "Seconds without change", "Secondes sans changement"},
    Text{"trash", "Trash", "Corbeille"},
    Text{"trash.none", "The trash is empty", "La corbeille est vide"},
    Text{"restore", "Restore", "Restaurer"},
    Text{"restored", "Restored", "Restauré"},
    Text{"close", "Close", "Fermer"},
    Text{"sync", "Git sync", "Synchro git"},
    Text{"sync.none", "Not in a git repository", "Pas dans un dépôt git"},
    Text{"sync.init", "Make a repository", "Créer un dépôt"},
    Text{"sync.remote", "Remote", "Dépôt distant"},
    Text{"sync.state", "{changed} changed · {ahead} to push · {behind} to pull", "{changed} modifiés · {ahead} à pousser · {behind} à tirer"},
    Text{"sync.merging", "A merge waits: xsynapse sync resolve <file> ours|theirs",
        "Une fusion attend : xsynapse sync resolve <fichier> ours|theirs"},
    Text{"sync.commit", "Commit", "Commit"},
    Text{"sync.pull", "Pull", "Tirer"},
    Text{"sync.push", "Push…", "Pousser…"},
    Text{"sync.push.title", "What leaves this computer", "Ce qui quitte cet ordinateur"},
    Text{"sync.push.nothing", "Nothing to push", "Rien à pousser"},
    Text{"sync.push.secrets", "These look like secrets:", "Ceci ressemble à des secrets :"},
    Text{"sync.pushed", "Pushed", "Poussé"},
    Text{"sync.pulled", "Pulled", "Tiré"},
    Text{"sync.done", "Done", "Fait"},
    Text{"sync.clean", "Nothing to commit", "Rien à committer"},
    Text{"unsaved.title", "Unsaved changes", "Changements non enregistrés"},
    Text{"unsaved.text", "Lose what was written since the last save?", "Perdre ce qui a été écrit depuis le dernier enregistrement ?"},
    Text{"changed.title", "Changed on disk", "Changé sur le disque"},
    Text{"changed.text", "This note was changed elsewhere. Reload it and lose your edit? Cancel keeps your text to copy.",
        "Cette note a été changée ailleurs. La recharger et perdre votre texte ? Annuler le garde pour le copier."},
    Text{"empty.title", "No vault yet", "Pas encore de coffre"},
    Text{"empty.text", "A vault is a folder of notes. Choose a folder for your first one.",
        "Un coffre est un dossier de notes. Choisissez un dossier pour le premier."},
    Text{"empty.choose", "Choose a folder", "Choisir un dossier"},
    Text{"empty.pick", "Select a note, or make a new one", "Choisissez une note, ou créez-en une"},
    Text{"vault.name", "Name of the vault", "Nom du coffre"},
};

void xsynapse::gui::add_texts(x::design::Texts& texts)
{
    for (const Text& text: TEXTS)
        texts.add(text.key, text.en, text.fr);
}
