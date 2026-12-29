// Start, views, search palette, new note, trash, devices and shortcuts
(function (x, xs) {
    "use strict";

    const REFRESH = 10000; // agents write while the page is open
    const ARROWS = { ArrowDown: 1, ArrowUp: -1 };
    const PAGE = Math.random().toString(36).slice(2); // the computer drops the older searches of this page
    const narrow = window.matchMedia("(max-width: 720px)"); // as style.css
    let views = null;
    let wait = 0; // ms before the next try while cut off
    let next = 0;

    // Says what keeps the page from the computer, until it is gone
    function link(error) {
        const bar = x.$("#link");

        bar.hidden = !error;
        if (!error) return;
        bar.textContent = xs.t(error.status === 403 ? "ended" : "cut");
    }

    // What the middle shows before a note is chosen, with what can be done there
    function welcome() {
        const article = x.$("#note");
        const count = vaults().length;

        if (xs.state.note || (article.firstChild && article.firstChild.dataset.vaults === undefined)) return;
        if (article.firstChild && article.firstChild.dataset.vaults === String(count)) return; // already there
        article.replaceChildren(x.h("div", { class: "stack start", "data-vaults": String(count) },
            x.h("p", { class: "empty", text: xs.t(count ? "choose" : "novault") }),
            count > 0 && x.h("div", { class: "row center" },
                x.button(xs.t("search"), { onclick: palette }),
                x.button(xs.t("new"), { kind: "primary", onclick: () => create() }))));
    }

    function tick() {
        if (!document.hidden && !x.$("dialog[open]") && !x.$(".menu")) xs.refresh();
        else next = setTimeout(tick, REFRESH);
    }

    xs.refresh = async function () {
        try {
            xs.state.data = await xs.get("state");
            xs.tree();
            welcome();
            wait = 0;
            link(null);
        } catch (error) {
            if (error.offline || error.status === 403) {
                link(error);
                wait = Math.min(wait ? wait * 2 : 1000, 30000);
            } else {
                xs.fail(error);
            }
        }
        clearTimeout(next);
        next = setTimeout(tick, wait || REFRESH);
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
        const field = x.h("input", { class: "input", placeholder: xs.t("query"), "aria-label": xs.t("search") });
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
                if (!answer.hits.length) hits.append(x.h("p", { class: "muted", text: xs.t("nothing") }));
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
        x.modal({ title: xs.t("search"), body: x.h("div", { class: "stack palette" }, field, hits), actions: [{ label: xs.t("close") }] });
        field.focus();
    }

    // `kept`: what was typed for a note that could not be made, asked again with it
    async function create(kept) {
        if (x.$("dialog[open]")) return;
        if (!vaults().length) {
            x.toast(xs.t("novault"), "warn", 6000);
            return;
        }
        const typed = kept && kept.request ? kept : null;
        const request = typed ? typed.request : `${Date.now().toString(36)}-${Math.random().toString(36).slice(2)}`;
        const chosen = typed ? typed.vault : vault();
        const where = x.h("select", { class: "input", "aria-label": xs.t("vault") },
            vaults().map((name) => x.h("option", { value: name, text: name, selected: name === chosen })));
        const title = x.h("input", { class: "input", placeholder: xs.t("title"), "aria-label": xs.t("title") });
        const folder = x.h("input", { class: "input", placeholder: xs.t("folder_root"), "aria-label": xs.t("folder") });
        title.value = typed ? typed.title : "";
        folder.value = typed ? typed.folder : xs.state.note ? xs.state.note.folder : "";

        const accepted = x.modal({
            title: xs.t("new_note"),
            body: x.h("div", { class: "stack" }, where, title, folder),
            actions: [{ label: xs.t("cancel"), value: false }, { label: xs.t("create"), value: true, kind: "primary" }],
        });
        title.addEventListener("keydown", (event) => { if (event.key === "Enter") x.$("dialog[open] .btn.primary").click(); });
        title.focus();
        if (!(await accepted) || !title.value.trim()) return;
        const asked = { vault: where.value, title: title.value.trim(), folder: folder.value.trim(), request };
        let made = null;

        try {
            made = await xs.post("new", asked);
        } catch (error) {
            xs.fail(error);
            // The dialog closes after its answer: opened again once it is gone
            setTimeout(() => create(asked), 0);
            return;
        }
        await xs.refresh();
        await xs.open(made.vault, made.path);
        if (xs.state.note && xs.state.note.path === made.path) xs.edit();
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
            const body = entries.map((entry) => row(entry.path, xs.t("restore"), async () => {
                const back = await xs.post("untrash", { vault: name, entry: entry.entry });
                close();
                await xs.refresh();
                await xs.open(back.vault, back.path);
            }));
            if (!body.length) body.push(x.h("p", { class: "muted", text: xs.t("empty") }));
            await x.modal({ title: xs.t("trash_of", { name }), body: x.h("div", { class: "stack" }, body), actions: [{ label: xs.t("close") }] });
        } catch (error) {
            xs.fail(error);
        }
    }

    async function devices() {
        try {
            const answer = await xs.get("devices");
            const body = answer.devices.map((device) => row(device.name, xs.t("revoke"), async () => {
                await xs.post("revoke", { id: device.id });
                close();
            }));
            if (!body.length) body.push(x.h("p", { class: "muted", text: xs.t("unpaired") }));
            await x.modal({ title: xs.t("paired"), body: x.h("div", { class: "stack" }, body), actions: [{ label: xs.t("close") }] });
        } catch (error) {
            xs.fail(error);
        }
    }

    function more(event) {
        const admin = xs.state.data && xs.state.data.me.level === "admin";

        x.menu(event.currentTarget, [
            { label: xs.t("trash"), run: trash, disabled: !vaults().length },
            { label: xs.t("devices"), run: devices, disabled: !admin },
            ...(narrow.matches ? themes() : []),
        ]);
    }

    // On a narrow screen the switch of the top bar has no room: its choices are in the menu
    function themes() {
        return [["system", "theme.auto"], ["light", "theme.light"], ["dark", "theme.dark"]].map(([mode, key]) => ({
            label: `${x.theme.mode() === mode ? "\u2713 " : ""}${x.i18n.t("theme.label")}: ${x.i18n.t(key)}`,
            run: () => {
                x.theme.set(mode);
                x.$("#theme").replaceChildren(x.themeSwitch());
            },
        }));
    }

    function fromAddress() {
        const [name, path] = location.hash.slice(1).split("/").map(decodeURIComponent);

        if (name && path) xs.open(name, path);
    }

    async function start() {
        x.i18n.set("auto"); // the language of the browser
        views = x.segmented([{ id: "page", label: xs.t("notes") }, { id: "graph", label: xs.t("graph") }], "page",
            (chosen) => (chosen === "graph" ? xs.graph.show() : xs.view("page")), xs.t("view"));
        x.$("#views").replaceChildren(views);
        x.$("#theme").replaceChildren(x.themeSwitch());
        x.$("#find").addEventListener("click", palette);
        x.$("#new").addEventListener("click", () => create());
        x.$("#more").addEventListener("click", more);
        x.$("#filter").addEventListener("input", (event) => {
            xs.state.filter = event.target.value.trim().toLowerCase();
            xs.tree();
        });
        xs.graph.listen();

        window.addEventListener("online", () => xs.refresh());
        document.addEventListener("visibilitychange", () => { if (!document.hidden) xs.refresh(); });

        x.keys.bind("palette", palette);
        x.keys.bind("Ctrl+P", palette);
        x.keys.bind("new", () => create());
        x.keys.bind("save", () => xs.save());
        x.keys.bind("Ctrl+E", () => xs.edit());
        x.keys.bind("Ctrl+G", () => (xs.state.view === "graph" ? xs.view("page") : xs.graph.show()));

        await xs.refresh();
        fromAddress();
    }

    start();
})(window.x, window.xs);
