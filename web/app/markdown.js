// The Markdown of a note as elements. Text never becomes HTML: nothing a note holds can run
(function (x, xs) {
    "use strict";

    const SCHEME = "xsynapse:";
    const INLINE = /(`[^`]+`)|(\*\*[^*]+\*\*)|(\*[^*\s][^*]*\*)|(~~[^~]+~~)|\[([^\]]*)\]\(([^)\s]+)\)|(https?:\/\/[^\s<>)\]]+)/;

    function link(text, address, follow) {
        if (address.startsWith(SCHEME)) {
            const target = decodeURIComponent(address.slice(SCHEME.length));
            return x.h("a", { href: "#", text, onclick: (event) => { event.preventDefault(); follow(target); } });
        }
        // Any other scheme stays text
        if (!/^https?:\/\//i.test(address)) return document.createTextNode(`${text} (${address})`);
        return x.h("a", { href: address, text, target: "_blank", rel: "noopener noreferrer" });
    }

    function inline(text, follow) {
        const nodes = [];
        let rest = text;

        for (let found = INLINE.exec(rest); found; found = INLINE.exec(rest)) {
            const [all, code, bold, italic, gone, label, address, bare] = found;

            nodes.push(document.createTextNode(rest.slice(0, found.index)));
            if (code) nodes.push(x.h("code", { text: code.slice(1, -1) }));
            else if (bold) nodes.push(x.h("strong", {}, inline(bold.slice(2, -2), follow)));
            else if (italic) nodes.push(x.h("em", {}, inline(italic.slice(1, -1), follow)));
            else if (gone) nodes.push(x.h("del", {}, inline(gone.slice(2, -2), follow)));
            else if (address) nodes.push(link(label, address, follow));
            else nodes.push(link(bare, bare, follow));
            rest = rest.slice(found.index + all.length);
        }
        nodes.push(document.createTextNode(rest));
        return nodes;
    }

    const cells = (line) => line.replace(/^\s*\||\|\s*$/g, "").split("|").map((cell) => cell.trim());
    const ITEM = /^(\s*)([-*+]|\d+[.)])\s+(.*)$/;

    function list(lines, at, follow) {
        const [, indent, mark] = ITEM.exec(lines[at]);
        const node = x.h(/\d/.test(mark) ? "ol" : "ul", {});

        while (at < lines.length) {
            const found = ITEM.exec(lines[at]);
            if (!found || found[1].length < indent.length) break;
            if (found[1].length > indent.length && node.lastChild) {
                const inner = list(lines, at, follow);
                node.lastChild.append(inner.node);
                at = inner.at;
                continue;
            }
            node.append(x.h("li", {}, inline(found[3], follow)));
            ++at;
        }
        return { node, at };
    }

    const STARTS = /^(#{1,6}\s|```|~~~|>|\s*([-*+]|\d+[.)])\s|\s*(---|\*\*\*)\s*$|\s*\|)/;

    function blocks(lines, follow) {
        const nodes = [];
        let at = 0;

        while (at < lines.length) {
            const line = lines[at];
            const heading = /^(#{1,6})\s+(.*)$/.exec(line);

            if (!line.trim()) {
                ++at;
            } else if (line.startsWith("```") || line.startsWith("~~~")) {
                const end = lines.findIndex((other, i) => i > at && other.startsWith(line.slice(0, 3)));
                const last = end < 0 ? lines.length : end;
                nodes.push(x.h("pre", {}, x.h("code", { text: lines.slice(at + 1, last).join("\n") })));
                at = last + 1;
            } else if (heading) {
                nodes.push(x.h(`h${heading[1].length}`, {}, inline(heading[2], follow)));
                ++at;
            } else if (/^\s*(---|\*\*\*)\s*$/.test(line)) {
                nodes.push(x.h("hr", {}));
                ++at;
            } else if (line.startsWith(">")) {
                const quoted = [];
                for (; at < lines.length && lines[at].startsWith(">"); ++at) quoted.push(lines[at].replace(/^>\s?/, ""));
                nodes.push(x.h("blockquote", {}, blocks(quoted, follow)));
            } else if (ITEM.test(line)) {
                const found = list(lines, at, follow);
                nodes.push(found.node);
                at = found.at;
            } else if (line.trim().startsWith("|") && /^\s*\|[\s:|-]+$/.test(lines[at + 1] || "")) {
                const head = x.h("tr", {}, cells(line).map((cell) => x.h("th", {}, inline(cell, follow))));
                const rows = [];
                for (at += 2; at < lines.length && lines[at].trim().startsWith("|"); ++at) {
                    rows.push(x.h("tr", {}, cells(lines[at]).map((cell) => x.h("td", {}, inline(cell, follow)))));
                }
                nodes.push(x.h("div", { class: "table-wrap" },
                    x.h("table", { class: "table" }, x.h("thead", {}, head), x.h("tbody", {}, rows))));
            } else {
                const paragraph = x.h("p", {});
                do {
                    const broken = lines[at].endsWith("  ");
                    paragraph.append(...inline(lines[at].trimEnd(), follow));
                    paragraph.append(broken ? x.h("br", {}) : " ");
                    ++at;
                } while (at < lines.length && lines[at].trim() && !STARTS.test(lines[at]));
                nodes.push(paragraph);
            }
        }
        return nodes;
    }

    // `follow`: a link to a note was chosen
    xs.markdown = (text, follow) => blocks(String(text).split("\n"), follow);
})(window.x, window.xs);
