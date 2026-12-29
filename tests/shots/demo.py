#!/usr/bin/env python3
"""Demo vaults of the screen pictures: long titles, accents, symbols, many notes, a version and a trashed note."""

import subprocess
import sys
from pathlib import Path

def run(program: str, arguments: list[str], text: str = "") -> None:
    subprocess.run([program, *arguments], input=text, text=True, check=True, stdout=subprocess.DEVNULL)

def write(program: str, place: str, text: str) -> str:
    """The id of the note written, from the answer `ok <id>.<section>,...`."""
    done = subprocess.run([program, "write", "-", "--in", place], input=text, text=True, check=True, stdout=subprocess.PIPE)

    return done.stdout.split()[1].split(".")[0]

def main() -> int:
    program = sys.argv[1]
    folder = Path(sys.argv[2])

    run(program, ["vault", "add", "work", str(folder / "work")])
    run(program, ["vault", "add", "personal", str(folder / "personal")])
    checklist = write(program, "work/projects", "# Release checklist #release #process\n"
          "== rule\nbranch: main only, tag after a green build\n++\n"
          "Every package is installed in a clean container before the release is announced. "
          "See [[Une très longue note]] and [[Not written yet]].\n"
          "== fact\nsigning: key of the repository\n"
          "== step\norder: tests, packages, install check, release")
    write(program, "work/projects", "# Une très longue note : où tout ce qui dépasse doit rester lisible à l'écran"
          " #français #long\n" + "".join(
              f"== fact\nélément-{i}: café, naïve, œuvre, « guillemets », → 😀 {'mot ' * 14}\n++\n"
              f"Détail {i} : " + "une phrase assez longue pour aller à la ligne plusieurs fois. " * 4 + "\n"
              for i in range(1, 9)) + "== rule\nsee: [[Release checklist]]")
    write(program, "work/projects", "# Averylongtitlewithoutanyspaceatallthatmustnotbreakthelayoutofthesidebar\n"
          "== fact\nurl: https://example.org/a/very/long/path/that/goes/on/and/on/without/any/space/at/all/index.html\n"
          "++\nSee [[Release checklist]].")
    for i in range(1, 31):
        write(program, "work/meetings", f"# Meeting {i:02d} of the team #meeting\n"
              f"== fact\nroom: {i}\n++\nSee [[Release checklist]].")
    write(program, "personal", "# Courses de la semaine #maison\n== todo\nliste: pain, œufs, crème brûlée")
    write(program, "personal/trips", "# Voyage à Kyōto — 京都 #voyage\n== fact\nquand: printemps")
    write(program, "work", "# Old idea\n== fact\nkept: no")
    run(program, ["delete", "Old idea"])
    run(program, ["write", "== fact\nchannel: stable and pre-release", "--ref", checklist])
    return 0

if __name__ == "__main__":
    sys.exit(main())
