# Testing, looking and measuring

Part of the guide to making a game on Neon Kit: [the contents](../MAKING_A_GAME.md). For every kind of game: how to test the rules headless, look at the
running game with snapshot runs, test what the drawing code draws, and measure it; and what "done" means for a change.

## Test it, and look at it
- **Rules:** write tests like the examples': start a world, fill an `Input` by hand, call `world_update`, check the state and the
  events. Tests may set a `tune` value and must put it back with `tuning_reset(&tune)`.
- **A whole game:** let the demo bot play for ninety seconds of game time in a test, with the achievements and stats listening, and
  check that two worlds given the same inputs end the same (the "bot session" test in each example).
- **By eye, without touching the keyboard:** a Debug build opens straight into a scene and saves frames:
  `cd build/mygame && NEON_SCENE=bot NEON_SNAP=/tmp/shot NEON_SNAP_AT=2,10,30 ./<exe>` writes `/tmp/shot_<seconds>.raw` and quits
  (`core/snap.h` says how to turn them into PNGs). Scenes: `play`, `bot`, `launch`, `achievements`, `howto`, `scores`;
  `NEON_WAVE=5` jumps to a wave. A snapshot run reads no keyboard or gamepad and writes no player files, and never pauses when its window has no focus
  (engine 0.28: before, `NEON_SCENE=play` showed only the pause menu).
  `NEON_SNAP_REC=start,seconds` records every frame instead (30 a second of game time, into one `.raw` file;
  `NEON_SNAP_FPS=25` another rate, 1 to 120), and
  `NEON_VECTORS=1`, `NEON_CRT=1`, `NEON_COLOUR_AID=1` show the scene with that picture option whatever the saved settings
  say. A game adds scenes of its own with the `GAME_DEV_SCENE` hook (Neon Bulwark: `NEON_CAPTURE=helix` and nine more,
  the scenes of its README, in `game/dev.c`); it is called only when `NEON_SCENE` is set, unless `game/game_info.h` also
  defines `GAME_DEV_SCENE_ALWAYS`. A game whose best moment comes late defines `GAME_SNAP_READY(world)`: the run's
  times count from the first frame it returns true ([releases](10-releases.md), "Waiting for the moment"). A Release build configured with `-DNEON_MEDIA=ON` keeps the scenes and
  the recorder too (faster, no sanitizers; never for a build that is handed out). For the README's pictures and clips,
  list the shots in a file and let `tools/capture_media.py` make them all ([releases](10-releases.md), "The README and its media").
- **Developer keys** in a Debug build: F1 lists them (speed, clear the wave, skip a wave, immortal, reload the tuning file).

**Testing what your drawing code draws.**
1. In the test, make a `static Renderer r;` and a `static Vertex buffer[N];`, then call
   `renderer_begin_collect(&r, buffer, SDL_arraysize(buffer));`. There is nothing to shut down.
2. If the code draws pictures, pass `renderer_test_texture(index, w, h)`; different indices are different textures.
   Never give one to a real renderer.
3. Call the drawing function, then check: `renderer_stats(&r)` for vertices, runs and dropped (dropped must be 0, or
   `N` is too small); `renderer_collected(&r, &count)` for the vertices themselves; `renderer_vertex_bounds` for where
   on the screen; `renderer_run_vertices` and `renderer_run_uses(&r, run, &tex)` for which picture, with `NULL` for
   flat shapes.
4. To test several things, call `renderer_begin_collect` again, or `renderer_begin_frame(&r)`, which empties the
   batch. The engine's own example is `tests/test_render3d.c`.

**Measure the game** (`core/bench.h`). `NEON_BENCH=1 ./<exe>` (best with a Release build) runs a list of scenes
fullscreen with vsync off and logs what a frame costs in each: frame time with percentiles, update, draw, submit, peak
vertices and draw runs. With no list of its own a game gets its title, its demo and the demo with each picture option.
For its own heaviest moments, name two functions in `game/game_info.h`: `GAME_BENCH_SCENES` returns a table of
`BenchScene` (a name; the title, or a mode, a difficulty and a wave to skip to; glow off, CRT, vectors, 1080p), and
`GAME_BENCH_FRAME(world, scene, seconds)` is called every frame to keep a scene heavy (Neon Bulwark holds its bosses in
their last phase and fills the particle pool: `game/dev.c`). `NEON_BENCH_SECONDS=2` shortens it;
`NEON_BENCH_WINDOW=1` keeps it in a window. Like a snapshot run it reads no input and saves nothing.

## Done means
1. `cmake --build build` prints no warning (GCC; Clang too for anything non-trivial).
2. `ctest --test-dir build --output-on-failure` passes, for every game in `NEON_GAMES`.
3. `cmake --build build --target tidy` prints no warning. It reads the kit's tests too, and your game's `tests/*.c` when
   `game.cmake` has `set(NEON_GAME_TIDY_TESTS ON)` (a game made from a starter has it): a check the next lines rely on, usually a pointer they read through, is a `REQUIRE(cond)`,
   which counts the failure and leaves the test function, not a `CHECK`, which goes on (and would read through `NULL`).
   For a change to the engine itself: `tools/check_games.sh <build> <before>` passes, with `<before>` a run on the old code
   (every game on the engine builds, passes its tests and plays the same replay fingerprints). It finds the games in
   their own repositories beside the engine's main working tree, also when run from a linked git worktree elsewhere;
   `NEON_CHECK_GAMES="/path/a;/path/b"` gives the list instead.
4. The game ran under the sanitizers (a Debug build has them on) with the bot playing, and the frames were looked at.
5. No `.c` file over 800 lines, no function over 80 (the `sizes` test).
6. Every file starts with a comment saying its job; comments explain ownership and lifetimes for a reader learning C.
7. The documents are up to date: this guide (its chapters in `docs/guide/`), `ARCHITECTURE.md` and `CHANGELOG.md` when the engine gains something, `TECH_DEBT.md`
   for a shortcut, `HANDOVER.md` for where the work stands; at a milestone, `README.md` with fresh pictures of the games and what
   is new.
