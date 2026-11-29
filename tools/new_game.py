#!/usr/bin/env python3
"""tools/new_game.py: makes a new game repository from one of the engine's starters.

A game on Neon Kit lives in its own repository, beside the engine (../neon-kit).
The engine ships three STARTERS, each the smallest whole game of its kind:

    starters/2d          a 2D game drawn with the 2D batch (examples: sample, arena, rooms)
    starters/projected   3D drawn through the 2D batch, sorted far to near, no depth buffer (example: orbit)
    starters/depth       3D in the lit depth-buffered pass, with brushes and the world kit (example: halls)

This tool copies one of them into a new folder, gives it the new game's names,
and adds the files a repository needs round it (CMakeLists.txt that finds the
engine, CMakePresets.json, .gitignore, CLAUDE.md, HANDOVER.md, README.md,
CHANGELOG.md, DESIGN.md, TECH_DEBT.md, ENGINE_CANDIDATES.md; no LICENSE: the
author chooses one). The new game builds, tests and runs at once; its own work
then replaces the starter's pieces, marked in the code by comments that begin
"/* YOUR GAME:".

Usage:

    tools/new_game.py [DIR] --kind 2d|projected|depth --name "My Game"
                      [--id my_game] [--exe my_game] [--save-org mygame] [--save-app my-game]
                      [--kit PATH] [--no-git]
    tools/new_game.py --list        the kinds, each with its summary and examples

    DIR         the new repository's folder (default: the current folder). It may
                not exist yet (it is made) or may exist already: a .git, an .idea or
                other files of the author's are left alone. A file this tool would
                write is NEVER overwritten: if any exists, all of them are listed
                and nothing at all is written (exit code 2).
    --name      the game's title, as the window shows it ("My Game"). Upper-cased
                it is the logo on the title screen (GAME_NAME), drawn by the vector
                font, so it may use only A-Z, 0-9, spaces and - + . : !
    --id        a short id: lower-case letters, digits and _, starting with a
                letter (default: the name's words joined by _: my_game). It names
                the game's build folder (build/kit/<id>/), its tests (<id>.*) and its
                test file (tests/test_<id>.c).
    --exe       the program's name (default: the id).
    --save-org  --save-app   the two folders the game's saves go in
                (~/.local/share/<org>/<app>/; default: the id without _, and the id
                with - for _). Choose them once: changing them later hides the
                players' saves. The starter's own pair is refused. A WARNING is
                printed (the game is still made) when another game on this machine
                already uses the same pair: a game_info.h of a folder beside the
                new one, beside the engine or in it, with the same GAME_SAVE_ORG
                and GAME_SAVE_APP, or a save folder of that name that already
                exists (some game has saved there). Two games with one pair read
                and overwrite each other's settings, scores and unlocks.
    --kit PATH  the engine's folder, if it is not ../neon-kit beside DIR: it becomes
                the default NEON_KIT_DIR of the new CMakeLists.txt.
    --no-git    do not run "git init" (otherwise a DIR that is not inside a git
                repository gets "git init -b main"; nothing is added or committed).

Exit codes: 0 done; 1 a name or option is refused (nothing written); 2 a file
already exists (nothing written; argparse also uses 2 for a malformed command).

What it does, step by step:
  1. reads starters/<kind>/starter.cfg (key = value lines): the starter's own
     id, exe, name, window, save_org and save_app, its summary and its examples;
  2. works out the new names and checks them (the font's characters are read
     from src/render/font.c, so the check follows the font);
  3. plans every file: the starter's files (minus starter.cfg), with each of the
     starter's names replaced by the new one wherever it stands as a whole word,
     in the text and in the paths (the test file tests/test_<starter id>.c
     becomes tests/test_<id>.c), and NEON_GAME_NEEDS_KIT set to this engine's
     version (major.minor, from the project VERSION in the engine's
     CMakeLists.txt); then the templates in tools/new_game/ (*.in), their
     @PLACEHOLDERS@ filled (the list: template_values below);
  4. refuses if any planned file exists, else looks for another game with
     the same save names (save_name_clashes) and writes them all;
  5. runs git init unless told not to, and prints the next steps.

Python 3, standard library only. Tested by ctest's kit.new_game
(tests/check_new_game.py), which makes a game of every kind and configures it.
"""
import argparse
import datetime
import os
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent   # the engine's folder (this file is in tools/)
STARTERS = ROOT / "starters"
TEMPLATES = ROOT / "tools" / "new_game"
FONT = ROOT / "src" / "render" / "font.c"

# The keys every starter.cfg must have (the starter contract).
STARTER_KEYS = ("kind", "summary", "id", "exe", "name", "window", "save_org", "save_app", "examples")
# Ids the engine itself uses: its own tests are named kit.*.
RESERVED_IDS = {"kit"}


class Refused(Exception):
    """A name or option this tool will not use (exit code 1)."""


def read_cfg(path):
    """Reads 'key = value' lines (# starts a comment) into a dict of strings."""
    cfg = {}
    for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        if "=" not in line:
            raise Refused(f"{path}:{number}: expected 'key = value'")
        key, value = (part.strip() for part in line.split("=", 1))
        cfg[key] = value
    return cfg


def find_starters():
    """Every starter of the engine: {kind: (its folder, its starter.cfg as a dict)}."""
    found = {}
    for cfg_path in sorted(STARTERS.glob("*/starter.cfg")):
        cfg = read_cfg(cfg_path)
        missing = [k for k in STARTER_KEYS if not cfg.get(k)]
        if missing:
            raise Refused(f"{cfg_path}: missing {', '.join(missing)}")
        found[cfg["kind"]] = (cfg_path.parent, cfg)
    return found


def engine_version(root):
    """'0.28' from 'project(NeonKit VERSION 0.28 ...)' in the engine's CMakeLists.txt."""
    text = (root / "CMakeLists.txt").read_text(encoding="utf-8")
    m = re.search(r"project\s*\(\s*NeonKit\b[^)]*?\bVERSION\s+(\d+)\.(\d+)", text, re.S)
    if not m:
        raise Refused(f"{root}/CMakeLists.txt: no project(NeonKit VERSION x.y)")
    return f"{m.group(1)}.{m.group(2)}"


def font_characters():
    """The characters the vector font draws: each ['X'] = "..." entry of font.c, and the space."""
    text = FONT.read_text(encoding="utf-8")
    return set(re.findall(r"\['(.)'\]\s*=", text)) | {" "}


def default_id(name):
    """'My Game 2' -> 'my_game_2': the words, lower case, joined by _."""
    return "_".join(re.findall(r"[a-z0-9]+", name.lower()))


def work_out_names(args):
    """The new game's names, from the options and the defaults derived from --name."""
    name = " ".join(args.name.split())   # one space between words, none at the ends
    gid = args.id or default_id(name)
    return {
        "name": name.upper(),             # GAME_NAME: the logo, in the vector font
        "window": name,                   # GAME_WINDOW_NAME: the window's title
        "id": gid,
        "exe": args.exe or gid,
        "save_org": args.save_org or gid.replace("_", ""),
        "save_app": args.save_app or gid.replace("_", "-"),
    }


def check_names(new, starter_cfg):
    """A list of problems with the new names (empty when all is well)."""
    problems = []
    bad = sorted(set(new["name"]) - font_characters())
    if not new["name"].strip():
        problems.append("--name is empty")
    if bad:
        problems.append(f"--name: the title screen's font cannot draw {' '.join(repr(c) for c in bad)} "
                        "(it has A-Z, 0-9, spaces and - + . : !)")
    if not re.fullmatch(r"[a-z][a-z0-9_]*", new["id"]):
        problems.append(f"id '{new['id']}': lower-case letters, digits and _, starting with a letter "
                        "(give one with --id)")
    elif new["id"] in RESERVED_IDS:
        problems.append(f"id '{new['id']}' is the engine's own (its tests are named {new['id']}.*): choose another")
    if not re.fullmatch(r"[A-Za-z][A-Za-z0-9_-]*", new["exe"]):
        problems.append(f"exe '{new['exe']}': letters, digits, _ and -, starting with a letter")
    for key in ("save_org", "save_app"):
        if not re.fullmatch(r"[a-z0-9][a-z0-9._-]*", new[key]):
            problems.append(f"{key.replace('_', '-')} '{new[key]}': lower-case letters, digits, . _ and -")
    if (new["save_org"], new["save_app"]) == (starter_cfg["save_org"], starter_cfg["save_app"]):
        problems.append("the save folders are the starter's own: give the game its own --save-app")
    return problems


def token_pattern(tokens):
    """One regex that finds any of the tokens as a whole word, the longest first.

    'Whole word' here means not inside a longer run of letters and digits; an _
    may touch a token, so the id is found in test_<id> and in <id>_tick, as it
    should be. Trying the longest first means the exe (neon_<id>) wins over the
    id inside it."""
    alternatives = "|".join(re.escape(t) for t in sorted(tokens, key=len, reverse=True))
    # The second group: the closing quote and the spaces that line up a
    # comment after a value ("NAME"      /* ... */), kept lined up below.
    return re.compile(r"(?<![A-Za-z0-9])(" + alternatives + r")(?![A-Za-z0-9])(\"? {2,})?")


def renamer(starter_cfg, new, version):
    """A function text -> text that gives a starter's file the new game's names."""
    table = {starter_cfg[k]: new[k] for k in ("id", "exe", "name", "window", "save_app")}
    # The save folder's path, as a comment may write it out ("<org>/<app>").
    table[starter_cfg["save_org"] + "/" + starter_cfg["save_app"]] = new["save_org"] + "/" + new["save_app"]
    pattern = token_pattern(table)
    # The organisation is often shared by many games, so it is replaced only
    # where it is the save folder: GAME_SAVE_ORG's value.
    org = re.compile(r'(GAME_SAVE_ORG\s+")' + re.escape(starter_cfg["save_org"]) + r'"( {2,})?')
    needs = re.compile(r"(set\(\s*NEON_GAME_NEEDS_KIT\s+)[0-9.]+")

    def replace(m):
        old, new_text, pad = m.group(1), table[m.group(1)], m.group(2)
        if pad:   # the same column for what follows: as many fewer spaces as the name grew, at least one
            quote = pad[0] if pad[0] == '"' else ""
            pad = quote + " " * max(1, len(pad) - len(quote) + len(old) - len(new_text))
        return new_text + (pad or "")

    def rename(text):
        text = pattern.sub(replace, text)
        grow = len(new["save_org"]) - len(starter_cfg["save_org"])
        text = org.sub(lambda m: m.group(1) + new["save_org"] + '"'
                       + (" " * max(1, len(m.group(2)) - grow) if m.group(2) else ""), text)
        return needs.sub(lambda m: m.group(1) + version, text)
    return rename


def plan_starter(folder, rename):
    """The starter's files as {relative path in the new repository: (bytes, source path)}."""
    files = {}
    for src in sorted(folder.rglob("*")):
        rel = src.relative_to(folder)
        if not src.is_file() or rel.as_posix() == "starter.cfg" or "__pycache__" in rel.parts:
            continue
        data = src.read_bytes()
        try:
            data = rename(data.decode("utf-8")).encode("utf-8")
        except UnicodeDecodeError:
            pass   # a picture or other binary file: copied as it is
        files[pathlib.PurePosixPath(rename(rel.as_posix()))] = (data, src)
    return files


def plan_templates(values):
    """The repository's own files from tools/new_game/*.in, @PLACEHOLDERS@ filled."""
    files = {}
    for src in sorted(TEMPLATES.rglob("*.in")):
        rel = src.relative_to(TEMPLATES).as_posix()[:-len(".in")]
        if rel == "gitignore":
            rel = ".gitignore"   # kept without its dot in tools/, so it does not act on the engine
        text = re.sub(r"@([A-Z_]+)@", lambda m: values.get(m.group(1), m.group(0)), src.read_text(encoding="utf-8"))
        left = sorted(set(re.findall(r"@[A-Z_]+@", text)))
        if left:
            raise Refused(f"{src}: no value for {' '.join(left)} (a fault in the template)")
        files[pathlib.PurePosixPath(rel)] = (text.encode("utf-8"), None)
    return files


def kit_paths(dest, kit):
    """How the new CMakeLists.txt finds the engine, and how the documents name its folder."""
    beside = (dest.parent / "neon-kit").resolve()
    if kit is None or kit.resolve() == beside:
        return "${CMAKE_CURRENT_SOURCE_DIR}/../neon-kit", "../neon-kit"
    rel = os.path.relpath(kit.resolve(), dest)
    if rel.count("..") <= 3:   # near: kept relative, so the two folders can move together
        return "${CMAKE_CURRENT_SOURCE_DIR}/" + rel, rel
    return kit.resolve().as_posix(), kit.resolve().as_posix()


def template_values(new, kind, cfg, version, kit_cmake, kit_doc):
    """The values of the templates' @PLACEHOLDERS@."""
    examples = cfg["examples"].split()
    return {
        "NAME": new["window"],                 # the title as written ("My Game")
        "NAME_UPPER": new["name"],             # GAME_NAME ("MY GAME")
        "NAME_SPACED": " &nbsp; ".join(" ".join(word) for word in new["name"].split()),   # the README's title
        "PROJECT": "".join(w.capitalize() for w in new["id"].split("_") if w),        # CMake's project name
        "ID": new["id"],
        "EXE": new["exe"],
        "SAVE_ORG": new["save_org"],
        "SAVE_APP": new["save_app"],
        "KIND": kind,
        "SUMMARY": cfg["summary"],
        "KIT_VERSION": version,
        "DATE": datetime.date.today().isoformat(),
        "EXAMPLES": ", ".join("`" + kit_doc + "/" + e + "`" for e in examples),
        "KIT_PATH": kit_cmake,                 # NEON_KIT_DIR's default, a CMake expression
        "KIT_DIR": kit_doc,                    # the engine's folder as the documents name it
    }


SAVE_DEFINE = re.compile(r'#define\s+(GAME_SAVE_ORG|GAME_SAVE_APP)\s+"([^"]*)"')


def save_names_of(info_path):
    """(org, app) from a game's game/game_info.h, or None if it names no pair."""
    try:
        found = dict(SAVE_DEFINE.findall(info_path.read_text(encoding="utf-8", errors="replace")))
    except OSError:
        return None
    if "GAME_SAVE_ORG" not in found or "GAME_SAVE_APP" not in found:
        return None
    return found["GAME_SAVE_ORG"], found["GAME_SAVE_APP"]


def pref_folders(org, app):
    """Where SDL_GetPrefPath(org, app) puts a game's saves on this machine (what may exist).

    Linux and the BSDs: $XDG_DATA_HOME/<org>/<app>, else ~/.local/share/<org>/<app>;
    Windows: %APPDATA%\\<org>\\<app>; macOS: ~/Library/Application Support/<app>
    (SDL leaves the org out there). Each is only looked at, never made."""
    folders = []
    xdg = os.environ.get("XDG_DATA_HOME")
    folders.append(pathlib.Path(xdg) if xdg else pathlib.Path.home() / ".local" / "share")
    if os.environ.get("APPDATA"):
        folders.append(pathlib.Path(os.environ["APPDATA"]))
    found = [base / org / app for base in folders]
    if sys.platform == "darwin":
        found.append(pathlib.Path.home() / "Library" / "Application Support" / app)
    return found


def save_name_clashes(new, dest, kit):
    """Warnings for other games on this machine that use the new game's save names.

    Cheap on purpose: it reads the game/game_info.h of each folder beside the new
    one, beside the engine and inside it (its examples and starters), and looks
    whether the save folder exists already. A game elsewhere on the disk is not
    found; the warning is a help, not a guarantee."""
    pair = (new["save_org"], new["save_app"])
    places = {dest.parent, ROOT, ROOT.parent, ROOT / "starters"}
    if kit is not None:
        places |= {kit.resolve(), kit.resolve().parent}
    warnings = []
    seen = set()
    for place in sorted(places):
        for info in sorted(place.glob("*/game/game_info.h")):
            game = info.parent.parent.resolve()
            if game == dest or game in seen:
                continue
            seen.add(game)
            if save_names_of(info) == pair:
                warnings.append(f"{game} already saves in {pair[0]}/{pair[1]}: the two games would share "
                                "settings, scores and unlocks (give this one its own --save-org / --save-app)")
    for folder in pref_folders(*pair):
        if folder.is_dir():
            warnings.append(f"the save folder {folder} exists already: a game has saved there "
                            "(if it is not this one, give this one its own --save-org / --save-app)")
    return warnings


def write_all(dest, files):
    """Writes every planned file; "x" mode refuses to replace a file, even one made meanwhile."""
    for rel, (data, src) in sorted(files.items()):
        path = dest / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        with open(path, "xb") as out:
            out.write(data)
        if src is not None:
            os.chmod(path, src.stat().st_mode & 0o777)   # keeps a script runnable


def git_init(dest):
    """git init -b main, unless dest is already inside a git repository. Returns what was done."""
    try:
        inside = subprocess.run(["git", "-C", str(dest), "rev-parse", "--show-toplevel"],
                                capture_output=True, text=True, check=False)
    except FileNotFoundError:
        return "git was not found: no repository made (run git init -b main later)"
    if inside.returncode == 0:
        return f"already inside the git repository {inside.stdout.strip()}: no git init"
    subprocess.run(["git", "-C", str(dest), "init", "-q", "-b", "main"], check=True)
    return "git init -b main (nothing added or committed)"


def list_kinds():
    """--list: the kinds, their summaries and the examples to read next."""
    found = find_starters()
    if not found:
        print(f"no starters in {STARTERS}")
        return 1
    order = ["2d", "projected", "depth"]   # the guide's order; any other kind after them
    for kind in sorted(found, key=lambda k: (order.index(k) if k in order else len(order), k)):
        folder, cfg = found[kind]
        print(f"{kind:<10} {cfg['summary']}")
        print(f"{'':<10} starter: {folder.relative_to(ROOT)}/   examples: {', '.join(cfg['examples'].split())}")
    return 0


def next_steps(dest, new, kind, cfg, kit_doc, kit_flag, git_note):
    """Prints the commands and documents to start with, with this game's own names."""
    examples = " ".join(f"{kit_doc}/{e}" for e in cfg["examples"].split())
    print(f"""
Made {new['window']} ({new['id']}) from the {kind} starter in {dest}
{git_note}

Next steps:
  cd {dest}
  cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug{kit_flag}   # or: cmake --preset debug
  cmake --build build
  ./build/kit/{new['id']}/{new['exe']}                # Esc quits; a Debug build has ASan and UBSan
  ctest --test-dir build --output-on-failure
  cd build/kit/{new['id']} && NEON_SCENE=bot NEON_SNAP=/tmp/shot NEON_SNAP_AT=4,12 ./{new['exe']}   # the bot plays, two frames saved

Read next:
  CLAUDE.md, HANDOVER.md                      this repository's rules and where it stands
  {kit_doc}/docs/MAKING_A_GAME.md        the guide
  {kit_doc}/docs/guide/cookbook-{kind}.md   recipes for this kind of game
  {kit_doc}/docs/reference/              every engine header and its functions
  {examples}   the example games of this kind
Then write DESIGN.md and replace the starter's pieces: grep -rn "YOUR GAME:" game data tests""")


def make(args):
    """Everything but --list: plans, checks, writes. Returns the exit code."""
    found = find_starters()
    if not args.kind or not args.name:
        raise Refused("--kind and --name are needed (--list shows the kinds)")
    if args.kind not in found:
        raise Refused(f"no starter of kind '{args.kind}': there are {', '.join(found) or 'none'}")
    folder, cfg = found[args.kind]
    new = work_out_names(args)
    problems = check_names(new, cfg)
    if args.kit is not None and not (args.kit / "CMakeLists.txt").is_file():
        problems.append(f"--kit {args.kit}: no engine there (no CMakeLists.txt)")
    if problems:
        raise Refused("refused:\n  " + "\n  ".join(problems))
    dest = pathlib.Path(args.dir).resolve()
    if dest.exists() and not dest.is_dir():
        raise Refused(f"{dest} is a file, not a folder")
    version = engine_version(ROOT)
    kit_cmake, kit_doc = kit_paths(dest, args.kit)
    files = plan_starter(folder, renamer(cfg, new, version))
    files.update(plan_templates(template_values(new, args.kind, cfg, version, kit_cmake, kit_doc)))

    # The one check before anything is written: no planned file may exist.
    existing = [rel for rel in sorted(files) if os.path.lexists(dest / rel)]
    if existing:
        print(f"new_game.py: {len(existing)} of the files it would write already exist in {dest}; "
              "nothing was written:", file=sys.stderr)
        for rel in existing:
            print(f"  {rel}", file=sys.stderr)
        return 2

    warnings = []
    if dest == ROOT or ROOT in dest.parents:
        warnings.append("this folder is inside the engine's: a game is meant to be its own repository beside it")
    if args.kit is not None and engine_version(args.kit) != version:
        warnings.append(f"--kit is Neon Kit {engine_version(args.kit)}; the starter is from {version}")
    warnings += save_name_clashes(new, dest, args.kit)
    write_all(dest, files)
    git_note = "no git init (--no-git)" if args.no_git else git_init(dest)
    kit_flag = ""
    if args.kit is None and (dest.parent / "neon-kit").resolve() != ROOT:
        kit_flag = f" -DNEON_KIT_DIR={ROOT}"   # this engine is not beside the new folder
    next_steps(dest, new, args.kind, cfg, kit_doc, kit_flag, git_note)
    for w in warnings:
        print(f"warning: {w}")
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="Makes a new game repository from one of Neon Kit's starters.",
        epilog="The full usage is this file's opening comment (tools/new_game.py).")
    parser.add_argument("dir", nargs="?", default=".", help="the new repository's folder (default: the current one)")
    parser.add_argument("--list", action="store_true", help="list the kinds of starter and stop")
    parser.add_argument("--kind", help="2d, projected or depth (--list shows them)")
    parser.add_argument("--name", help='the game\'s title, e.g. "My Game"')
    parser.add_argument("--id", help="short id: a-z, 0-9, _ (default: from the name)")
    parser.add_argument("--exe", help="the program's name (default: the id)")
    parser.add_argument("--save-org", help="the saves' first folder (default: the id without _)")
    parser.add_argument("--save-app", help="the saves' second folder (default: the id with - for _)")
    parser.add_argument("--kit", type=pathlib.Path, help="the engine's folder, if not ../neon-kit beside DIR")
    parser.add_argument("--no-git", action="store_true", help="do not git init")
    args = parser.parse_args(argv)
    try:
        if args.list:
            return list_kinds()
        return make(args)
    except Refused as e:
        print(f"new_game.py: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
