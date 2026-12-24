// Start, views, search palette, new note, trash, devices and shortcuts
(function (x, xs) {
    "use strict";

    const REFRESH = 10000; // agents write while the page is open
    const ARROWS = { ArrowDown: 1, ArrowUp: -1 };
    const PAGE = Math.random().toString(36).slice(2); // the computer drops the older searches of this page
    let views = null;

    xs.refresh = async function () {
        try {
            xs.state.data = await xs.get("state");
            xs.tree();
        } catch (error) {
            xs.fail(error);
        }
    };

    xs.view = function (name) {
        xs.state.view = name;
        x.$("#page").hidden = name !== "page";
        x.$("#graph").hidden = name !== "graph";
        for (const button of x.$$("button", views)) button.setAttribute("aria-pressed", String(button.dataset.choice === name));
    };

    const vaults = () => (xs.state.data ? xs.state.data.vaults.map((vault) => vault.vault) : []);
    const vault = () => (xs.state.note ? xs.state.note.vault : vaults()[0]);
    const close = () => { const dialog = x.$("dialog[open]"); if (dialog) dialog.close(); };

    function palette() {
        if (x.$("dialog[open]")) return;
        const field = x.h("input", { class: "input", placeholder: "Words, #tag, \"exact text\", /regex/", "aria-label": "Search" });
        const hits = x.h("div", { id: "hits" });
        let timer = 0;
        let asked = 0;
        let at = 0;

        const mark = () => x.$$("button", hits).forEach((button, i) => {
            button.setAttribute("aria-current", String(i === at));
            if (i === at) button.scrollIntoView({ block: "nearest" });
        });

        async function search() {
            const wanted = ++asked;
            const q = field.value.trim();

            if (!q) {
                hits.replaceChildren();
                return;
            }
            try {
                const answer = await xs.get("search", { q, page: PAGE });
                if (wanted !== asked) return;
                at = 0;
                hits.replaceChildren(...answer.hits.map((hit) => x.h("button", {
                    type: "button",
                    class: "item",
                    onclick: () => { close(); xs.open(hit.vault, hit.path); },
                }, x.h("span", { text: hit.section ? `${hit.title} § ${hit.section}` : hit.title }),
                x.h("small", { text: hit.summary }))));
                if (!answer.hits.length) hits.append(x.h("p", { class: "muted", text: "Nothing found." }));
                mark();
            } catch (error) {
                if (wanted === asked) xs.fail(error);
            }
        }

        field.addEventListener("input", () => {
            clearTimeout(timer);
            timer = setTimeout(search, 150);
        });
        field.addEventListener("keydown", (event) => {
            const buttons = x.$$("button", hits);
            if (event.key === "Enter" && buttons[at]) buttons[at].click();
            else if (ARROWS[event.key] && buttons.length) at = (at + ARROWS[event.key] + buttons.length) % buttons.length;
            else return;
            event.preventDefault();
            mark();
        });
        x.modal({ title: "Search", body: x.h("div", { class: "stack palette" }, field, hits), actions: [{ label: "Close" }] });
        field.focus();
    }

    async function create() {
        if (x.$("dialog[open]") || !vaults().length) return;
        const where = x.h("select", { class: "input", "aria-label": "Vault" },
            vaults().map((name) => x.h("option", { value: name, text: name, selected: name === vault() })));
        const title = x.h("input", { class: "input", placeholder: "Title", "aria-label": "Title" });
        const folder = x.h("input", { class: "input", placeholder: "Folder (empty: the root)", "aria-label": "Folder" });
        folder.value = xs.state.note ? xs.state.note.folder : "";

        const accepted = x.modal({
            title: "New note",
            body: x.h("div", { class: "stack" }, where, title, folder),
            actions: [{ label: "Cancel", value: false }, { label: "Create", value: true, kind: "primary" }],
        });
        title.addEventListener("keydown", (event) => { if (event.key === "Enter") x.$("dialog[open] .btn.primary").click(); });
        title.focus();
        if (!(await accepted) || !title.value.trim()) return;
        try {
            const made = await xs.post("new", { vault: where.value, title: title.value.trim(), folder: folder.value.trim() });
            await xs.refresh();
            await xs.open(made.vault, made.path);
            xs.edit();
        } catch (error) {
            xs.fail(error);
        }
    }

    function row(text, label, run) {
        const button = x.button(label, {
            onclick: async () => {
                button.disabled = true;
                try {
                    await run();
                } catch (error) {
                    button.disabled = false;
                    xs.fail(error);
                }
            },
        });

        return x.h("div", { class: "row" }, x.h("span", { text }), x.h("span", { class: "spacer" }), button);
    }

    async function trash() {
        const name = vault();

        try {
            const { entries } = await xs.get("trash", { vault: name });
            const body = entries.map((entry) => row(entry.path, "Restore", async () => {
                const back = await xs.post("untrash", { vault: name, entry: entry.entry });
                close();
                await xs.refresh();
                await xs.open(back.vault, back.path);
            }));
            if (!body.length) body.push(x.h("p", { class: "muted", text: "Empty." }));
            await x.modal({ title: `Trash of ${name}`, body: x.h("div", { class: "stack" }, body), actions: [{ label: "Close" }] });
        } catch (error) {
            xs.fail(error);
        }
    }

    async function devices() {
        try {
            const answer = await xs.get("devices");
            const body = answer.devices.map((device) => row(device.name, "Revoke", async () => {
                await xs.post("revoke", { id: device.id });
                close();
            }));
            if (!body.length) body.push(x.h("p", { class: "muted", text: "No paired device." }));
            await x.modal({ title: "Paired devices", body: x.h("div", { class: "stack" }, body), actions: [{ label: "Close" }] });
        } catch (error) {
            xs.fail(error);
        }
    }

    function more(event) {
        const admin = xs.state.data && xs.state.data.me.level === "admin";

        x.menu(event.currentTarget, [
            { label: "Trash", run: trash, disabled: !vaults().length },
            { label: "Devices", run: devices, disabled: !admin },
        ]);
    }

    function fromAddress() {
        const [name, path] = location.hash.slice(1).split("/").map(decodeURIComponent);

        if (name && path) xs.open(name, path);
    }

    async function start() {
        x.i18n.set("en");
        views = x.segmented([{ id: "page", label: "Notes" }, { id: "graph", label: "Graph" }], "page",
            (chosen) => (chosen === "graph" ? xs.graph.show() : xs.view("page")), "View");
        x.$("#views").replaceChildren(views);
        x.$("#theme").replaceChildren(x.themeSwitch());
        x.$("#find").addEventListener("click", palette);
        x.$("#new").addEventListener("click", create);
        x.$("#more").addEventListener("click", more);
        x.$("#filter").addEventListener("input", (event) => {
            xs.state.filter = event.target.value.trim().toLowerCase();
            xs.tree();
        });
        xs.graph.listen();

        x.keys.bind("palette", palette);
        x.keys.bind("Ctrl+P", palette);
        x.keys.bind("new", create);
        x.keys.bind("save", () => xs.save());
        x.keys.bind("Ctrl+E", () => xs.edit());
        x.keys.bind("Ctrl+G", () => (xs.state.view === "graph" ? xs.view("page") : xs.graph.show()));

        await xs.refresh();
        fromAddress();
        setInterval(() => {
            if (!document.hidden && !x.$("dialog[open]") && !x.$(".menu")) xs.refresh();
        }, REFRESH);
    }

    start();
})(window.x, window.xs);
