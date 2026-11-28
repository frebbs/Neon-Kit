#!/usr/bin/env python3
"""tools/check_words.py: the engine keeps no game's words in its strings.

The engine (src/) is shared by every game, so the words its own screens print
must come from the game (game/game_info.h, core/words.h, the .def lists), not
be written into the engine. This looks at every STRING LITERAL in src/ (not
comments: they may talk about games freely) for the words in WORDS, and fails
if one is found outside ALLOWED.

ALLOWED is the list of places that may still say them, each with its reason.
It should only ever get shorter.
Run by ctest as "kit.words".
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
WORDS = re.compile(r"\b(WAVES?|CRAFT|SHIPS?|ENEM(Y|IES)|ROOMS?|HERO|CRAWLERS?|PODS?)\b")
ALLOWED = {
    "src/core/words.h": "the default words, which a game replaces",
    "src/states/access.c": "the accessibility screen explains its 'shapes' setting in a shooter's words (TECH_DEBT TD-010)",
}
COMMENT = re.compile(r"/\*.*?\*/", re.S)
STRING = re.compile(r'"((?:[^"\\\n]|\\.)*)"')


def main():
    problems = []
    for path in sorted(p for p in (ROOT / "src").rglob("*") if p.suffix in (".c", ".h")):
        rel = path.relative_to(ROOT).as_posix()
        if "third_party" in path.parts or rel in ALLOWED:
            continue
        text = COMMENT.sub(lambda m: "\n" * m.group(0).count("\n"), path.read_text(encoding="utf-8"))
        for number, line in enumerate(text.split("\n"), 1):
            if line.lstrip().startswith("#include"):
                continue
            for literal in STRING.findall(line):
                if WORDS.search(literal):
                    problems.append(f'{rel}:{number}: "{literal}" is a game\'s word: take it from the game (core/words.h)')
    for p in problems:
        print(p)
    print(f"check_words: {len(problems)} problem(s)")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
