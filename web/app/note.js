// The note in the middle and what surrounds it on the right
(function (x, xs) {
    "use strict";

    let editing = null; // {at, key, loaded, field, button, state, saving} while the source is being written
    let brief = false;

    const at = () => ({ vault: xs.state.note.vault, path: xs.state.note.path });

    // What is typed and not yet saved outlives a reload, a closed tab and a cut link
    const draftKey = (note) => `xsynapse.draft:${note.vault}/${note.path}`;
    const forget = (key) => x.store.set(key, "");

    function drafted(key) {
        try {
            return JSON.parse(x.store.get(key, "") || "null");
        } catch (error) {
            return null;
        }
    }

    function keep() {
        if (!editing) return;
        const { key, loaded, field } = editing;

        x.store.set(key, field.value === loaded ? "" : JSON.stringify({ loaded, text: field.value }));
    }

    // false: there are changes the user keeps
    async function leave() {
        if (!editing) return true;
        // Being sent: its draft stays until the computer confirms
        if (!editing.saving && editing.field.value !== editing.loaded) {
            if (!(await x.confirm({ title: "Drop the changes?", text: "They are not saved.", danger: true }))) return false;
            forget(editing.key);
        }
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

    // The field cannot change while it is sent: what is shown as saved is what was written
    function sending(sent, on) {
        sent.saving = on;
        sent.field.readOnly = on;
        sent.button.disabled = on;
        sent.button.textContent = on ? "Saving..." : "Save";
    }

    async function save() {
        const sent = editing;

        if (!sent || sent.saving) return; // one at a time
        keep();
        sending(sent, true);
        sent.state.textContent = "";
        try {
            await xs.post("save", { ...sent.at, source: sent.field.value, loaded: sent.loaded });
        } catch (error) {
            // 409: changed meanwhile, the text stays in the field to be carried over
            sending(sent, false);
            sent.state.textContent = `Not saved: ${error.message}`;
            xs.fail(error);
            return;
        }
        forget(sent.key);
        x.toast("Saved", "ok", 2000);
        if (editing !== sent) return;
        editing = null;
        await xs.open(sent.at.vault, sent.at.path);
    }

    xs.edit = function () {
        const note = xs.state.note;

        if (!note || !note.canEdit || editing) return;
        const field = x.h("textarea", { class: "input", spellcheck: "false", "aria-label": "Source of the note" });
        const button = x.button("Save", { kind: "primary", onclick: save, title: "Ctrl+S" });
        const state = x.h("p", { class: "muted", role: "status" });
        const key = draftKey(note);
        const draft = drafted(key);

        field.value = draft ? draft.text : note.source;
        field.addEventListener("input", keep);
        editing = { at: at(), key, loaded: draft ? draft.loaded : note.source, field, button, state, saving: false };
        if (draft) state.textContent = draft.loaded === note.source
            ? "Unsaved text restored."
            : "Unsaved text restored. The note changed since: if Save is refused, copy your text, cancel and edit again.";
        x.$("#note").replaceChildren(
            x.h("div", { class: "row" }, button,
                x.button("Cancel", { onclick: async () => { if (await leave()) draw(); } })),
            state,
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
        if (xs.state.note.canEdit && drafted(draftKey(xs.state.note))) xs.edit();
    };

    async function changed(result) {
        await xs.refresh();
        await xs.open(result.vault, result.path);
    }

    // Refused or cut off: asked again with what was typed, not lost
    async function ask(question, value, placeholder, send) {
        let typed = value;

        while ((typed = await xs.ask(question, typed, placeholder)) !== null) {
            let result = null;

            try {
                result = await send(typed);
            } catch (error) {
                xs.fail(error);
                continue;
            }
            await changed(result);
            return;
        }
    }

    async function rename() {
        const from = at();

        await ask("Rename", xs.state.note.title, "", (title) => (title ? xs.post("rename", { ...from, title }) : from));
    }

    async function move() {
        const from = at();

        await ask("Move to folder", xs.state.note.folder, "empty: the root of the vault",
            (folder) => xs.post("move", { ...from, folder }));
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
