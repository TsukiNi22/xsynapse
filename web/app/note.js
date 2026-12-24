// The note in the middle and what surrounds it on the right
(function (x, xs) {
    "use strict";

    let editing = null; // {loaded, field} while the source is being written
    let brief = false;

    const at = () => ({ vault: xs.state.note.vault, path: xs.state.note.path });

    // false: there are changes the user keeps
    async function leave() {
        if (!editing || editing.field.value === editing.loaded) {
            editing = null;
            return true;
        }
        if (!(await x.confirm({ title: "Drop the changes?", text: "They are not saved.", danger: true }))) return false;
        editing = null;
        return true;
    }

    async function follow(target) {
        try {
            const found = await xs.get("open", { target, vault: xs.state.note.vault });
            await xs.open(found.vault, found.path);
        } catch (error) {
            xs.fail(error);
        }
    }

    function neighbour(entry) {
        const label = entry.section ? `${entry.title} § ${entry.section}` : entry.title;

        if (!entry.path) return x.h("span", { class: "item muted", text: `${label} (no such note)` });
        return x.h("button", {
            type: "button",
            class: "item",
            text: label,
            onclick: () => xs.open(xs.state.note.vault, entry.path),
        });
    }

    function around(note) {
        const list = (title, entries) => [x.h("h3", { text: `${title} (${entries.length})` }), ...entries.map(neighbour)];

        x.$("#around").replaceChildren(
            ...list("Links", note.links),
            ...list("Backlinks", note.backlinks),
            x.button("Local graph", { kind: "ghost", onclick: () => xs.graph.show({ center: `${note.vault}/${note.path}` }) }),
        );
    }

    function bar(note) {
        const edit = note.canEdit && x.button("Edit", { kind: "primary", onclick: () => xs.edit() });
        const manage = note.canManage && [
            x.button("Rename", { onclick: rename }),
            x.button("Move", { onclick: move }),
            x.button("Delete", { kind: "danger", onclick: remove }),
        ];
        const layers = x.segmented([{ id: "all", label: "Detail" }, { id: "brief", label: "Short" }],
            brief ? "brief" : "all", (chosen) => { brief = chosen === "brief"; draw(); }, "Layer shown");

        return x.h("div", { class: "row" }, layers, x.h("span", { class: "spacer" }), edit,
            x.button("History", { onclick: past }), manage);
    }

    function draw() {
        const note = xs.state.note;
        const edited = note.edited ? `${note.edited}${note.editedBy ? ` by ${note.editedBy}` : ""}` : "";

        x.$("#where").textContent = `${note.vault}${note.folder ? ` / ${note.folder}` : ""}`;
        x.$("#note").replaceChildren(
            bar(note),
            x.h("p", { class: "muted", text: `${note.id}  ${edited}` }),
            ...xs.markdown(brief ? note.brief : note.preview, follow),
        );
        around(note);
    }

    async function save() {
        const source = editing.field.value;

        try {
            await xs.post("save", { ...at(), source, loaded: editing.loaded });
            editing = null;
            x.toast("Saved", "ok", 2000);
            await xs.open(xs.state.note.vault, xs.state.note.path);
        } catch (error) {
            // 409: changed meanwhile, the text stays in the field to be carried over
            xs.fail(error);
        }
    }

    xs.edit = function () {
        const note = xs.state.note;

        if (!note || !note.canEdit || editing) return;
        const field = x.h("textarea", { class: "input", spellcheck: "false", "aria-label": "Source of the note" });
        field.value = note.source;
        editing = { loaded: note.source, field };
        x.$("#note").replaceChildren(
            x.h("div", { class: "row" },
                x.button("Save", { kind: "primary", onclick: save, title: "Ctrl+S" }),
                x.button("Cancel", { onclick: async () => { if (await leave()) draw(); } })),
            field,
        );
        field.focus();
    };

    xs.save = () => editing && save();

    xs.open = async function (vault, path) {
        if (!(await leave())) return;
        try {
            xs.state.note = await xs.get("note", { vault, path });
        } catch (error) {
            xs.fail(error);
            return;
        }
        window.history.replaceState(null, "", `#${encodeURIComponent(vault)}/${encodeURIComponent(path)}`);
        xs.view("page");
        draw();
        xs.tree();
    };

    async function changed(result) {
        await xs.refresh();
        await xs.open(result.vault, result.path);
    }

    async function rename() {
        const title = await xs.ask("Rename", xs.state.note.title);

        if (title) await xs.post("rename", { ...at(), title }).then(changed).catch(xs.fail);
    }

    async function move() {
        const folder = await xs.ask("Move to folder", xs.state.note.folder, "empty: the root of the vault");

        if (folder !== null) await xs.post("move", { ...at(), folder }).then(changed).catch(xs.fail);
    }

    async function remove() {
        const text = `${xs.state.note.title} goes to the trash of its vault.`;

        if (!(await x.confirm({ title: "Delete the note?", text, danger: true }))) return;
        try {
            await xs.post("delete", at());
        } catch (error) {
            xs.fail(error);
            return;
        }
        xs.state.note = null;
        x.$("#note").replaceChildren(x.h("p", { class: "empty", text: "Deleted: restore it from the trash." }));
        x.$("#around").replaceChildren();
        await xs.refresh();
    }

    async function show(version) {
        try {
            const old = await xs.get("history", { ...at(), version });
            const restore = xs.state.note.canEdit ? [{ label: "Restore", value: true, kind: "primary" }] : [];
            const chosen = await x.modal({
                title: version,
                body: x.h("pre", { class: "palette", text: old.source }),
                actions: [{ label: "Close", value: false, focus: true }, ...restore],
            });
            if (!chosen) return;
            await xs.post("restore", { ...at(), version });
            await xs.open(xs.state.note.vault, xs.state.note.path);
        } catch (error) {
            xs.fail(error);
        }
    }

    async function past() {
        try {
            const { versions } = await xs.get("history", at());
            const list = versions.length
                ? versions.map((version) => x.h("button", { type: "button", class: "item", text: version, onclick: () => show(version) }))
                : x.h("p", { class: "muted", text: "No earlier version yet." });
            await x.modal({
                title: "History",
                body: x.h("div", {}, list),
                actions: [{ label: "Close", value: false, focus: true }],
            });
        } catch (error) {
            xs.fail(error);
        }
    }

    window.addEventListener("beforeunload", (event) => {
        if (editing && editing.field.value !== editing.loaded) event.preventDefault();
    });
})(window.x, window.xs);
