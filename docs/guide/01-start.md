# Starting a game

Part of the guide to making a game on Neon Kit: [the contents](../MAKING_A_GAME.md). This chapter is for every kind of
game (2D, 3D projected, 3D depth): how a game and the engine are built together, what the engine gives and what a game
writes, and how a new game is made, by [`tools/new_game.py`](../../tools/new_game.py) from a starter. [ARCHITECTURE.md](../../ARCHITECTURE.md) is
the reference for the layout and the contract; this guide is the route through it. Read `CLAUDE.md` first for the
working rules. The picture of it all is in [the diagrams](../diagrams/README.md).

## How a game is built
There is no ready-made engine library to link against. **The engine is compiled together with each game**, because the
game supplies its lists (its actions, events, sounds, stats, numbers, names) as header files that the engine's own source
files `#include`:

- A game folder holds `game.cmake` (its id, its executable's name, its source files, its tests), `game/` (its code and
  its lists, such as `game/events.def` and `game/tuning_list.h`), `data/` (`tuning.cfg`, `achievements.txt`) and
  `tests/`.
- The engine's `CMakeLists.txt` builds, for each folder named in `NEON_GAMES`, a library `neon_core_<id>` from every
  engine source plus the game's sources, with the include path `src`, then the build folder's `<id>/lists`, then the
  game's folder. So `#include "game/events.def"` in an engine file finds the game's list. The four OPTIONAL lists
  (`game/sfx.def`, `music.def`, `actions.def`, `settings.def`) are found in `<id>/lists/game/` first: one-line wrappers
  CMake writes, each including the game's list if it has one and the engine's default in `src/defaults/game/` if not.
  Adding or removing one of them needs no fresh build folder: the next build configures again, rewrites the wrapper
  and compiles what included it (`kit.optional_lists` tests it).
- `data/tuning.cfg` is checked against `game/tuning_list.h` and baked into a generated header at build time, so a
  Release build plays exactly what the file says.
- Each game gets its own executable, its own run of the engine's tests built with its lists (19 tests a game), and
  everything it needs at run time in `<build>/<id>/`.
- A game in its own repository has a `CMakeLists.txt` of a few lines that sets `NEON_GAMES` to its own folder and calls
  `add_subdirectory(<the engine's folder> kit)`: its programs land in `build/kit/<id>/`. Inside this repository, a
  game folder is simply named in `-DNEON_GAMES=`.

The consequence: a game changes only its own folder, and moving to a newer engine is rebuilding against it
([engine work](09-engine-work.md)).

## What you get, and what you write
**The engine gives you** (in `src/`, never edited for one game's sake):
- a window, a GPU renderer with HDR bloom and a CRT filter, a vector font, neon lines, sprites, a particle pool;
- keyboard, gamepad and mouse input with rebinding, a game's own actions and axes, mouse-look;
- a sound mixer, a synth for effects, music with a loader thread;
- every screen round the game: title, launch (mode, difficulty, craft), pause, settings, accessibility, controls, achievements and
  stats, high-score tables with name entry, how to play, an attract-mode demo;
- save files, score tables, data-driven achievements, lifetime stats, a tuning file baked into the build, the run's rules
  (score, extra lives, combo: `systems/run.h`);
- 2D world building: land with gravity, hills, water and bridges (`physics/ground.h`), land generated as the game moves
  (`physics/landgen.h`), solid blocks to make objects from (`physics/blocks.h`), rooms of cells (`physics/tilemap.h`),
  generated maps and flow fields (`physics/mapgen.h`, `physics/flow.h`);
- a camera for worlds bigger than the screen (`render/camera.h`), pictures made of basic parts (`render/shape.h`), and a
  HUD placed by anchors (`ui/hud.h`);
- 3D drawn in perspective through the 2D batch (`render3d/`: cameras, meshes, the painter's sorting, clipping, lands,
  sky, a radar), and a lit, depth-buffered 3D pass (`render3d/depth3d.h`) with brushes, Quake's player movement, a
  walking map and the world kit (trees, rocks, crates, barrels, doors, pickups, walkers: `render3d/props3d.h`,
  `systems/doors3d.h` and its neighbours);
- headless tests, a snapshot tool to look at the running game, size limits and static analysis.

**You write** a game folder: the rules of play (the World), how it is drawn, its lists and its numbers.

**Vectors first.** The engine and its example games ship with vector shapes and simple animation only: no image files. Art is a
game's own business, added while the game is being built: every thing keeps its vector shape as the fallback, and a picture
replaces it once its file exists ("A picture for something (a sprite)" in [2D recipes](06-2d-recipes.md)). So a game is playable from its first day and never blocked on art.

**New functionality goes into the engine**, not into one game's folder, whenever another game could use it ([engine work](09-engine-work.md)). That is
what lets a game move to a newer engine and gain what was added since; [CHANGELOG.md](../../CHANGELOG.md) says what each version
changes for a game.

## Make the game
[`tools/new_game.py`](../../tools/new_game.py) makes a new game's repository from one of the three starters ([`starters/2d/`](../../starters/2d/),
[`starters/projected/`](../../starters/projected/), [`starters/depth/`](../../starters/depth/): the smallest whole game of each kind, every engine call named so it can be
looked up). [The contents](../MAKING_A_GAME.md#choose-your-kind) says which kind to choose.
```sh
tools/new_game.py --list                                   # the kinds, one line each
tools/new_game.py ../my-game --kind depth --name "My Game"  # a new repository beside the engine
```
Its options: `DIR` (default: the current folder, which may already exist; nothing is ever overwritten), `--kind 2d |
projected | depth`, `--name "My Game"`, and optionally `--id`, `--exe`, `--save-org`, `--save-app` (derived from the name
when left out), `--kit PATH` (where the engine is, for the new `CMakeLists.txt`) and `--no-git`. It writes the
starter's code with the new names in every place they mean the game, plus `CMakeLists.txt`, `CMakePresets.json`,
`.gitignore`, `CLAUDE.md`, `HANDOVER.md`, a README, `CHANGELOG.md`, `DESIGN.md`, `TECH_DEBT.md` and
`ENGINE_CANDIDATES.md`, and runs `git init` unless told not to. Then, in the new folder:
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/kit/<id>/<exe>
```
**The save names.** `--save-org` and `--save-app` are the two folders the game's settings, scores and unlocks go in
(`~/.local/share/<org>/<app>/`, written to `GAME_SAVE_ORG` and `GAME_SAVE_APP` in `game/game_info.h`). Left out, they
are the id without `_` and the id with `-` for `_` (`my_game`: `mygame/my-game`). Choose them before anyone plays:
changing them later hides the players' saves. The starter's own pair is refused, and the script warns (and still makes
the game) when another game on the machine already uses the pair it was given: a `game/game_info.h` with the same two
names in a folder beside the new one, beside the engine or in it, or a save folder of that name that exists already.
A game elsewhere on the disk is not found, so a name of the maker's own (`--save-org mystudio`) is the safer choice.
```sh
tools/new_game.py ../my-game --kind 2d --name "My Game" --save-org mystudio --save-app my-game
```

The places where a new game puts its own work are marked in the code by comments beginning `/* YOUR GAME:`. Search for
them first; the cookbook of the kind ([2D](cookbook-2d.md), [projected](cookbook-projected.md), [depth](cookbook-depth.md),
[every kind](cookbook-shared.md)) says which engine piece does each next thing, with real code to copy.

**Inside this repository.** A game can also live here while the engine grows with it: copy a starter or an example
folder by hand and follow "By hand" below.

## The example games
Five games live in this repository; each is small, fully commented and tested. They are the next thing to read after a
starter.

| Folder | Kind | Shows |
|---|---|---|
| `sample/` | **2D, fixed shooter**: a ship along the bottom, things coming down the screen | pools of shots and enemies, waves, lives, a combo, the whole contract in its smallest form |
| `arena/` | **2D, side view with gravity, scrolling**: a figure that walks, jumps and shoots through a world generated as he goes | a camera, generated land (hills, plateaus, pools, bridges), objects from blocks (crates, platforms) and shapes (trees), mouse aiming, a HUD placed by anchors, two enemy kinds, pickups; split into `world.c`, `world_enemies.c`, `world_objects.c` |
| `rooms/` | **2D, top-down**: hand-made rooms one screen big (CLASSIC), or a generated map of rooms and corridors several screens big (ENDLESS, DAILY) | `physics/tilemap.h`, `physics/mapgen.h`, a camera, enemies that find the way (`physics/flow.h`), the mouse (turn, click to walk, fire), chests as cells the game changes |
| `orbit/` | **3D projected, every way up**: a fighter with yaw, pitch and roll round a ring station | the rolling camera and near-plane clipping (flying through the station's dock), oriented meshes with back-face culling, quaternions, 3D collisions and swept shots, aim3d (leading shots, a target lock), the weapon rack and the mouse wheel, analog triggers, a spreading swarm on a torus, the inventory (cells), speech (the station's radio), HUD anchors, a radar, its own actions and settings, a 3D menu backdrop; split into `flight.c`, `station.c`, `foes.c`, `rocks.c`, `arms.c`, `loot.c`, `scene_draw.c`, `hud_draw.c`, `sky.c` |
| `halls/` | **3D depth, first person on foot**: brush rooms and a courtyard, a locked door and its key, walkers | the lit depth-buffered pass, brushes and traces, Quake's movement, mouse-look, a hitscan gun, and the world kit: props, doors and keys, pickups, explosive barrels, walkers on the walking map; split into `level.c`, `combat.c`, `scene_draw.c`, `world_draw.c`, `hud_draw.c` |

## By hand
Without the script (a game inside this repository, or a copy of an example rather than a starter):
1. Copy the starter or example folder and rename it (`cp -r starters/2d mygame`). It can live in this repository while
   the engine grows with it, or beside it in its own repository.
2. In `mygame/game.cmake` set `NEON_GAME_ID` (a short id: its build folder and test prefix), `NEON_GAME_EXE`, and rename the test in
   `NEON_GAME_TESTS` (and the file `tests/test_<name>.c`). `NEON_GAME_NEEDS_KIT` notes the engine version the game was made on (documentation; a newer one than the engine's is a warning).
3. In `mygame/game/game_info.h` set the names. **`GAME_SAVE_ORG` and `GAME_SAVE_APP` must be the game's own**: two games with the
   same names overwrite each other's saves.
4. Build it: `cmake -S . -B build -G Ninja -DNEON_GAMES="sample;mygame"`, then `cmake --build build`. It runs as
   `./build/<id>/<exe>`; its tests are `ctest --test-dir build -R <id>`.

Keep `sample` in `NEON_GAMES`: it is the engine's test bed, so a change that breaks the engine shows at once. A game in
its own repository needs the few-line `CMakeLists.txt` described in [rules and lists](03-rules-and-lists.md), "A game in
its own repository".
