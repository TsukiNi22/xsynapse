// The state shared by the scripts and the calls to the computer
window.xs = window.xs || {};

(function (x, xs) {
    "use strict";

    xs.state = {
        data: null, // vaults, tags and who we are
        note: null, // the one shown
        view: "page", // or "graph"
        filter: "",
    };

    async function answer(response) {
        const body = await response.json().catch(() => null);

        if (!response.ok) {
            const error = new Error((body && body.error) || `${response.status} ${response.statusText}`);
            error.status = response.status;
            throw error;
        }
        return body;
    }

    function stopped(error) {
        if (error instanceof TypeError) throw new Error("The computer does not answer: is xsynapse still serving?");
        throw error;
    }

    xs.get = function (path, parameters) {
        const query = new URLSearchParams(parameters || {}).toString();

        return fetch(`/api/${path}${query ? "?" : ""}${query}`, { cache: "no-store" }).then(answer).catch(stopped);
    };

    xs.post = function (path, body) {
        return fetch(`/api/${path}`, {
            method: "POST",
            cache: "no-store",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify(body),
        }).then(answer).catch(stopped);
    };

    xs.fail = (error) => x.toast(error.message, "danger", 6000);

    // A question with one field. null: cancelled
    xs.ask = async function (title, value, placeholder) {
        const field = x.h("input", { class: "input", value: value || "", placeholder: placeholder || "", "aria-label": title });
        const accepted = x.modal({
            title,
            body: field,
            actions: [{ label: "Cancel", value: false }, { label: "OK", value: true, kind: "primary" }],
        });

        field.addEventListener("keydown", (event) => {
            if (event.key === "Enter") x.$("dialog[open] .btn.primary").click();
        });
        field.focus();
        field.select();
        return (await accepted) ? field.value.trim() : null;
    };
})(window.x, window.xs);
