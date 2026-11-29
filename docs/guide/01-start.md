# Starting a game

Part of the guide to making a game on Neon Kit: [the contents](../MAKING_A_GAME.md). [ARCHITECTURE.md](../../ARCHITECTURE.md) is the reference for the layout and the contract; this guide is the route
through it. Read `CLAUDE.md` first for the working rules.

## What you get, and what you write
**The engine gives you** (in `src/`, never edited for one game's sake):
- a window, a GPU renderer with HDR bloom and a CRT filter, a vector font, neon lines, sprites, a particle pool;
- keyboard and gamepad input with rebinding;
- a sound mixer, a synth for effects, music with a loader thread;
- every screen round the game: title, launch (mode, difficulty, craft), pause, settings, accessibility, controls, achievements and
  stats, high-score tables with name entry, how to play, an attract-mode demo;
- save files, score tables, data-driven achievements, lifetime stats, a tuning file baked into the build;
- world building: land with gravity, hills, water and bridges (`physics/ground.h`), land generated as the game moves
  (`physics/landgen.h`), solid blocks to make objects from (`physics/blocks.h`), rooms of cells (`physics/tilemap.h`);
- a camera for worlds bigger than the screen (`render/camera.h`), pictures made of basic parts (`render/shape.h`), 3D views
  drawn in perspective (`render3d/`), the mouse,
  and a HUD placed by anchors (`ui/hud.h`);
- headless tests, a snapshot tool to look at the running game, size limits and static analysis.

**You write** a game folder: the rules of play, how it is drawn, its lists and its numbers.

**Vectors first.** The engine and its example games ship with vector shapes and simple animation only: no image files. Art is a
game's own business, added while the game is being built: every thing keeps its vector shape as the fallback, and a picture
replaces it once its file exists ("A picture for something (a sprite)" in [2D recipes](06-2d-recipes.md)). So a game is playable from its first day and never blocked on art.

**New functionality goes into the engine**, not into one game's folder, whenever another game could use it ([engine work](09-engine-work.md)). That is
what lets a game move to a newer engine and gain what was added since; [CHANGELOG.md](../../CHANGELOG.md) says what each version
changes for a game.

## Pick the example nearest to your game
Four games live in this repository, one of each kind. Each is small, fully commented and tested.

| Folder | Kind | Shows |
|---|---|---|
| `sample/` | **Fixed shooter**: a ship along the bottom, things coming down the screen | pools of shots and enemies, waves, lives, a combo, the whole contract in its smallest form |
| `arena/` | **Side view with gravity, scrolling**: a figure that walks, jumps and shoots through a world generated as he goes | a camera, generated land (hills, plateaus, pools, bridges), objects from blocks (crates, platforms) and shapes (trees), mouse aiming, a HUD placed by anchors, two enemy kinds, pickups; split into `world.c`, `world_enemies.c`, `world_objects.c` |
| `orbit/` | **3D, every way up**: a fighter with yaw, pitch and roll round a ring station | the rolling camera and near-plane clipping (flying through the station's dock), oriented meshes with back-face culling, quaternions, 3D collisions and swept shots, aim3d (leading shots, a target lock), the weapon rack and the mouse wheel, analog triggers, a spreading swarm on a torus, the inventory (cells), speech (the station's radio), HUD anchors, a radar, its own actions and settings, a 3D menu backdrop; split into `flight.c`, `station.c`, `foes.c`, `rocks.c`, `arms.c`, `loot.c`, `scene_draw.c`, `hud_draw.c`, `sky.c` |
| `rooms/` | **Top-down**: hand-made rooms one screen big (CLASSIC), or a generated map of rooms and corridors several screens big (ENDLESS, DAILY) | `physics/tilemap.h`, `physics/mapgen.h`, a camera, enemies that find the way (`physics/flow.h`), the mouse (turn, click to walk, fire), chests as cells the game changes |

## Start the game
1. Copy the nearest example folder and rename it (`cp -r rooms mygame`). It can live in this repository while the engine grows with
   it, or beside it in its own repository.
2. In `mygame/game.cmake` set `NEON_GAME_ID` (a short id: its build folder and test prefix), `NEON_GAME_EXE`, and rename the test in
   `NEON_GAME_TESTS` (and the file `tests/test_<name>.c`). `NEON_GAME_NEEDS_KIT` is the engine version the game was made on.
3. In `mygame/game/game_info.h` set the names. **`GAME_SAVE_ORG` and `GAME_SAVE_APP` must be the game's own**: two games with the
   same names overwrite each other's saves.
4. Build it: `cmake -S . -B build -G Ninja -DNEON_GAMES="sample;mygame"`, then `cmake --build build`. It runs as
   `./build/mygame/<exe>`; its tests are `ctest --test-dir build -R mygame`.

Keep `sample` in `NEON_GAMES`: it is the engine's test bed, so a change that breaks the engine shows at once.
