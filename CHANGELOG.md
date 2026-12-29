# Changelog

## [Unreleased]

### Added

- Web page in French, following the language of the browser.
- Terminal interface in French, following the language of the system.
- Window: size, place and column widths kept for the next start.
- Agents: with no task tool or todo file, the todo is kept in a `#todo` note; `write` with `--` in place of a
  section removes it.
- Web: a start view with Search and New, and a message when no title or no vault is found.

### Changed

- Web: the top bar fits a phone held upright.

### Fixed

- `setup.sh` failed on every distribution: the system name replaced the package name.
- Saving a note again after its answer was lost succeeds; a new note asked twice is made once.
- Text typed above the first section is refused instead of dropped at save.
- A `\` typed at the start of a line is kept.
- Names and messages are cut between characters, never inside one.
- Window: a save keeps no-break spaces.
- Web, narrow screen: the top bar is no longer wider than the screen, which cut the dialogs and hid the end of
  the note list; the theme is chosen from the menu there.
- Web and window: names in the graph no longer cover each other.
- Window: dialog buttons in French too, and the list of versions and the trash say Restore.
- Web: the text being written is kept through a reload or a cut link, and titles typed in a refused dialog too.
- Web: says when the computer is not reached and tries again; no request waits for ever.
- Obsidian import: one file too large no longer stops the import.

## [v1.0.0] - 2026-12-25

### Added

- The terminal interface (`xsynapse tty`): tree, note, links, neighbour graph, search and editing.
- Packages (RPM, DEB, Arch, Windows zip), desktop entry, icon, shell completions and `setup.sh`.
- CI workflows: lint, unit tests, packages, release, documentation, Android application.
- Technical documentation and project graph in `docs/`.
- A test that measures what an answer costs an agent.
- `bench/vault_bench.py`: time and answer size of the commands on a generated vault.
- `xsynapse rights`: what the agents of this computer may do on each vault.
- `xsynapse mcp --in <vault[/folder]>`: an MCP server bound to one vault.
- `--json` on `read`, `links`, `list` and `vault list`.
- Graph, folder tree and note named at start read off the interface thread.
- The commands and MCP tools xcluster calls, in `docs/dev/XCLUSTER.md`.
- Windows setup and portable zip, with the licences of the shipped DLLs.
- The setup adds its folder to `PATH` and refuses a folder holding other files.
- Icon and version details on the Windows program, UTF-8 console.
- CI job installing, running and uninstalling the setup on Windows before a release.
- A note named after a Windows device (`con`, `nul`...) gets a safe file name.

## [0.7.0]

### Added

- The Android application: the computer's vault, paired by QR code.
- The phone keeps no note.

## [0.6.0]

### Added

- The web interface (`xsynapse serve`): three columns, one on a phone.
- Graph of the notes in 2D and 3D.
- Pairing of phones, browsers and remote agents by code or QR code.
- `xsynapse device` lists and revokes them.
- Sharing through every way of libx (`xsynapse share`), each with its own ceiling of rights.
- MCP over HTTPS for remote agents, each with its own key.

## [0.5.0]

### Added

- The window (`xsynapse gui`): vaults, folders, links and backlinks.
- The note with its live preview, a local graph.
- Graph of the notes in 2D and 3D, pinned nodes, keyboard.
- Graph filters: vault, folder, tag, text, depth around a note.
- Search palette, versions, trash, settings and the synchronisation of each vault.

## [0.4.0]

### Added
- `xsynapse import`: reads an Obsidian vault (front matter, tags, links, headings, attachments).
- Imported again, only changed sources are updated; notes edited since stay.
- `xsynapse export`: the vault as a Markdown vault.
- `xsynapse sync`: the git repository of a vault.
- Commit after a minute without change; push on demand.
- Before a push: list of what leaves, search for secrets.
- Conflicts settled by section, newest or by hand, without losing a text.
- `xsynapse vault clone`: a repository and the vaults it holds.

## [0.3.0]

### Added

- Search by meaning with a local model server (Ollama or OpenAI compatible), optional.
- `setup vectors`: a model chosen from the video memory, nothing downloaded without agreement.
- Vectors in one byte by value, made for new and changed sections only.
- A server that is another computer needs `vectors.remote true`.

## [0.2.0]

### Added

- Note commands: `find`, `read`, `write`, `links`, `list`, `delete`, `rename`, `move`.
- Vault commands: `vault`, `history`, `trash`, `index`, `settings`, `doctor`, `completion`.
- Compact output when not read in a terminal; `--human` and `--json`.
- MCP server on stdio with five tools: `find`, `read`, `write`, `links`, `list`.
- A text already given in a session is not sent again, unless asked.
- Rights: read, add, edit or admin, per vault and folder.
- A ceiling of rights per way.
- `setup agents`: declares xsynapse in the AI agents, with a backup.
- The change is shown first; `setup remove` undoes it.
- Goose and Continue: the text to paste is shown.

## [0.1.0]

### Added

- Note format `.syn`: sections with a short text and a detail, links, tags, aliases.
- Vaults: one file per note, big details apart (plain or zstd), previous versions, trash.
- Index in SQLite (FTS5), refreshed from what changed on disk.
- Search: exact, grep, fuzzy, ranked, fusion of the lists.
