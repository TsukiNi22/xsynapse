// Page of a device not paired yet: the code `xsynapse share` shows goes in the body of a POST, never in a URL
(function (x) {
    "use strict";

    // Sent as the name of the device, changed later from the computer
    function deviceName() {
        const system = /Android|iPhone|iPad|Windows|Mac OS|Linux/.exec(navigator.userAgent);

        return system ? `${system[0]} browser` : "browser";
    }

    async function pair(code) {
        const response = await fetch("/pair", {
            method: "POST",
            cache: "no-store",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ code, name: deviceName() }),
            signal: AbortSignal.timeout(30000),
        }).catch(() => {
            throw new Error("The computer does not answer: check the network, then try again.");
        });

        if (!response.ok) {
            const answer = await response.json().catch(() => ({}));
            throw new Error(answer.error || `refused (${response.status})`);
        }
        location.replace("/");
    }

    x.i18n.set("en");
    const form = x.pairEntry(pair);

    // The Android application gives the code of a link to the loaded page, never in a URL: sent as if typed
    function paired(code) {
        form.querySelector("input").value = code;
        form.requestSubmit();
    }

    x.$("#pair").replaceChildren(form);
    if (window.xPairingCode) paired(window.xPairingCode);
    else window.addEventListener("x-pairing-code", (event) => paired(event.detail), { once: true });
})(window.x);
