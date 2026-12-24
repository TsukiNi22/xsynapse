# Manual tests

What the unit tests cannot cover. Use a throwaway vault.

1. `setup agents`: each agent found shows its change, then lists the five tools; `setup remove` restores its file. Goose and Continue: the
   text shown is pasted by hand. VS Code, opencode (both versions) and LM Studio list the server.
2. In an agent: `write` a note, `find` it, `read` it twice (the second answer names it without sending it again).
3. `setup vectors` with a model server: the model is named with its size before any download; a sentence finds a
   note that shares no word with it.
4. `import` of a copy of an Obsidian vault: links resolved or listed; a second import changes nothing.
5. `sync init`, `remote`, `push`: the list and the possible secrets are shown before anything leaves.
6. The same section changed on two clones, then `sync pull`, once for each value of `sync.conflicts`.
   With `ask`, edit the waiting note before `sync resolve`: the edit is still there.
7. `gui`: tree, editor with its preview, search palette, graph in 2D and 3D, delete then restore from the trash.
8. `tty`: tree, note, links, graph around, search, edit in the editor of the computer.
9. `serve` in a browser, desktop and phone widths.
10. `share lan`: pair a phone by QR code, read and edit; `device revoke` closes the access.
11. The Android application: pairing, a note, the graph.
12. Windows: the zip of the release starts, finds a note and opens the window.
13. A vault of some thousand notes never indexed: `gui` and `tty` answer keys while its notes appear; closing stops at once.
