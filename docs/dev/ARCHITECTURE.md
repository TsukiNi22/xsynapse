# Architecture

## Libraries

| Target | Content | Depends on |
| ------ | ------- | ---------- |
| `xsynapse_core` | `core/`, `platform/<os>/` | libutils, libx, SQLite, PCRE2, zstd |
| `xsynapse_front` | `ui/cli`, `ui/tty`, `ui/web`, `ui/gui` (with Qt) | core |
| `xsynapse` | `main.cpp` | front |
| `unit_tests` | `tests/`, same tree as `src/` | front |

The core never includes an interface. Headers are under `include/xsynapse`, sources under `src/xsynapse`.

## Core

| Folder | Content |
| ------ | ------- |
| `note` | note, sections, `.syn` parser, references, links |
| `vault` | files of a vault, packed details, history, trash, vault list, safe paths |
| `index` | SQLite index, refreshed from what changed on disk |
| `search` | query, modes, fuzzy, grep, fusion |
| `meaning` | model server, vector codec, profiles |
| `agent` | what an agent may ask (`Service`), what it already got (`Session`), rendering |
| `mcp` | the five MCP tools |
| `access` | levels, scopes, ceilings, keys (`rights.json`) |
| `setup` | agents found and what is written in their settings |
| `edit`, `browse`, `graph` | operations, tree, preview, layout and camera shared by the interfaces |
| `obsidian`, `sync` | import, export, git, merge of notes, secret search |
| `settings` | settings of the user |

## Paths of a request

1. The interface builds an actor (who, with which grant).
2. `agent::Service` checks the right on the vault and folder, then reads or writes through `vault`.
3. The index is refreshed from the files, searched, and the answer is rendered short.

The files are the truth: the index can be deleted at any time (`xsynapse index rebuild`).

## Threads

| Work | Runs on | A newer request |
| ---- | ------- | --------------- |
| search of the window and terminal | `agent::Seeker`, its own `Service` | replaces the older, its model request is ended |
| indexing of the window and terminal | `agent::Refresher`, its own connections | one scan waits at most |
| graph layout of the window and terminal | `graph::Solver` | another graph drops the steps under way |
| every request of the server that reads vaults | one `x::app::Worker` | `web::Searches` drops the older search of a page |

The window and terminal open their `Service` with `setScan(false)` and read what is there. `Index::refresh()` writes 64 notes at a time,
so the other writers pass in between, and takes no write lock while nothing differs.

Still on their thread: building the graph and the folder tree from the index, and the scan for a note named at the start.

## Outside programs

| Program | Used for | Without it |
| ------- | -------- | ---------- |
| `git` | synchronisation | no sync, local history only |
| `curl` | model server | no search by meaning |
| model server | vectors | search by words |
