# Making a game on Neon Kit

A guide for a developer, or an AI coding agent, starting a new game on the engine. [ARCHITECTURE.md](../ARCHITECTURE.md) is the
reference for the layout and the contract; this page is the route through it. Read `CLAUDE.md` first for the working rules.

## 1. What you get, and what you write
**The engine gives you** (in `src/`, never edited for one game's sake):
- a window, a GPU renderer with HDR bloom and a CRT filter, a vector font, neon lines, sprites, a particle pool;
- keyboard and gamepad input with rebinding;
- a sound mixer, a synth for effects, music with a loader thread;
- every screen round the game: title, launch (mode, difficulty, craft), pause, settings, accessibility, controls, achievements and
  stats, high-score tables with name entry, how to play, an attract-mode demo;
- save files, score tables, data-driven achievements, lifetime stats, a tuning file baked into the build;
- movement helpers: ground with gravity (`physics/ground.h`) and rooms of cells (`physics/tilemap.h`);
- headless tests, a snapshot tool to look at the running game, size limits and static analysis.

**You write** a game folder: the rules of play, how it is drawn, its lists and its numbers.

**Vectors first.** The engine and its example games ship with vector shapes and simple animation only: no image files. Art is a
game's own business, added while the game is being built: every thing keeps its vector shape as the fallback, and a picture
replaces it once its file exists (recipe below). So a game is playable from its first day and never blocked on art.

**New functionality goes into the engine**, not into one game's folder, whenever another game could use it (section 9). That is
what lets a game move to a newer engine and gain what was added since; [CHANGELOG.md](../CHANGELOG.md) says what each version
changes for a game.

## 2. Pick the example nearest to your game
Three games live in this repository, one of each kind. Each is small, fully commented and tested.

| Folder | Kind | Shows |
|---|---|---|
| `sample/` | **Fixed shooter**: a ship along the bottom, things coming down the screen | pools of shots and enemies, waves, lives, a combo, the whole contract in its smallest form |
| `arena/` | **Side view with gravity**: a figure that walks, jumps and shoots eight ways on uneven land | `physics/ground.h` (land, gravity, slopes, jumps), two enemy kinds, pickups and timed weapons, a split into `world.c` + `world_enemies.c` |
| `rooms/` | **Top-down rooms**: a hero in a walled room seen from above | `physics/tilemap.h` (rooms as text, walls, sliding, line of sight), room layouts in turn, enemies that find their way round walls |

## 3. Start the game
1. Copy the nearest example folder and rename it (`cp -r rooms mygame`). It can live in this repository while the engine grows with
   it, or beside it in its own repository.
2. In `mygame/game.cmake` set `NEON_GAME_ID` (a short id: its build folder and test prefix), `NEON_GAME_EXE`, and rename the test in
   `NEON_GAME_TESTS` (and the file `tests/test_<name>.c`). `NEON_GAME_NEEDS_KIT` is the engine version the game was made on.
3. In `mygame/game/game_info.h` set the names. **`GAME_SAVE_ORG` and `GAME_SAVE_APP` must be the game's own**: two games with the
   same names overwrite each other's saves.
4. Build it: `cmake -S . -B build -G Ninja -DNEON_GAMES="sample;mygame"`, then `cmake --build build`. It runs as
   `./build/mygame/<exe>`; its tests are `ctest --test-dir build -R mygame`.

Keep `sample` in `NEON_GAMES`: it is the engine's test bed, so a change that breaks the engine shows at once.

## 4. The files of a game
```
mygame/
  game.cmake              id, executable name, source list, tests
  game/
    game_info.h           names and save folder                         (manifest)
    tuning_list.h         every tuned number: name, range, meaning      (manifest)
    events.def            the game's own events                         (manifest)
    stats.def             the game's own lifetime stats                 (manifest)
    sounds.def            which sound each of its events plays          (manifest)
    art.def               its images: one line each, all optional       (manifest)
    world.h / world.c     the play session: state and rules             (contract)
    world_draw.c          drawing the field and the HUD
    demo_bot.h / .c       the scripted player of the attract mode       (contract)
    ship.h / ship.c       the "craft" a player chooses between          (contract)
    mode.h / mode.c       the three modes, their texts, the Daily seed  (contract)
    difficulty.h / .c     the four difficulty levels                    (contract)
    backdrop.h / .c       what moves behind the menus                   (contract)
    howto_pages.c         the words of HOW TO PLAY                      (contract)
  data/tuning.cfg         the numbers' values
  data/achievements.txt   the achievements
  tests/test_<name>.c     its rules, run headless
  assets/                 sprites, backgrounds, music, sfx (optional: everything has a vector fallback)
```
"Contract" files must keep the types and functions the engine calls; `ARCHITECTURE.md` lists them, and the fields marked
`engine:` in each example's `world.h` are the ones the engine reads.

## 5. How a tick works
`world_update(world, input, dt)` is called 60 times a second with a fixed `dt`. It:
1. clears the event queue;
2. moves the player from `input` (`in->move_x`, `in->move_y`, `input_down(in, ACTION_FIRE)`, `input_pressed(in, ACTION_JUMP)`...).
   The actions and their default keys are the engine's (`input/input.h`): arrows or WASD move, **Left Ctrl fires, Space jumps**,
   Left Shift is DASH, E is USE; on a gamepad X fires and A jumps. Players rebind them on the controls screen;
3. moves shots, enemies, pickups; finds hits;
4. **emits events** for what happened (`EVT_SHOT_FIRED`, `EVT_PLAYER_HIT`, the game's own...);
5. changes phase when a wave is cleared or the last life is lost.

It never draws, plays a sound, reads a file or allocates memory. The App hands the events to the listeners: sounds,
achievements, stats, craft unlocks. `world_draw` only reads the world and draws it, interpolating between the last two ticks.

Rules that keep this working:
- **Deterministic:** the same seed and the same inputs must give the same game. All randomness comes from `w->rng`; effects use the
  particle system's own generator. Never use the clock or `rand()` in the rules.
- **No malloc in the loop:** every pool is a fixed array with `active` flags inside the `World`.
- **No number in the code that a designer would tune:** it goes in `tuning_list.h` and `tuning.cfg` and is read as `tune.name`.
  Shapes and colours are design and stay in code.

## 6. Recipes
**A tuned number.** Add `TF(name, min, max, "what it means")` (or `TI` for a whole number) to `game/tuning_list.h` and
`name = value` to `data/tuning.cfg`. The build stops if one is missing or out of range. Read it as `tune.name`. In a Debug build
F7 re-reads the file while playing.

**An event.** Add `GAME_EVENT(THING_HAPPENED, "thing_happened")` to `game/events.def`; emit it from the rules with the world's
`emit` helper. Its `value` is yours to define: say what it means in the comment.

**A sound for it.** Add `GAME_EVENT_SOUND(THING_HAPPENED, POP, 0.9f)` to `game/sounds.def`. The sounds available are in
`src/audio/sfx.h` (a game cannot add its own yet: TECH_DEBT TD-003).

**A lifetime stat.** Add `GAME_STAT(THINGS, "things", "THINGS DONE", STAT_ADD, THING_HAPPENED, 1)` to `game/stats.def`. It shows on
the stats page and is saved.

**An achievement.** Add a section to `data/achievements.txt` naming the event, a count and optional filters (the file's header lists
them). No code.

**An enemy kind.** Add it to the game's enemy enum, give it its numbers in the tuning list, move it in the enemies' update, draw it
in `world_draw.c`, and test it by placing one with the game's spawn function (see `arena/tests/test_arena.c`).

**Land with gravity.** Embed a `Ground` and give each thing a `Body`; build the land with `ground_flat` and `ground_raise`; call
`body_step` every tick with the game's `BodyMove` numbers. Set `body.vel.x` to walk and `body.vel.y` negative to jump
(`arena/game/world.c`).

**A room with walls.** Write the room as rows of text (`#` wall, `.` floor, letters for your own marks), build it with
`tilemap_from_text`, move things with `tilemap_move`, stop shots with `tilemap_path_blocked` (`rooms/game/world.c`).

**Did a fast shot hit something?** `segment_point_distance(shot.prev_pos, shot.pos, thing.pos) <= radius` (`core/math.h`).

**A picture for something (a sprite).**
1. Add `GAME_ART(WALKER, "assets/sprites/walker.png")` to `game/art.def`: the id is `ART_WALKER`.
2. Where the thing is drawn: `const Texture *tex = art_get(art, ART_WALKER);` If `tex` is not NULL draw it with
   `renderer_sprite(r, tex, pos, w, h, angle, tint)`; otherwise draw the vector shape, as before. Keep the vector shape: it is what
   shows when the file is missing or the player sets GRAPHICS to VECTOR.
3. Put the PNG at `mygame/assets/sprites/walker.png` and rebuild (the build copies the game's `assets/` folders beside the
   executable). At start-up the log says how many of the listed images were found.

The image should be drawn on pure black: `tools/process_sprite.py IN.png OUT.png --size 256` turns "neon on black" into a sprite
whose transparency is its brightness, trimmed and resized. Record how each image was made (tool, model, prompt, seed) in the game's
own documents. `arena/game/world_draw.c` shows all of this for its enemies and pickups.

**An animated sprite.** Make ONE image with the frames side by side, all the same size. Pick the frame with
`art_strip_frame(time, frames, fps, loop)` and draw it with `art_strip_draw` (the arena's flyer).

**Words on screen.** The vector font has only `A-Z 0-9 - + . : ! < > / %` and space. Each example's tests check its texts.

## 7. Test it, and look at it
- **Rules:** write tests like the examples': start a world, fill an `Input` by hand, call `world_update`, check the state and the
  events. Tests may set a `tune` value and must put it back with `tuning_reset(&tune)`.
- **A whole game:** let the demo bot play for ninety seconds of game time in a test, with the achievements and stats listening, and
  check that two worlds given the same inputs end the same (the "bot session" test in each example).
- **By eye, without touching the keyboard:** a Debug build opens straight into a scene and saves frames:
  `cd build/mygame && NEON_SCENE=bot NEON_SNAP=/tmp/shot NEON_SNAP_AT=2,10,30 ./<exe>` writes `/tmp/shot_<seconds>.raw` and quits
  (`core/snap.h` says how to turn them into PNGs). Scenes: `play`, `bot`, `launch`, `achievements`, `howto`, `scores`;
  `NEON_WAVE=5` jumps to a wave. A snapshot run reads no keyboard or gamepad and writes no player files.
- **Developer keys** in a Debug build: F1 lists them (speed, clear the wave, skip a wave, immortal, reload the tuning file).

## 8. Done means
1. `cmake --build build` prints no warning (GCC; Clang too for anything non-trivial).
2. `ctest --test-dir build --output-on-failure` passes, for every game in `NEON_GAMES`.
3. `cmake --build build --target tidy` prints no warning.
4. The game ran under the sanitizers (a Debug build has them on) with the bot playing, and the frames were looked at.
5. No `.c` file over 800 lines, no function over 80 (the `sizes` test).
6. Every file starts with a comment saying its job; comments explain ownership and lifetimes for a reader learning C.
7. The documents are up to date: this guide and `ARCHITECTURE.md` when the engine gains something, `TECH_DEBT.md` for a shortcut,
   `HANDOVER.md` for where the work stands.

## 9. When the engine needs something new
Functionality another game could use belongs in `src/`, not in one game's folder. Keep it free of any game's words; make it a pure
function of its arguments where it can be (the game passes its own numbers); give it a test in `tests/` that needs no game; add it
to `ARCHITECTURE.md` and to the recipes above.

**Do not break the games built on it.** Add beside what exists and make the new thing optional. If a change must alter what a game
supplies or what the engine calls: raise `VERSION` in `CMakeLists.txt`, write a "Must" entry in [CHANGELOG.md](../CHANGELOG.md)
saying exactly what a game has to change, and change the three example games in the same commit.

## 10. Moving a game to a newer engine
1. Read [CHANGELOG.md](../CHANGELOG.md) from the game's `NEON_GAME_NEEDS_KIT` up to the engine's version, and do each "Must".
2. Build; run the game's tests; let the bot play a snapshot run and look at the frames.
3. Set `NEON_GAME_NEEDS_KIT` to the new version. The "May" entries are what the game can now use.
