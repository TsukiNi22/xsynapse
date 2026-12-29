// The left column: vaults, folders, notes and tags
(function (x, xs) {
    "use strict";

    const shut = new Set(JSON.parse(x.store.get("xsynapse.shut", "[]")));

    const current = (vault, path) => xs.state.note && xs.state.note.vault === vault && xs.state.note.path === path;
    const wanted = (note) => !xs.state.filter || note.title.toLowerCase().includes(xs.state.filter);

    function folder(entry) {
        const key = `${entry.vault}/${entry.path}`;
        const notes = entry.notes.filter(wanted).map((note) => x.h("button", {
            type: "button",
            class: "item",
            text: note.title,
            "aria-current": current(entry.vault, note.path) ? "true" : false,
            onclick: () => xs.open(entry.vault, note.path),
        }));
        const folders = entry.folders.map(folder).filter(Boolean);

        if (xs.state.filter && !notes.length && !folders.length) return null;
        const node = x.h("details", { open: xs.state.filter || !shut.has(key) },
            x.h("summary", { text: entry.name }), folders, notes);
        node.addEventListener("toggle", () => {
            if (xs.state.filter) return;
            if (node.open) shut.delete(key);
            else shut.add(key);
            x.store.set("xsynapse.shut", JSON.stringify([...shut]));
        });
        return node;
    }

    xs.tree = function () {
        const data = xs.state.data;

        if (!data) return;
        const shown = data.vaults.map(folder).filter(Boolean);

        if (!shown.length) shown.push(x.h("p", { class: "muted none", text: xs.t(xs.state.filter ? "nomatch" : "novault") }));
        x.$("#tree").replaceChildren(...shown);
        x.$("#tags").replaceChildren(...data.tags.map((entry) => x.h("button", {
            type: "button",
            class: "badge",
            text: `#${entry.tag} ${entry.notes}`,
            title: xs.t("tagged"),
            onclick: () => xs.graph.show({ tag: entry.tag }),
        })));
    };
})(window.x, window.xs);
