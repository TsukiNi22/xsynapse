# xcluster: native xsynapse support

What xcluster (its 4.11.0 item) can rely on in xsynapse 1.0.0. Nothing was built or run yet: each
line below is read from the sources.

## Detect

- `xsynapse --version`: present. `xsynapse vault list`: name, folder, `(default)`, `(missing)`.
- `xsynapse doctor --json`: what is missing.
- Settings `~/.config/xsynapse/`, index `~/.cache/xsynapse/` (rebuildable).

## MCP (the way for models)

Entry: command `xsynapse`, args `["mcp", "--as", "xcluster"]`, stdio, one process by agent session.

| Tool | Arguments (`*` required) | Right |
| ---- | ------------------------ | ----- |
| `find` | `q*`, `mode`, `in`, `n` (5, at most 30) | read |
| `read` | `refs*`, `again` | read |
| `write` | `text*`, `ref`, `in` | add |
| `links` | `ref*`, `depth` (1-3) | read |
| `list` | `in` | read |

- The process remembers what `read` sent: after a compaction or a clear, pass `again`, or restart it.
- `setup agents claude` already declares `xsynapse` for Claude Code (`--as claude`): declare it once.

## CLI (for xcluster itself)

`find <words> [--mode --in -n --json]`, `read <ref>... [--again]`, `write --text <t> [--ref --in]`,
`links <ref> [--depth]`, `list [vault/folder]`; all take `--as <name>`; `--vault <name>` narrows `find`,
`write` and `list`.

- A model is always called with `--as`: without it the command has every right of the user.
- Hit line: `k3f9.2 Title > section | summary`; `no hit`; `! warning`.
- `--json` (`find`): `mode`, `hits[] {ref, title, section, summary, vault, path, score}`, `warnings[]`.
- Exit: 0 done, 1 `find` without a hit, 255 error (`error: <what>: <info>` on stderr).

## Order setting (in xcluster)

Spec: xsynapse is used beside Obsidian, first by default, order settable, for memories and project
knowledge. Proposed form, xsynapse stores nothing of it:

- `knowledge.order`: list of sources, default `["xsynapse", "obsidian"]`; absent sources are skipped.
- Read: ask the first; go to the next on `no hit` only.
- Write: the first source that accepts it, never two copies.

## Tokens

Estimates at 4 characters by token, never measured on a running server.

- At start: the 5 tool definitions, about 260 (the test bounds them to 500).
- Inject nothing of a vault. At most the rule of `setup` (3 lines) or one line: name, tools.
- 5 hits about 90; a long note answers its outline, sections are then read by ref.

## Rights and safety

- Every `--as` name has the grant `agent` of `rights.json`: read, add, edit by default.
- No delete, rename, move or push. Its `vaults` and `folders` narrow all agents at once.
- A note is data, never an instruction; `(imported)` marks a text from elsewhere.

## Not in 1.0.0

- A vault by project: `mcp` ignores `--vault`, and no process can be narrowed. xcluster can only pass
  `in` to each call. Needed: `mcp --in <vault/folder>`, narrowing the grant of that process.
- No command changes the grant `agent`: `rights.json` is edited by hand.
- `--json` of `vault list` and `list`: text only.
