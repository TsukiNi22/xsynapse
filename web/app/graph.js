// The graph on a canvas. Positions come from the computer: here they are projected, moved and picked
(function (x, xs) {
    "use strict";

    const FOCAL = 900; // of the 3D perspective
    const view = { scale: 1, x: 0, y: 0, yaw: 0.4, pitch: 0.3 };
    const filters = { vault: "", folder: "", tag: "", text: "", center: "", depth: 1, dims: 2 };
    const pinned = new Map(); // nodes moved by hand, kept when the graph is asked again
    let graph = { nodes: [], edges: [] };
    let near = []; // neighbours of each node
    let placed = []; // on screen
    let hover = -1;
    let drag = null;
    let asked = 0;

    const canvas = () => x.$("#canvas");
    const keyOf = (node) => `${node.vault}/${node.path}`;
    const colour = (name) => getComputedStyle(document.documentElement).getPropertyValue(name).trim();

    // A hue of its own for each folder, the same from one visit to the next
    function hue(node) {
        let hash = 0;

        for (const c of `${node.vault}/${node.folder}`) hash = (hash * 31 + c.charCodeAt(0)) % 360;
        return `hsl(${hash}, 55%, 52%)`;
    }

    function project(node, width, height) {
        let { x: px, y: py, z: pz } = node;
        let depth = 1;

        if (filters.dims === 3) {
            const side = px * Math.cos(view.yaw) - pz * Math.sin(view.yaw);
            const far = px * Math.sin(view.yaw) + pz * Math.cos(view.yaw);
            pz = py * Math.sin(view.pitch) + far * Math.cos(view.pitch);
            py = py * Math.cos(view.pitch) - far * Math.sin(view.pitch);
            px = side;
            depth = FOCAL / Math.max(FOCAL + pz, FOCAL / 4);
        }
        return {
            x: width / 2 + view.x + px * depth * view.scale,
            y: height / 2 + view.y + py * depth * view.scale,
            r: (3 + Math.sqrt(node.degree) * 2) * depth * Math.min(Math.max(view.scale, 0.6), 2),
            depth,
        };
    }

    function draw() {
        const node = canvas();
        const width = node.clientWidth;
        const height = node.clientHeight;
        const ratio = window.devicePixelRatio || 1;

        if (!width || !height) return;
        node.width = width * ratio;
        node.height = height * ratio;
        const paint = node.getContext("2d");
        paint.setTransform(ratio, 0, 0, ratio, 0, 0);
        placed = graph.nodes.map((entry) => project(entry, width, height));

        const lit = (i) => hover < 0 || i === hover || near[hover].has(i);
        paint.lineWidth = 1;
        for (const [from, to] of graph.edges) {
            const touched = from === hover || to === hover;
            paint.globalAlpha = hover < 0 ? 0.5 : touched ? 1 : 0.1;
            paint.strokeStyle = colour(touched ? "--accent" : "--muted");
            paint.beginPath();
            paint.moveTo(placed[from].x, placed[from].y);
            paint.lineTo(placed[to].x, placed[to].y);
            paint.stroke();
        }

        const order = graph.nodes.map((entry, i) => i).sort((a, b) => placed[a].depth - placed[b].depth);
        const shown = (i) => Boolean(xs.state.note) && keyOf(graph.nodes[i]) === `${xs.state.note.vault}/${xs.state.note.path}`;
        for (const i of order) {
            const at = placed[i];
            paint.globalAlpha = lit(i) ? Math.min(1, at.depth) : 0.15;
            paint.fillStyle = shown(i) ? colour("--accent") : hue(graph.nodes[i]);
            paint.beginPath();
            paint.arc(at.x, at.y, at.r, 0, 2 * Math.PI);
            paint.fill();
        }
        names(paint, order.filter(lit), shown);
        paint.globalAlpha = 1;
        x.$("#hover").textContent = hover < 0 ? `${graph.nodes.length} notes, ${graph.edges.length} links`
            : `${graph.nodes[hover].title}  (${graph.nodes[hover].vault}${graph.nodes[hover].folder ? ` / ${graph.nodes[hover].folder}` : ""})`;
    }

    // The names that find room: the one pointed at, the note read, then the most linked
    function names(paint, order, shown) {
        const rank = (i) => (i === hover ? 2e9 : shown(i) ? 1e9 : graph.nodes[i].degree);
        const taken = [];

        paint.font = `12px ${colour("--font") || "sans-serif"}`;
        paint.textAlign = "center";
        paint.fillStyle = colour("--text");
        for (const i of order.sort((a, b) => rank(b) - rank(a))) {
            const at = placed[i];
            const letters = [...graph.nodes[i].title];
            const title = letters.length > 32 ? `${letters.slice(0, 31).join("")}\u2026` : graph.nodes[i].title;
            const half = paint.measureText(title).width / 2 + 2;
            const box = { left: at.x - half, right: at.x + half, top: at.y + at.r, bottom: at.y + at.r + 16 };
            const hidden = taken.some((other) => box.left < other.right && box.right > other.left
                && box.top < other.bottom && box.bottom > other.top);

            if (hidden && i !== hover) continue;
            taken.push(box);
            paint.globalAlpha = Math.min(1, at.depth);
            paint.fillText(title, at.x, at.y + at.r + 12);
        }
    }

    function fit() {
        const width = canvas().clientWidth;
        const height = canvas().clientHeight;
        const reach = graph.nodes.reduce((most, node) => Math.max(most, Math.abs(node.x), Math.abs(node.y)), 1);

        view.x = 0;
        view.y = 0;
        view.scale = Math.min(3, (Math.min(width, height) / 2 - 24) / reach) || 1;
        draw();
    }

    async function load() {
        const wanted = ++asked;
        const parameters = {};

        for (const [name, value] of Object.entries(filters)) if (value !== "") parameters[name] = value;
        try {
            const answer = await xs.get("graph", parameters);
            if (wanted !== asked) return; // a later question was asked meanwhile
            graph = answer;
            near = graph.nodes.map(() => new Set());
            for (const [from, to] of graph.edges) {
                near[from].add(to);
                near[to].add(from);
            }
            for (const node of graph.nodes) Object.assign(node, pinned.get(`${filters.dims}:${keyOf(node)}`));
            hover = -1;
            fit();
        } catch (error) {
            xs.fail(error);
        }
    }

    function under(event) {
        const box = canvas().getBoundingClientRect();
        const px = event.clientX - box.left;
        const py = event.clientY - box.top;

        for (let i = placed.length - 1; i >= 0; --i) {
            if (Math.hypot(placed[i].x - px, placed[i].y - py) <= placed[i].r + 4) return i;
        }
        return -1;
    }

    function zoom(factor, px, py) {
        const box = canvas().getBoundingClientRect();
        const cx = (px ?? box.width / 2) - box.width / 2;
        const cy = (py ?? box.height / 2) - box.height / 2;
        const scale = Math.min(8, Math.max(0.05, view.scale * factor));

        // What is under the pointer stays under it
        view.x = cx - (cx - view.x) * (scale / view.scale);
        view.y = cy - (cy - view.y) * (scale / view.scale);
        view.scale = scale;
        draw();
    }

    function moved(event) {
        if (!drag) {
            const found = under(event);
            if (found !== hover) {
                hover = found;
                canvas().style.cursor = found < 0 ? "grab" : "pointer";
                draw();
            }
            return;
        }
        const dx = event.clientX - drag.x;
        const dy = event.clientY - drag.y;
        drag.x = event.clientX;
        drag.y = event.clientY;
        drag.length += Math.abs(dx) + Math.abs(dy);
        if (drag.node >= 0 && filters.dims === 2) {
            const node = graph.nodes[drag.node];
            node.x += dx / view.scale;
            node.y += dy / view.scale;
            pinned.set(`2:${keyOf(node)}`, { x: node.x, y: node.y });
        } else if (filters.dims === 3 && !event.shiftKey) {
            view.yaw += dx / 150;
            view.pitch = Math.min(1.5, Math.max(-1.5, view.pitch + dy / 150));
        } else {
            view.x += dx;
            view.y += dy;
        }
        draw();
    }

    function open(i) {
        xs.open(graph.nodes[i].vault, graph.nodes[i].path);
    }

    function keys(event) {
        const step = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1] }[event.key];

        if (step && filters.dims === 3 && !event.shiftKey) {
            view.yaw += step[0] / 10;
            view.pitch += step[1] / 10;
        } else if (step) {
            view.x += step[0] * 30;
            view.y += step[1] * 30;
        } else if (event.key === "+" || event.key === "-") {
            zoom(event.key === "+" ? 1.2 : 1 / 1.2);
        } else if (event.key === "0") {
            fit();
        } else if ((event.key === "n" || event.key === "p") && graph.nodes.length) {
            hover = (hover + (event.key === "n" ? 1 : graph.nodes.length - 1)) % graph.nodes.length;
        } else if (event.key === "Enter" && hover >= 0) {
            open(hover);
        } else {
            return;
        }
        event.preventDefault();
        draw();
    }

    function bar() {
        const field = (name, placeholder) => x.h("input", {
            class: "input",
            value: filters[name],
            placeholder,
            "aria-label": placeholder,
            onchange: (event) => { filters[name] = event.target.value.trim(); load(); },
        });
        const dims = x.segmented([{ id: "2", label: "2D" }, { id: "3", label: "3D" }], String(filters.dims),
            (chosen) => { filters.dims = Number(chosen); load(); }, xs.t("dims"));
        const local = filters.center && [
            x.segmented([1, 2, 3].map((depth) => ({ id: String(depth), label: String(depth) })), String(filters.depth),
                (chosen) => { filters.depth = Number(chosen); load(); }, xs.t("depth")),
            x.button(xs.t("whole"), { onclick: () => xs.graph.show({ center: "" }) }),
        ];

        x.$("#graph-bar").replaceChildren(dims, field("folder", xs.t("folder")), field("tag", xs.t("tag")), field("text", xs.t("holds")),
            ...(local || []), x.button(xs.t("fit"), { onclick: fit, title: "0" }));
    }

    function listen() {
        const node = canvas();

        node.addEventListener("pointerdown", (event) => {
            drag = { x: event.clientX, y: event.clientY, node: under(event), length: 0 };
            node.setPointerCapture(event.pointerId);
        });
        node.addEventListener("pointermove", moved);
        node.addEventListener("pointerup", () => {
            const done = drag;
            drag = null;
            if (done && done.node >= 0 && done.length < 5) open(done.node);
        });
        node.addEventListener("pointercancel", () => { drag = null; });
        node.addEventListener("dblclick", (event) => {
            const found = under(event);
            if (found >= 0) xs.graph.show({ center: keyOf(graph.nodes[found]) });
        });
        node.addEventListener("wheel", (event) => {
            const box = node.getBoundingClientRect();
            event.preventDefault();
            zoom(event.deltaY < 0 ? 1.15 : 1 / 1.15, event.clientX - box.left, event.clientY - box.top);
        }, { passive: false });
        node.addEventListener("keydown", keys);
        new ResizeObserver(draw).observe(node);
        x.theme.onChange(draw);
    }

    xs.graph = {
        listen,
        // `chosen`: the filters that change
        show(chosen) {
            Object.assign(filters, chosen || {});
            xs.view("graph");
            bar();
            load();
        },
    };
})(window.x, window.xs);
