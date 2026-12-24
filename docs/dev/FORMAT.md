# The `.syn` note

UTF-8 text. First line `syn 1`, then header lines `key value`, then the sections. Bodies are Markdown.

```text
syn 1
id k3f9
title Kill by PID
tags process trap
made 2026-12-24T10:00Z claude
edit 2026-12-24T10:00Z claude
@@ 1 rule
stop: only your own processes, by exact PID
!never: the session server
++
A name pattern once matched other programs and closed them.
@@ 2 check
ps -p <pid> before signalling
```

## Header

| Key | Value |
| --- | ----- |
| `id` | required, random `[a-z0-9]`, 4 characters or more |
| `title` | one line |
| `tags` | separated by spaces |
| `aliases` | separated by `\|` |
| `made`, `edit` | UTC to the minute, then the author |
| `source` | of an imported note: origin and hashes |
| `next` | number of the next section, written when the last ones were removed |

Unknown keys are ignored.

## Sections

| Line | Meaning |
| ---- | ------- |
| `@@ <n> <name>` | section; a number is given once and never reused |
| `@@ <n> ~<name>` | the short part was cut out by an import |
| `++` | the detail follows, in the note |
| `++ file` | the detail is in `<slug>.parts/<n>` |
| `++ store` | the detail is compressed in `.xsynapse/store/` |
| `!...` in the short part | capital line, repeated with the detail |
| `\...` | a body line starting with `@@ `, `++` or `\` |

## Text given to `write`

```text
# Kill by PID #process
== rule
stop: only your own processes, by exact PID
++
A name pattern once matched other programs.
```

The application adds the id, the dates, the author and the links.

## `vault.toml`

| Key | Values | Default |
| --- | ------ | ------- |
| `name` | text | the folder name |
| `storage` | `files`, `packed` | `files` |
| `sync.conflicts` | `merge`, `newest`, `ask` | `merge` |
| `sync.commit` | `true`, `false` | `true` |
| `sync.idle` | seconds without change before a commit | 60 |

## Conflicts of a pull

No side loses a text: it is in the vault or in the history (local history, trash, git).

| Case | Result (`merge` and `newest`) |
| ---- | ----------------------------- |
| one section changed on both sides | `merge`: both, the other as `name (theirs)`. `newest`: the newer, the other in the history |
| title changed on both sides | the other title becomes an alias |
| deleted on one side, changed on the other | the changed version |
| renamed on one side, changed on the other | one note under the new name, merged |
| two different notes under one path | both, the second under a free path |
| a file that is no note | ours, theirs beside it as `name.theirs.ext` |
| a version that cannot be read, a file of no vault | left in conflict |

With `ask` the file waits with our version. `sync resolve <file> ours|theirs` keeps what was written meanwhile.
