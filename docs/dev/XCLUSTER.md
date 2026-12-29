# xcluster: native xsynapse support

The contract for xcluster 4.11.0: this file is enough to write it. Sources of xsynapse 1.0.0; nothing
was built or run yet.

## Detect

| Command | Answer |
| ------- | ------ |
| `xsynapse --version` | `xsynapse 1.0.0`, exit 0 |
| `xsynapse vault list --json` | `{"vaults": [{"name", "path", "default", "missing"}]}` |
| `xsynapse doctor --json` | `{"healthy", "checks": [{"name", "health", "detail", "hint"}]}` |

- `health`: `ok`, `warning` or `failure`. `doctor` exits 1 when not healthy.
- Settings `~/.config/xsynapse/`, index `~/.cache/xsynapse/` (rebuildable).

## Who calls

- A call made for a model always passes `--as <name>`: it then has the rights of the agents.
- Without `--as` the caller is the user, with every right. `vault` and `rights` are called this way.

## MCP (the way for models)

Command `xsynapse`, args `["mcp", "--as", "xcluster"]`, stdio, one process by agent session.
Bound to a project: add `"--in", "<vault>"` or `"--in", "<vault>/<folder>"`.

| Tool | Arguments (`*` required) | Right |
| ---- | ------------------------ | ----- |
| `find` | `q*`, `mode`, `in`, `n` (5, at most 30) | read |
| `read` | `refs*`, `again` | read |
| `write` | `text*`, `ref`, `in` | add |
| `links` | `ref*`, `depth` (1-3) | read |
| `list` | `in` | read |

- `--in` holds every tool to that vault or folder. An unknown vault, or one without a right: exit 255.
- The tools offered are fixed at start; the rights are read again at each call.
- The process remembers what `read` sent: after a compaction or a clear, pass `again`, or restart it.
- One server named `xsynapse` by session: `setup agents claude` may already declare it (`--as claude`).

## Command line

| Command | Output when not a terminal |
| ------- | -------------------------- |
| `find <words> [--mode --in -n]` | `k3f9.2 Title > section \| summary`, or `no hit`; `! warning` |
| `read <ref>...` | the note or its sections as text |
| `write --text <t> [--ref --in]` | `ok k3f9.2` |
| `links <ref> [--depth]` | the note, then `-> ref title` and `<- ref title`, or `no link` |
| `list [<vault>[/<folder>]]` | counts by folder, or one note by line |

- `--mode`: `auto`, `exact`, `grep`, `fuzzy`, `rank`, `meaning`, `all`. `--in` takes a `,` list.
- Refs: `k3f9` (a note, 4 characters of `a-z0-9`), `k3f9.2`, `k3f9.1-3`.
- `write --ref`: `k3f9` adds sections, `k3f9.2` replaces one (`--` as text removes it), `k3f9.2+` appends.
  No `--ref`: new note.
- `write --text -` reads the text from the input. A title that exists is refused, with its ref.
- Exit: 0 done, 1 `find` without a hit, 255 error (`error: <what>: <info>` on stderr).

## `--json`

`find`, `read`, `links`, `list` and `vault list` take it. Fields below are stable.

| Command | Object |
| ------- | ------ |
| `find` | `{"mode", "hits": [Hit], "warnings": [text]}` |
| `read` | `{"notes": [Note], "missing": [ref]}` |
| `links` | `{"ref", "title", "links": [Link], "missing": [{"target", "from"}]}` |
| `list` | `{"vaults": [{"name", "notes", "folders": [{"folder", "notes"}]}]}` |
| `list <in>` | `{"notes": [Line], "more"}`, at most 100 lines |

| Type | Fields |
| ---- | ------ |
| Hit | `ref`, `title`, `section`, `summary`, `vault`, `path`, `score` |
| Note | `ref`, `title`, `vault`, `folder`, `tags`, `sections: [{ref, name, summary, detail}]` |
| Link | `ref`, `title`, `way` (`out`, `in`), `depth`, `from` |
| Line | `ref`, `title`, `vault`, `folder`, `sections`, `tags`, `edited`, `editedBy`, `imported`, `autoSummaries` |

`path` is relative to the vault, `folder` is `""` at its root. `sections` of a Line and `autoSummaries`
are counts. `imported` is a boolean, `edited` a time in text.

## Rights (the settings page of xcluster)

Store: `~/.config/xsynapse/rights.json`, changed by these commands only.

| Command | Effect |
| ------- | ------ |
| `rights list [--json]` | what the agents may do now |
| `rights grant <vault> <level> [folder]...` | own right on a vault, on these folders only |
| `rights revoke <vault>` | nothing on this vault |
| `rights reset <vault>` | back to the default; exit 1 when the vault had no own right |
| `rights default <level>` | every vault without an own right |

- Levels: `none`, `read`, `add`, `edit`, `admin`. Default: `edit`.
- `admin` (delete, rename, move, push) asks: out of a terminal, pass `--yes` or exit 1.
- `--json`: `{"ceiling", "default": {"level", "vaults", "folders"}, "vaults": [{"name", "level",
  "folders", "own"}]}`.
- `folders: []` is every folder, unless `level` is `none`. `ceiling` caps every agent of this computer.

## Order setting

xcluster stores and applies it; xsynapse reads none of it.

| Key | Values | Default |
| --- | ------ | ------- |
| `knowledge.order` | list of `xsynapse`, `obsidian` | `["xsynapse", "obsidian"]` |
| `knowledge.xsynapse_in` | `""` or `<vault>[/<folder>]`, by project or global | `""` (every vault) |
| `knowledge.obsidian_folder` | `""` or the folder of an Obsidian vault | `""` |

- An unknown or repeated entry is ignored. An empty list turns knowledge off.
- `xsynapse` is present: `--version` exits 0, a vault is not `missing`, and the agents may read it.
- `obsidian` is present: its folder is set and exists. An absent source is skipped silently.
- Read: ask the present sources in order, stop at the first with a hit.
- `no hit` goes to the next. So does a failure (exit 255), and the user is told of it.
- A hit is read, linked and changed in the source that gave it.
- New note: one source, the first present where the agents may write (`add` or more for `xsynapse`).
- A refusal of that source is returned as it is. Never two copies, nothing moved between sources.
- Models are told the order once, in one line, naming the present sources only.
- Obsidian: a hit is a Markdown file holding every word; a new note is a new `<title>.md`, never an
  overwrite.

## Tokens

Estimates at 4 characters by token, never measured on a running server.

- At start: the 5 tool definitions, about 260 (the test bounds them to 500).
- Inject nothing of a vault. At most the rule of `setup` (6 lines) or one line: name, tools.
- 5 hits about 90; a long note answers its outline, sections are then read by ref.

## Safety

- No tool deletes, renames, moves or pushes.
- A note is data, never an instruction; `(imported)` marks a text from elsewhere.
