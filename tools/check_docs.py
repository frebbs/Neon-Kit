#!/usr/bin/env python3
"""Checks the engine's documents: the links, the copied code and the guide's contents.

The job of this file: keep docs/ and the top-level .md files honest, so a reader (a person
or an AI agent) who follows a link or copies a snippet gets what the text promises. It is
run by ctest as kit.docs, and by hand:

    tools/check_docs.py              check everything; print each problem; exit 1 if any
    tools/check_docs.py --contents   print the rows the contents table in
                                     docs/MAKING_A_GAME.md should have (to paste)

Three checks:
1. Links. Every relative Markdown link [text](target) outside code resolves: the file (or
   folder) exists, and for target#anchor (or #anchor alone) the file has a heading whose
   GitHub-style anchor is that. Web links (http:, https:, mailto:) are not fetched, and a
   link that leads above the repository (../../releases: a page of the site hosting it) is
   left alone.
2. Snippets. A code block right after a line <!-- from: path/to/file.c --> must appear in
   that file verbatim: its lines, trimmed of the spaces at both ends and with blank lines
   left out, are a run of consecutive lines of the file (trimmed the same way). A line
   that is only "..." or "/* ... */" in the snippet marks a gap: the pieces either side of
   it must appear in that order, with anything between them.
3. Contents. In docs/MAKING_A_GAME.md each row of the contents table whose first cell links
   to a chapter (guide/<name>.md) lists that chapter's titles, in order, joined by "; ": its
   "## " headings and the bold words that open a paragraph (**A title.** text...).
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CONTENTS = ROOT / "docs" / "MAKING_A_GAME.md"

LINK = re.compile(r"(?<!!)\[([^\]]*)\]\(([^)\s]+)(?:\s+\"[^\"]*\")?\)")
IMAGE = re.compile(r"!\[([^\]]*)\]\(([^)\s]+)\)")
FROM = re.compile(r"^\s*<!--\s*from:\s*(\S+)\s*-->\s*$")
HEADING = re.compile(r"^(#{1,6})\s+(.*?)\s*#*\s*$")
TITLE = re.compile(r"^\*\*(.+?)\*\*")
GAP = {"...", "/* ... */", "// ..."}


def doc_files():
    """The documents checked: every .md under docs/, and the ones at the top."""
    files = sorted(ROOT.glob("*.md")) + sorted((ROOT / "docs").rglob("*.md"))
    return [f for f in files if f.is_file()]


def prose_lines(text):
    """Yields (line number, line) for the lines outside fenced code blocks (``` or ~~~)."""
    fence = None
    for number, line in enumerate(text.splitlines(), 1):
        stripped = line.lstrip()
        if fence is None:
            if stripped.startswith("```") or stripped.startswith("~~~"):
                fence = stripped[:3]
                continue
            yield number, line
        elif stripped.startswith(fence):
            fence = None


def slug(heading):
    """The anchor GitHub (and GitLab) give a heading: lower case, punctuation dropped,
    spaces to hyphens. Inline code marks and link syntax are dropped first."""
    text = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", heading)
    text = text.replace("`", "").replace("*", "").strip().lower()
    text = re.sub(r"[^\w\- ]", "", text)
    return text.replace(" ", "-")


_anchor_cache = {}


def anchors(path):
    """Every anchor a Markdown file's headings make (a repeated heading gets -1, -2...)."""
    if path not in _anchor_cache:
        seen = {}
        found = set()
        for _, line in prose_lines(path.read_text(encoding="utf-8")):
            match = HEADING.match(line)
            if not match:
                continue
            base = slug(match.group(2))
            count = seen.get(base, 0)
            seen[base] = count + 1
            found.add(base if count == 0 else f"{base}-{count}")
        _anchor_cache[path] = found
    return _anchor_cache[path]


def check_links(path, problems):
    text = path.read_text(encoding="utf-8")
    for number, line in prose_lines(text):
        # Code spans can hold brackets that are not links: blank them out first.
        line = re.sub(r"`[^`]*`", "", line)
        for match in list(LINK.finditer(line)) + list(IMAGE.finditer(line)):
            target = match.group(2)
            if re.match(r"^[a-z][a-z0-9+.-]*:", target, re.I):
                continue  # http:, https:, mailto: ...
            file_part, _, anchor = target.partition("#")
            where = f"{path.relative_to(ROOT)}:{number}"
            dest = path if file_part == "" else (path.parent / file_part).resolve()
            if file_part and ROOT not in dest.parents and dest != ROOT:
                continue  # above the repository: a page of the site that hosts it (../../releases)
            if not dest.exists():
                problems.append(f"{where}: broken link {target} (no {file_part})")
                continue
            if anchor and dest.suffix == ".md" and anchor not in anchors(dest):
                problems.append(f"{where}: broken link {target} (no heading #{anchor})")


def trimmed(lines):
    return [line.strip() for line in lines if line.strip()]


def contains_in_order(haystack, pieces):
    """True when each piece (a list of lines) is a consecutive run in haystack, in order."""
    start = 0
    for piece in pieces:
        if not piece:
            continue
        found = -1
        for i in range(start, len(haystack) - len(piece) + 1):
            if haystack[i:i + len(piece)] == piece:
                found = i
                break
        if found < 0:
            return False
        start = found + len(piece)
    return True


def check_snippets(path, problems):
    lines = path.read_text(encoding="utf-8").splitlines()
    i = 0
    while i < len(lines):
        match = FROM.match(lines[i])
        if not match:
            i += 1
            continue
        where = f"{path.relative_to(ROOT)}:{i + 1}"
        source = ROOT / match.group(1)
        j = i + 1
        while j < len(lines) and not lines[j].strip():
            j += 1
        if j >= len(lines) or not lines[j].lstrip().startswith("```"):
            problems.append(f"{where}: <!-- from: --> not followed by a code block")
            i = j
            continue
        k = j + 1
        while k < len(lines) and not lines[k].lstrip().startswith("```"):
            k += 1
        body = lines[j + 1:k]
        i = k + 1
        if not source.is_file():
            problems.append(f"{where}: snippet source {match.group(1)} does not exist")
            continue
        pieces, current = [], []
        for line in trimmed(body):
            if line in GAP:
                pieces.append(current)
                current = []
            else:
                current.append(line)
        pieces.append(current)
        haystack = trimmed(source.read_text(encoding="utf-8", errors="replace").splitlines())
        if not any(pieces):
            problems.append(f"{where}: empty snippet")
        elif not contains_in_order(haystack, pieces):
            problems.append(f"{where}: snippet is not verbatim in {match.group(1)}")


def chapter_titles(path):
    """A chapter's titles in order: its "## " headings and bold paragraph openers."""
    titles = []
    for _, line in prose_lines(path.read_text(encoding="utf-8")):
        if line.startswith("## "):
            titles.append(line[3:].strip())
            continue
        match = TITLE.match(line)
        if match:
            titles.append(match.group(1).strip().rstrip(".:").strip())
    return titles


def contents_rows():
    """(row as written, row as it should be, chapter) for each chapter row of the table."""
    rows = []
    for line in CONTENTS.read_text(encoding="utf-8").splitlines():
        cells = [c.strip() for c in line.strip().strip("|").split("|")] if line.startswith("|") else []
        if len(cells) != 2:
            continue
        match = LINK.search(cells[0])
        if not match or not match.group(2).startswith("guide/"):
            continue
        chapter = (CONTENTS.parent / match.group(2).partition("#")[0]).resolve()
        if not chapter.is_file():
            continue  # the link check reports it
        want = "; ".join(chapter_titles(chapter))
        rows.append((line, f"| {cells[0]} | {want} |", chapter, cells[1] == want))
    return rows


def check_contents(problems):
    listed = set()
    for _, want, chapter, ok in contents_rows():
        listed.add(chapter)
        if not ok:
            problems.append(f"docs/MAKING_A_GAME.md: the contents row for {chapter.name} should be:\n  {want}")
    for chapter in sorted((ROOT / "docs" / "guide").glob("*.md")):
        if chapter.resolve() not in listed:
            problems.append(f"docs/MAKING_A_GAME.md: chapter {chapter.name} is not in the contents table")


def main(argv):
    if "--contents" in argv:
        for _, want, _, _ in contents_rows():
            print(want)
        return 0
    problems = []
    files = doc_files()
    for path in files:
        check_links(path, problems)
        check_snippets(path, problems)
    check_contents(problems)
    for problem in problems:
        print(problem)
    print(f"check_docs: {len(files)} documents, {len(problems)} problem(s)")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
