# When the engine needs something new, and moving to a newer engine

Part of the guide to making a game on Neon Kit: [the contents](../MAKING_A_GAME.md). For every kind of game: what to do when a game needs something the
engine does not have (it goes into the engine, for every game), and how a game moves to a newer engine.

## When the engine needs something new
Functionality another game could use belongs in `src/`, not in one game's folder. Keep it free of any game's words; make it a pure
function of its arguments where it can be (the game passes its own numbers); give it a test in `tests/` that needs no game; add it
to `ARCHITECTURE.md` and to the recipes in this guide (a chapter of [the contents](../MAKING_A_GAME.md)).

**Put each new file in one part.** Name it in one of the `NEON_KIT_PART_` lists in `CMakeLists.txt` (core, 2d, 3d or fps:
ARCHITECTURE.md, "Parts"); it may include only the headers of the parts its own needs, and `kit.parts`
(`tools/check_parts.py`) fails otherwise. When it does, move the code, not the rule: a function both sides need goes
down into core (as the sky's star hash went to `core/hash.h`), or a header-only file that needs nothing above core is
listed in core where it lies (as `render3d/math3d.h` is, for `physics/wrap.h`). The part is the list's, not the folder's,
so no include changes and no game notices.

**The contract may change; keep no shim.** When what a game supplies or what the engine calls should change, change it and
delete the old way (no old function names, no flags that keep old behaviour). In the same branch: a "Must" entry in
[CHANGELOG.md](../../CHANGELOG.md) saying exactly what a game has to change, one line in TECH_DEBT.md's migration notes,
and the examples, the three starters and the canary (Neon Bulwark) changed to match. Other games catch up when they are
next worked on.

## Moving a game to a newer engine
1. Read [CHANGELOG.md](../../CHANGELOG.md) from the game's `NEON_GAME_NEEDS_KIT` up to the engine's version, and do each "Must".
2. Build; run the game's tests; let the bot play a snapshot run and look at the frames.
3. Set `NEON_GAME_NEEDS_KIT` to the new version (a note of the engine it was last built with). The "May" entries are what
   the game can now use.
