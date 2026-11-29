#!/usr/bin/env python3
"""tools/api_index.py: the API reference (docs/reference/), built from the headers.

Every public header of the engine (src/<layer>/*.h) opens with a comment block
whose first line says its job ("render3d/fog3d.h: depth fog, ..."). This tool
reads that line, the types the header defines (typedef struct / enum / union)
and the functions it declares, and writes one page a layer into
docs/reference/ (core.md, render.md, ...) and an index (README.md). The pages
are generated: change a header's opening comment, not the page.

    tools/api_index.py --write    write the pages again (after adding or changing a header)
    tools/api_index.py --check    (the default) fail if a header is missing from its page,
                                  or a page names a header that is gone

The check is ctest's "kit.api_reference": a new header without its line in the
reference fails the engine's tests. A comparison of every word would fail on
each new function too, so the check asks only that every header has its entry;
--write brings the rest up to date.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "src"
OUT = ROOT / "docs" / "reference"

# The layers, in the order of ARCHITECTURE.md's table, with one line on each.
LAYERS = [
    ("core", "the App and main loop, the event bus, randomness, maths, hashes and noise, paths, tuning, snapshots, the benchmark, the start-up checks"),
    ("render", "the GPU renderer and its post-effects, textures and shaders, the vector font, neon lines, sprites and pictures, a 2D camera, particles, backdrops"),
    ("render3d", "3D views drawn through the 2D renderer: vectors, cameras, painter's sorting, meshes, clipping, orientation, particles, fog, sky, lands; the lit depth pass, posed shapes and the world kit's props"),
    ("physics", "world building that knows no game: land, blocks, tile maps, generated maps and lands, flow fields, aiming, 2D shots, 3D collisions, scattering"),
    ("input", "keyboard, gamepad and mouse turned into the game's actions and axes, rebinding"),
    ("audio", "the mixer, the synth, WAV and OGG music, events turned into sounds"),
    ("ui", "menus, toasts, the theme, HUD anchors and bars, inventory, speech, minimap, radar, reticle"),
    ("systems", "the save file, key-value files, score tables, achievements, stats, the weapon rack, line parsing, the run's rules; the walking map and the world kit's doors, pickups, barrels and walkers"),
    ("states", "the screens round the game: title, launch, play, pause, settings, controls, achievements, high scores, name entry, demo, how to play"),
]

COMMENT = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)


def header_job(text, rel):
    """The first paragraph of the opening comment block, without 'path: '."""
    m = re.match(r"\s*/\*(.*?)\*/", text, re.S)
    if not m:
        return None
    lines = [re.sub(r"^\s*\*? ?", "", ln).rstrip() for ln in m.group(1).split("\n")]
    lines = [ln for ln in lines if not re.fullmatch(r"=+", ln.strip())]
    while lines and not lines[0].strip():
        lines.pop(0)
    para = []
    for ln in lines:
        if not ln.strip():
            break
        para.append(ln.strip())
    job = " ".join(para)
    job = re.sub(r"^" + re.escape(rel) + r"\s*:\s*", "", job)
    job = re.sub(r"^[\w/]+\.h\s*:\s*", "", job)   # a path written another way
    return job or None


def top_level_chunks(code):
    """Cuts code (comments and preprocessor lines removed) into top-level
    declarations: each ends at a ';' outside braces, or at the '}' that ends a
    function's body."""
    chunks, cur, depth = [], [], 0
    for ch in code:
        cur.append(ch)
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0:
                head = "".join(cur).split("{", 1)[0]
                if ")" in head and not re.match(r"\s*(typedef|struct|enum|union)\b", head) and "=" not in head:
                    chunks.append("".join(cur))
                    cur = []
        elif ch == ";" and depth == 0:
            chunks.append("".join(cur))
            cur = []
    return [c.strip() for c in chunks if c.strip()]


def header_api(text):
    """(types, functions) a header declares, in the order they appear."""
    code = COMMENT.sub(" ", text)
    code = "\n".join(ln for ln in code.split("\n") if not ln.lstrip().startswith("#"))
    types, funcs = [], []
    for chunk in top_level_chunks(code):
        flat = " ".join(chunk.split())
        if flat.startswith("typedef"):
            m = re.match(r"typedef\s+(struct|enum|union)\s*(\w+)?", flat)
            name = re.search(r"(\w+)\s*;\s*$", flat)
            if "(" in flat.split("{")[0] and not m:
                fm = re.search(r"\(\s*\*\s*(\w+)\s*\)", flat)   # a function pointer type
                if fm:
                    types.append(fm.group(1))
                continue
            if name:
                types.append(name.group(1))
            continue
        if re.match(r"(struct|enum|union)\b", flat) or flat.startswith("extern"):
            continue
        head = flat.split("{", 1)[0]
        if "(" not in head or "=" in head.split("(", 1)[0]:
            continue
        m = re.search(r"(\w+)\s*\($", head.split("(", 1)[0] + "(")
        if m and m.group(1) not in ("_Static_assert", "static_assert"):
            funcs.append(m.group(1))
    seen = set()
    return [t for t in types if not (t in seen or seen.add(t))], [f for f in funcs if not (f in seen or seen.add(f))]


def headers(layer):
    return sorted((SRC / layer).glob("*.h"))


def layer_page(layer, about):
    out = [f"# `src/{layer}/`: {about}", "",
           "Generated by `tools/api_index.py --write` from each header's opening comment and declarations: change the",
           "header, then run it. [The index](README.md) lists the layers; [ARCHITECTURE.md](../../ARCHITECTURE.md) says how they fit.", ""]
    for path in headers(layer):
        rel = f"{layer}/{path.name}"
        text = path.read_text(encoding="utf-8")
        job = header_job(text, rel) or "(no opening comment: add one saying the header's job)"
        types, funcs = header_api(text)
        out.append(f"## `{rel}`")
        out.append(job)
        out.append("")
        if types:
            out.append("- Types: " + ", ".join(f"`{t}`" for t in types))
        if funcs:
            out.append("- Functions: " + ", ".join(f"`{f}`" for f in funcs))
        if types or funcs:
            out.append("")
    return "\n".join(out).rstrip() + "\n"


def index_page():
    out = ["# The API reference", "",
           "One page for each layer of the engine (`src/`), with every public header: its job (the first lines of its",
           "opening comment), the types it defines and the functions it declares. The pages are generated by",
           "`tools/api_index.py --write`; ctest's `kit.api_reference` fails when a header is missing from them. How to",
           "use each part is in [the guide](../MAKING_A_GAME.md); how the layers depend on each other in",
           "[ARCHITECTURE.md](../../ARCHITECTURE.md).", "",
           "| Layer | Headers | What it holds |", "|---|---|---|"]
    for layer, about in LAYERS:
        out.append(f"| [`{layer}`]({layer}.md) | {len(headers(layer))} | {about} |")
    return "\n".join(out) + "\n"


def write():
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "README.md").write_text(index_page(), encoding="utf-8")
    for layer, about in LAYERS:
        (OUT / f"{layer}.md").write_text(layer_page(layer, about), encoding="utf-8")
    print(f"api_index: wrote {len(LAYERS) + 1} pages in {OUT.relative_to(ROOT)}")
    return 0


def check():
    problems = []
    known = {layer for layer, _ in LAYERS}
    for d in sorted(p for p in SRC.iterdir() if p.is_dir()):
        if d.name not in known and d.name not in ("defaults", "third_party") and list(d.glob("*.h")):
            problems.append(f"src/{d.name}/: a layer api_index.py does not know (add it to LAYERS)")
    for layer, _ in LAYERS:
        page = OUT / f"{layer}.md"
        if not page.exists():
            problems.append(f"{page.relative_to(ROOT)}: missing")
            continue
        listed = set(re.findall(r"^## `([\w/]+\.h)`", page.read_text(encoding="utf-8"), re.M))
        have = {f"{layer}/{p.name}" for p in headers(layer)}
        for rel in sorted(have - listed):
            problems.append(f"src/{rel}: not in {page.relative_to(ROOT)}")
        for rel in sorted(listed - have):
            problems.append(f"{page.relative_to(ROOT)}: names {rel}, which is gone")
        for path in headers(layer):
            if header_job(path.read_text(encoding="utf-8"), f"{layer}/{path.name}") is None:
                problems.append(f"src/{layer}/{path.name}: no opening comment saying its job")
    for p in problems:
        print(p)
    if problems:
        print("api_index: run tools/api_index.py --write (and give every header its opening comment)")
    print(f"api_index: {len(problems)} problem(s)")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(write() if "--write" in sys.argv[1:] else check())
