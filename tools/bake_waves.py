#!/usr/bin/env python3
"""tools/bake_waves.py: data/groves/classic.txt -> <build>/generated/classic_waves.h (M10)

The build runs this (CMakeLists.txt) whenever the wave file changes. It
checks every line (the format is described at the top of src/game/waves.h
and of the file itself) and writes the waves as C, so the Classic waves are
compiled into every build. Anything wrong stops the build with a message
naming the file and the line, so a typo can't slip into a release.

The game has a parser for the same format (src/game/waves.c: a Debug build
re-reads the file with F7). The limits are read here from the C headers, so
they exist once; the WORDS (creature and guardian names, type letters) are
in both, and tests/test_modes.c fails if the two ever read the real file
differently.

Usage: bake_waves.py <classic.txt> <tuning.cfg> <src/game folder> <output .h>
"""
import pathlib
import re
import sys

CREATURES = ["moth", "sower", "wisp", "weaver"]                      # CreatureKind order
GUARDIANS = ["wyrm", "matriarch", "lantern", "tanglewood", "heart"]  # GuardianKind order
TYPES = {"": 0, "a": 1, "p": 2, "r": 3}                              # CoilType: plain, Armoured, Phase, Root
SIDES = {"L": 1, "R": -1, "?": 0}
COIL = re.compile(r"^(\d{1,4})([a-z]?)([LR?]?)(?:@(.*))?$")
AUTO = -1


class Bad(Exception):
    """A mistake in the file: the message is shown with the line number."""


def enum_value(text, name):
    m = re.search(rf"\b{name}\s*=\s*(-?\d+)", text)
    if not m:
        sys.exit(f"bake_waves.py: can't find {name} in the C headers")
    return int(m.group(1))


def number(text, what, lo, hi):
    try:
        value = float(text)
    except ValueError:
        value = None
    if value is None or value != value or not lo <= value <= hi:
        raise Bad(f"{what}: '{text}' is not a number of {lo:g} .. {hi:g}")
    return value


def parse_coil(token, limits):
    m = COIL.match(token)
    if not m:
        raise Bad(f"Coil '{token}': written LENGTH [a|p|r] SIDE [@SECONDS], e.g. 10L or 6aR@3.5")
    length, letter, side, delay = int(m.group(1)), m.group(2), m.group(3), m.group(4)
    if not 1 <= length <= limits["WAVE_LENGTH_MAX"]:
        raise Bad(f"Coil '{token}': length {length} is outside 1 .. {limits['WAVE_LENGTH_MAX']}")
    if letter not in TYPES:
        raise Bad(f"Coil '{token}': unknown type '{letter}' (a = Armoured, p = Phase, r = Root)")
    if side == "":
        raise Bad(f"Coil '{token}': needs a side after its length: L, R or ?")
    seconds = AUTO if delay is None else number(delay, f"Coil '{token}'", 0, 300)
    return (seconds, length, SIDES[side], TYPES[letter])


def parse_fields(words, wave, guardian_line, limits):
    for word in words:
        if "=" not in word:
            raise Bad(f"'{word}': expected key=value")
        key, value = word.split("=", 1)
        if key == "palette":
            if not value.isdigit() or int(value) >= limits["PALETTE_COUNT"]:
                raise Bad(f"palette={value} is not a palette of 0 .. {limits['PALETTE_COUNT'] - 1}")
            wave["palette"] = int(value)
        elif guardian_line:
            raise Bad(f"a guardian line only takes palette=, not '{key}='")
        elif key == "coils":
            if wave["coils"]:
                raise Bad("coils= is given twice")
            if "" in value.split(","):
                raise Bad("coils= has an empty entry (a doubled or trailing comma)")   # the game's own parser refuses it too
            wave["coils"] = [parse_coil(t, limits) for t in value.split(",")]
            if not wave["coils"]:
                raise Bad("coils= lists no Coil")
            if len(wave["coils"]) > limits["WAVE_SPAWN_MAX"]:
                raise Bad(f"more than {limits['WAVE_SPAWN_MAX']} Coils in one wave")
        elif key == "creatures":
            wave["creatures"] = [0.0] * len(CREATURES)
            items = [] if value == "none" else value.split(",")
            if value != "none" and not items:
                raise Bad("creatures= lists nothing (write creatures=none)")
            for item in items:
                name, colon, rate = item.partition(":")
                if colon and not rate:
                    raise Bad(f"creature '{name}' has a rate separator but no rate")
                if name not in CREATURES:
                    raise Bad(f"unknown creature '{name}' (moth, sower, wisp, weaver or none)")
                wave["creatures"][CREATURES.index(name)] = number(rate, f"creature '{name}'", 0, 4) if rate else 1.0
        elif key == "speed":
            wave["speed"] = number(value, "speed", 0.25, 3)
        else:
            raise Bad(f"unknown field '{key}=' (coils, speed, creatures, palette)")


def parse(text, groves, per_grove, limits):
    """Returns the list of waves; raises Bad (with .line set) on the first mistake."""
    waves, grove, in_grove, closed, n = [], 0, 0, False, 0
    try:
        for n, raw in enumerate(text.splitlines(), 1):
            words = raw.split("#", 1)[0].split()
            if not words:
                continue
            if words[0] == "grove":
                if grove > 0 and not closed:
                    raise Bad(f"grove '{groves[grove - 1]}' has no guardian line yet")
                if grove >= len(groves):
                    raise Bad(f"more than {len(groves)} groves")
                if len(words) != 2 or words[1] != groves[grove]:
                    raise Bad(f"grove {grove + 1} must be '{groves[grove]}' (the groves come in the game's order)")
                grove, in_grove, closed = grove + 1, 0, False
                continue
            guardian = words[0] == "guardian"
            if not guardian and words[0] != "wave":
                raise Bad(f"'{words[0]}': a line starts with grove, wave or guardian")
            if grove == 0:
                raise Bad(f"a '{words[0]}' line before the first 'grove' line")
            if closed:
                raise Bad(f"'{words[0]}' after the grove's guardian: the guardian is a grove's last line")
            if len(waves) >= limits["WAVES_MAX"]:
                raise Bad(f"more than {limits['WAVES_MAX']} waves")
            wave = {"coils": [], "speed": 1.0, "creatures": [float(AUTO)] * len(CREATURES), "palette": AUTO, "guardian": AUTO}
            rest = words[1:]
            if guardian:
                if not rest or rest[0] not in GUARDIANS:
                    raise Bad(f"unknown guardian '{rest[0] if rest else ''}' (wyrm, matriarch, lantern, tanglewood, heart)")
                if in_grove != per_grove - 1:
                    raise Bad(f"grove '{groves[grove - 1]}' has {in_grove} waves before its guardian; "
                              f"wyrm_every = {per_grove} needs {per_grove - 1}")
                wave["guardian"] = GUARDIANS.index(rest[0])
                rest, closed = rest[1:], True
            parse_fields(rest, wave, guardian, limits)
            if not guardian and not wave["coils"]:
                raise Bad("a wave needs coils=")
            waves.append(wave)
            in_grove += 1
        n += 1
        if grove < len(groves):
            raise Bad(f"the file ends after {grove} of the {len(groves)} groves")
        if not closed:
            raise Bad(f"grove '{groves[grove - 1]}' has no guardian line")
    except Bad as bad:
        bad.line = n
        raise
    return waves


def c_float(value):
    text = repr(float(value))
    return text + "f"


def main():
    cfg_waves, cfg_tuning, game_dir, out_path = map(pathlib.Path, sys.argv[1:5])
    headers = (game_dir / "waves.h").read_text(encoding="utf-8") + (game_dir / "layout.h").read_text(encoding="utf-8")
    limits = {name: enum_value(headers, name) for name in ("WAVE_SPAWN_MAX", "WAVES_MAX", "WAVE_LENGTH_MAX", "PALETTE_COUNT")}
    # The groves' file stems, in order, from the table in grove.c: { "EMBER HOLLOW", "ember_hollow", ...
    groves = re.findall(r'^\s*\{\s*"[A-Z ]+",\s*"(\w+)"', (game_dir / "grove.c").read_text(encoding="utf-8"), re.M)
    m = re.search(r"^\s*wyrm_every\s*=\s*(\d+)", cfg_tuning.read_text(encoding="utf-8"), re.M)
    if not groves or not m:
        sys.exit("bake_waves.py: can't find the groves (grove.c) or wyrm_every (tuning.cfg)")
    try:
        waves = parse(cfg_waves.read_text(encoding="utf-8"), groves, max(int(m.group(1)), 1), limits)
    except Bad as bad:
        print(f"{cfg_waves}:{bad.line}: {bad}", file=sys.stderr)
        return 1
    rows = []
    for w in waves:
        coils = ", ".join(f"{{ {c_float(d)}, {length}, {side}, {kind} }}" for d, length, side, kind in w["coils"])
        coil_field = f".coils = {{ {coils} }}, " if coils else ""   # (C has no empty braces: a guardian line leaves the field out)
        rows.append(f"    {{ .coil_count = {len(w['coils'])}, {coil_field}.speed = {c_float(w['speed'])}, "
                    f".creatures = {{ {', '.join(c_float(r) for r in w['creatures'])} }}, "
                    f".palette = {w['palette']}, .guardian = {w['guardian']} }},")
    lines = ["/* GENERATED by tools/bake_waves.py from data/groves/classic.txt: don't edit, edit that file. */",
             f"#define CLASSIC_WAVES_COUNT {len(waves)}",
             "#define CLASSIC_WAVES_ROWS \\"]
    lines += [row + " \\" for row in rows]
    lines.append("    /* (end) */")
    text = "\n".join(lines) + "\n"
    out_path.parent.mkdir(parents=True, exist_ok=True)
    if not out_path.exists() or out_path.read_text(encoding="utf-8") != text:
        out_path.write_text(text, encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
