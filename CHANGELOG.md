# Changelog: what each engine version changes for a game

For a game built on Neon Kit. The engine's version is `VERSION` in `CMakeLists.txt`; a game names the oldest version it builds
with as `NEON_GAME_NEEDS_KIT` in its `game.cmake`, and the build stops with a clear message on an older engine.

**The promise:** a game that builds on one version keeps building on the next wherever that is possible. New things are added
beside the old ones and are optional. When a change cannot avoid breaking a game, the version goes up, the entry below says
exactly what the game has to change, and the three example games in this repository are changed in the same commit, so there
is always a working example of the new way. (The two games written before the engine are a separate matter: their port log is
in `TECH_DEBT.md`.)

Newest first. "Must" = the game does not build or behaves differently until it is done. "May" = new and optional.

## 0.2 (2026-11-28)
**Must**
- **Images are listed, not coded.** Delete the game's `game/art.h` and `game/art.c`; add `game/art.def` with one
  `GAME_ART(ID, "assets/...png")` line for each image; include `"render/art.h"` where `"game/art.h"` was; take `game/art.c` out of
  `game.cmake`. The ids keep their names (`ART_<ID>`), and `art_get` / `art_dot` are unchanged. The ten achievement icons and the
  dot are the engine's now (optional files `assets/sprites/icon_<name>.png`).
- **`game.cmake` sets `NEON_GAME_ID`** (a short id: the game's folder in the build tree and the prefix of its test names). The
  game's executable, data and assets are in `<build>/<id>/`.
- **The engine builds every folder in `NEON_GAMES`** (it was one folder, `NEON_GAME_DIR`).
- **Default keys:** Left Ctrl fires (it was Space), Space is the new JUMP action; gamepad: X fires, A jumps. A game's HOW TO PLAY
  text must say so. Players' saved bindings are kept.

**May**
- `NEON_GAME_NEEDS_KIT` in `game.cmake`: the oldest engine the game builds with.
- `physics/ground.h`: land as a height map, bodies with gravity, slopes, jumps.
- `physics/tilemap.h`: rooms of cells written as text, walls, sliding, line of sight.
- `core/math.h`: `segment_point_distance` (did a fast shot pass through that?).
- `render/art.h`: `art_strip_frame` and `art_strip_draw` for an animated image (frames side by side); `art_path`.
- `ACTION_JUMP` (`input_pressed(in, ACTION_JUMP)`); in menus it confirms, like FIRE.
- A snapshot run (`NEON_SNAP`) reads no keyboard or gamepad and writes no player files.

## 0.1 (2026-11-28)
The first version a game could be built on: the engine in `src/`, a game in its own folder with `game.cmake`, `game/`, `data/`,
`tests/`; the manifest `game_info.h`, `tuning_list.h`, `events.def`, `stats.def`, `sounds.def`; the contract in `ARCHITECTURE.md`.
