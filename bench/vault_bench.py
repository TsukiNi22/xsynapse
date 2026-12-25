#!/usr/bin/env python3
#**************************************************************#
#Edition:
#**  25/12/2026 by Tsukini
#
#File Name:
#**  vault_bench.py
#
#File Description:
#**  Speed and answer size of xsynapse on a generated vault: index, each search mode, list, links, read, write.
#**  Everything lives in one folder of its own (vault, settings, index), deleted after: nothing of the user is read
#**************************************************************#
import argparse
import json
import os
import random
import shutil
import statistics
import subprocess
import sys
import tempfile
import time
from pathlib import Path

WORDS = ("server cache index vector socket thread lock queue build release package token search note link graph folder "
         "backup restore branch commit merge parser buffer stream signal process memory kernel driver window screen "
         "button theme color layout export import schema table query filter sort group share device network tunnel "
         "certificate password setting option flag argument error warning retry timeout limit budget report audit test "
         "coverage crash leak profile benchmark deploy container image volume service daemon timer schedule").split()
ALPHABET = "abcdefghjkmnpqrstuvwxyz23456789"
FOLDERS = 20
STAMP = "2026-01-01T00:00Z bench"
MARKER = "quillfeather"  # in a few notes only, the word the precise searches look for
CHARS_PER_TOKEN = 4  # rough count of an English text

def sentence(rng: random.Random, length: int) -> str:
    return " ".join(rng.choice(WORDS) for _ in range(length)).capitalize() + "."

def title_of(number: int) -> str:
    rng = random.Random(number)
    return f"{rng.choice(WORDS).capitalize()} {rng.choice(WORDS)} {number}"

def id_of(number: int) -> str:
    text = ""
    value = number
    for _ in range(5):
        text += ALPHABET[value % len(ALPHABET)]
        value //= len(ALPHABET)
    return "b" + text  # a letter first: an id of digits only would read as a section number

def note_text(number: int, notes: int, sections: int, rng: random.Random) -> str:
    lines = ["syn 1", f"id {id_of(number)}", f"title {title_of(number)}",
             f"tags {rng.choice(WORDS)} {rng.choice(WORDS)}", f"made {STAMP}", f"edit {STAMP}"]
    for section in range(1, sections + 1):
        lines.append(f"@@ {section} {rng.choice(WORDS)}")
        lines.append(sentence(rng, 14))
        if section == 1 and number % 100 == 7:
            lines.append(f"{MARKER}: {sentence(rng, 6)}")
        lines.append("++")
        lines.extend(sentence(rng, 16) for _ in range(4))
        lines.append(f"See [[{title_of(rng.randrange(notes))}]].")
    return "\n".join(lines) + "\n"

def generate(vault: Path, notes: int, sections: int, seed: int) -> None:
    rng = random.Random(seed)
    for folder in range(FOLDERS):
        (vault / f"topic-{folder:02d}").mkdir(parents=True, exist_ok=True)
    for number in range(notes):
        path = vault / f"topic-{number % FOLDERS:02d}" / f"note-{number}.syn"
        path.write_text(note_text(number, notes, sections, rng), encoding="utf-8", newline="\n")

def folder_bytes(folder: Path) -> int:
    return sum(path.stat().st_size for path in folder.rglob("*") if path.is_file())

class Program:
    """The program under test, with settings, history and index in a folder of the bench."""

    def __init__(self, path: Path, home: Path) -> None:
        self.path = path
        self.env = {key: value for key, value in os.environ.items() if not key.startswith("XSYNAPSE_")}
        self.env["XSYNAPSE_HOME"] = str(home)

    def run(self, *arguments: str) -> tuple[float, str]:
        start = time.perf_counter()
        done = subprocess.run([str(self.path), *arguments], env=self.env, capture_output=True, encoding="utf-8",
                              errors="replace", timeout=3600, check=False)
        elapsed = time.perf_counter() - start
        if done.returncode != 0:
            raise SystemExit(f"vault_bench: {' '.join(arguments)}: exit {done.returncode}\n{done.stdout}{done.stderr}")
        return elapsed, done.stdout

def measure(program: Program, runs: int, *arguments: str) -> dict:
    times = []
    answer = ""
    for _ in range(runs):
        elapsed, answer = program.run(*arguments)
        times.append(elapsed * 1000)
    return {"command": " ".join(arguments), "median_ms": round(statistics.median(times), 1),
            "worst_ms": round(max(times), 1), "chars": len(answer),
            "tokens": (len(answer) + CHARS_PER_TOKEN - 1) // CHARS_PER_TOKEN}

def bench(program: Program, vault: Path, options: argparse.Namespace) -> dict:
    program.run("vault", "add", "bench", str(vault))
    generate(vault, options.notes, options.sections, options.seed)
    if options.model:
        program.run("settings", "vectors.url", options.url)
        program.run("settings", "vectors.model", options.model)
        program.run("settings", "vectors.enabled", "true")

    rows = [measure(program, 1, "index", "rebuild"), measure(program, options.runs, "index")]
    modes = [("exact", MARKER), ("grep", f"{MARKER[:5]}[a-z]+:"), ("fuzzy", MARKER[:-2] + "re"),
             ("rank", "server cache timeout"), ("auto", "server cache timeout")]
    if options.model:
        modes.append(("meaning", "the program answers too late"))
    rows.extend(measure(program, options.runs, "find", words, "--mode", mode) for mode, words in modes)

    note = id_of(7 % options.notes)
    rows.append(measure(program, options.runs, "list"))
    rows.append(measure(program, options.runs, "links", note, "--depth", "2"))
    rows.append(measure(program, options.runs, "read", f"{note}.1", "--again"))
    rows.append(measure(program, 1, "write", "--text", "# Bench addition\n== fact\nwritten by the bench"))
    rows.append(measure(program, 1, "index"))
    return {"notes": options.notes, "sections": options.sections, "model": options.model or None, "results": rows}

def report(result: dict) -> None:
    print(f"{result['notes']} notes, {result['sections']} sections each")
    print(f"vault {result['vault_bytes'] / 1e6:.1f} MB, settings, history and index {result['home_bytes'] / 1e6:.1f} MB")
    width = max(len(row["command"].replace("\n", " ")) for row in result["results"])
    print(f"{'command':<{width}}  {'median ms':>9}  {'worst ms':>9}  {'~tokens':>7}")
    for row in result["results"]:
        command = row["command"].replace("\n", " ")
        print(f"{command:<{width}}  {row['median_ms']:>9}  {row['worst_ms']:>9}  {row['tokens']:>7}")

def arguments() -> argparse.Namespace:
    root = Path(__file__).resolve().parent.parent
    cache = Path(os.environ.get("XDG_CACHE_HOME") or Path.home() / ".cache")
    parser = argparse.ArgumentParser(description="Speed and answer size of xsynapse on a generated vault.")
    parser.add_argument("--program", type=Path, default=root / "xsynapse", help="binary measured (default: %(default)s)")
    parser.add_argument("--notes", type=int, default=2000, help="notes of the vault (default: %(default)s)")
    parser.add_argument("--sections", type=int, default=3, help="sections of a note (default: %(default)s)")
    parser.add_argument("--runs", type=int, default=5, help="runs of a command that changes nothing (default: %(default)s)")
    parser.add_argument("--seed", type=int, default=1, help="seed of the generated text (default: %(default)s)")
    parser.add_argument("--dir", type=Path, default=cache, help="where the bench folder is made (default: %(default)s)")
    parser.add_argument("--model", default="", help="embedding model of a local server: adds the search by meaning")
    parser.add_argument("--url", default="http://127.0.0.1:11434", help="that server (default: %(default)s)")
    parser.add_argument("--json", action="store_true", help="the figures as JSON")
    parser.add_argument("--keep", action="store_true", help="the bench folder is not deleted")
    options = parser.parse_args()
    if options.notes < 1 or options.sections < 1 or options.runs < 1:
        parser.error("--notes, --sections and --runs start at 1")
    return options

def main() -> int:
    options = arguments()
    if not options.program.is_file():
        raise SystemExit(f"vault_bench: no program {options.program}: build it or give --program")
    options.dir.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="xsynapse-bench.", dir=options.dir))
    try:
        vault = work / "vault"
        home = work / "home"
        result = bench(Program(options.program.resolve(), home), vault, options)
        result["vault_bytes"] = folder_bytes(vault)
        result["home_bytes"] = folder_bytes(home)
        if options.json:
            print(json.dumps(result, indent=2))
        else:
            report(result)
    finally:
        if options.keep:
            sys.stderr.write(f"vault_bench: kept {work}\n")
        else:
            shutil.rmtree(work, ignore_errors=True)
    return 0

if __name__ == "__main__":
    sys.exit(main())
