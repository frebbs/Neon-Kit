# When the engine needs something new, and moving to a newer engine

Part of the guide to making a game on Neon Kit: [the contents](../MAKING_A_GAME.md). For every kind of game: what to do when a game needs something the
engine does not have (it goes into the engine, for every game), and how a game moves to a newer engine.

## When the engine needs something new
Functionality another game could use belongs in `src/`, not in one game's folder. Keep it free of any game's words; make it a pure
function of its arguments where it can be (the game passes its own numbers); give it a test in `tests/` that needs no game; add it
to `ARCHITECTURE.md` and to the recipes in this guide (a chapter of [the contents](../MAKING_A_GAME.md)).

**Do not break the games built on it.** Add beside what exists and make the new thing optional. If a change must alter what a game
supplies or what the engine calls: raise `VERSION` in `CMakeLists.txt`, write a "Must" entry in [CHANGELOG.md](../../CHANGELOG.md)
saying exactly what a game has to change, and change the example games in the same commit.

## Moving a game to a newer engine
1. Read [CHANGELOG.md](../../CHANGELOG.md) from the game's `NEON_GAME_NEEDS_KIT` up to the engine's version, and do each "Must".
2. Build; run the game's tests; let the bot play a snapshot run and look at the frames.
3. Set `NEON_GAME_NEEDS_KIT` to the new version. The "May" entries are what the game can now use.
