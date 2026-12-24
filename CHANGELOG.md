# Changelog

## [0.3.0]

### Added

- Search by meaning with a local model server (Ollama or OpenAI compatible), optional.
- `setup vectors`: a model chosen from the video memory, nothing downloaded without agreement.
- Vectors in one byte by value, made for new and changed sections only.
- A server that is another computer needs `vectors.remote true`.

## [0.2.0]

### Added

- Command line: `find`, `read`, `write`, `links`, `list`, `vault`, `history`, `trash`, `delete`, `rename`, `move`, `index`, `settings`, `doctor`, `completion`.
- Compact output when not read in a terminal; `--human` and `--json`.
- MCP server on stdio with five tools: `find`, `read`, `write`, `links`, `list`.
- A text already given in a session is not sent again, unless asked.
- Rights per level (read, add, edit, admin) and per vault and folder; a ceiling per way.
- `setup agents`: declares xsynapse in the AI agents of the computer, shows the change first, keeps a backup; `setup remove` undoes it.

## [0.1.0]

### Added

- Note format `.syn`: sections with a short text and a detail, links, tags, aliases.
- Vaults: one file per note, big details apart (plain or zstd), previous versions, trash.
- Index in SQLite (FTS5), refreshed from what changed on disk.
- Search: exact, grep, fuzzy, ranked, fusion of the lists.
