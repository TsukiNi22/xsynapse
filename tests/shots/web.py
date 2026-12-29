#!/usr/bin/env python3
"""A picture of every page of the web interface, phone and desktop, light and dark, English and French."""

import re
import subprocess
import sys
import time
from collections.abc import Callable

from playwright.sync_api import Page, sync_playwright

PORT = 47610
BASE = f"http://127.0.0.1:{PORT}/"
SIZES = {"phone": (390, 844), "small": (800, 600), "desktop": (1440, 900), "wide": (2560, 1080)}
RUNS = [("phone", "light", "en-US"), ("phone", "dark", "fr-FR"), ("desktop", "light", "fr-FR"),
        ("desktop", "dark", "en-US"), ("small", "light", "en-US"), ("wide", "dark", "en-US")]

def serve(program: str) -> tuple[subprocess.Popen, str]:
    server = subprocess.Popen([program, "serve", "-p", str(PORT)], stdout=subprocess.PIPE, text=True)

    for line in server.stdout or []:
        found = re.search(r"http://\S+ticket=\S+", line)
        if found:
            return server, found.group(0)
    raise RuntimeError("the server gave no address")

class Pictures:
    """The pictures of one page: what failed is told, the others are still taken."""

    def __init__(self, page: Page, folder: str, prefix: str):
        self.page = page
        self.folder = folder
        self.prefix = prefix
        self.failed = []

    def take(self, name: str, steps: Callable[[], object] | None = None) -> None:
        try:
            if steps:
                steps()
            time.sleep(0.8)
            self.page.screenshot(path=f"{self.folder}/{self.prefix}-{name}.png")
        except Exception as error:  # a missing control is a finding, not the end of the run
            self.failed.append(f"{self.prefix}-{name}: {str(error).splitlines()[0]}")

    def text(self, key: str) -> str:
        return self.page.evaluate("key => xs.t(key)", key)

    def press(self, scope: str, key: str) -> None:
        self.page.locator(scope).get_by_role("button", name=self.text(key), exact=True).first.click(timeout=4000)

    def close(self) -> None:
        self.page.keyboard.press("Escape")
        time.sleep(0.3)
        self.page.keyboard.press("Escape")

def note(shots: Pictures, title: str) -> None:
    toggle = shots.page.locator(".menu-toggle")

    if toggle.is_visible():
        toggle.click()
    shots.page.locator("#tree .item", has_text=title).first.click(timeout=4000)

def walk(shots: Pictures) -> None:
    page = shots.page

    shots.take("01-start")
    if page.locator(".menu-toggle").is_visible():
        shots.take("02-drawer", lambda: page.locator(".menu-toggle").click())
        page.locator(".menu-toggle").click()
    shots.take("03-note", lambda: note(shots, "Release checklist"))
    shots.take("04-note-long", lambda: note(shots, "Une très longue note"))
    shots.take("05-note-unbroken", lambda: note(shots, "Averylongtitle"))
    shots.take("06-edit", lambda: (note(shots, "Release checklist"), time.sleep(0.5), shots.press("#note", "edit")))
    shots.take("07-edit-drop", lambda: (page.locator("#note textarea").press("End"), page.keyboard.type(" typed"),
                                        shots.press("#note", "cancel")))
    shots.close()
    page.goto(BASE)
    time.sleep(1)
    shots.take("08-history", lambda: (note(shots, "Release checklist"), time.sleep(0.5), shots.press("#note", "history")))
    shots.close()
    shots.take("09-delete", lambda: shots.press("#note", "delete"))
    shots.close()
    shots.take("10-rename", lambda: shots.press("#note", "rename"))
    shots.close()
    shots.take("11-search", lambda: (page.locator("#find").click(), page.keyboard.type("release")))
    shots.close()
    shots.take("12-search-none", lambda: (page.locator("#find").click(), page.keyboard.type("zzzzzz")))
    shots.close()
    shots.take("13-new", lambda: page.locator("#new").click())
    shots.close()
    shots.take("14-more", lambda: page.locator("#more").click())
    shots.take("15-trash", lambda: page.locator(".menu").get_by_text(shots.text("trash")).click(timeout=4000))
    shots.close()
    shots.take("16-devices", lambda: (page.locator("#more").click(),
                                      page.locator(".menu").get_by_text(shots.text("devices")).click(timeout=4000)))
    shots.close()
    shots.take("17-filter-none", lambda: (page.locator(".menu-toggle").is_visible() and page.locator(".menu-toggle").click(),
                                          page.locator("#filter").fill("zzzzzz")))
    page.goto(BASE)
    time.sleep(1)
    shots.take("18-graph", lambda: (page.locator('#views button[data-choice="graph"]').click(), time.sleep(2)))
    page.goto(BASE)
    time.sleep(1)
    shots.take("19-offline", lambda: (note(shots, "Release checklist"), time.sleep(0.5), page.context.set_offline(True),
                                      page.evaluate("xs.refresh()"), time.sleep(1)))
    page.context.set_offline(False)

def main() -> int:
    program, folder = sys.argv[1], sys.argv[2]
    server, address = serve(program)
    failed = []

    try:
        with sync_playwright() as playwright:
            browser = playwright.chromium.launch(executable_path=sys.argv[3] if len(sys.argv) > 3 else None)
            owner = browser.new_context()
            owner.new_page().goto(address)
            time.sleep(1)
            state = owner.storage_state()
            owner.close()
            for size, scheme, language in RUNS:
                width, height = SIZES[size]
                options = {"viewport": {"width": width, "height": height}, "color_scheme": scheme, "locale": language,
                           "has_touch": size == "phone", "is_mobile": size == "phone"}
                prefix = f"web-{size}-{scheme}-{language[:2]}"
                context = browser.new_context(storage_state=state, **options)
                page = context.new_page()
                page.on("pageerror", lambda error, name=prefix: failed.append(f"{name}: script error: {error}"))
                page.goto(BASE)
                time.sleep(1.5)
                shots = Pictures(page, folder, prefix)
                walk(shots)
                failed += shots.failed
                context.close()
                stranger = browser.new_context(**options)
                page = stranger.new_page()
                page.goto(BASE)
                shots = Pictures(page, folder, prefix)
                shots.take("20-pairing")
                failed += shots.failed
                stranger.close()
            browser.close()
    finally:
        server.terminate()
        server.wait(timeout=10)
    print("\n".join(failed) if failed else "every page pictured")
    return 0

if __name__ == "__main__":
    sys.exit(main())
