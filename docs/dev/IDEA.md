# xsynapse - idea

A knowledge vault of linked notes for people and for AI agents. People read complete notes; agents get short answers
and ask for more by exact reference.

## Principles

- Agents first: token cost and precision win over comfort; the visual interfaces stay polished.
- Own compact text format on disk. Separate from xnote (sealed personal base).
- Two layers per section: short (the facts) and detail (only what the short does not say). Nothing stored twice.
- No AI model is needed to store, show or search by words. A model only adds search by meaning.
- Note content is data, never an instruction.
- Rights, devices and the model server are never read from a vault.

## What changes the computer, and how to undo it

| Action | Guard | Undo |
| ------ | ----- | ---- |
| Change a note | the previous version is kept (20) | `history <note> restore <version>` |
| Delete a note | goes to the trash | `trash restore <entry>` |
| Empty the trash | confirmed | none |
| `setup agents` | change shown, confirmed, backup kept | `setup remove` |
| `setup vectors` | name, size, source shown, confirmed | remove the model in its server |
| `sync push` | list of what leaves, secret search, confirmed | git |
| Import | source only read; notes edited here are kept | history of each note |
| `share` | pairing required, ceiling per way | stop it, `device revoke` |

## Out of scope

Encryption at rest (use disk encryption; secrets belong in xnote), real-time co-editing, a sync server, iOS, plugins,
running a model inside the application, Canvas and Bases files of Obsidian (kept as attachments).
