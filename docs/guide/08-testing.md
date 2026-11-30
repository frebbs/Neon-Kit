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

**Is it the CPU or the GPU?** Each scene's report has a line for that:
```
BENCH |   cpu 8.04 ms a frame | swapchain wait avg 0.01 max 0.02 ms (0 % of the frame) | gpu still busy at 0 % of frames ready | bound by: the CPU
BENCH |   depth pass: vertices 106257 / 262144, dropped 0
```
`cpu` is what the CPU worked on (update + draw + submit, less its waits). `swapchain wait` is the CPU idle, waiting
for the GPU (or, with vsync on, the display) to free an image; "gpu still busy" counts frames the CPU had ready while
the GPU still drew an earlier one (a fence on every frame). A wait of a fifth of the frame or more is "the GPU" (or "the
display (vsync on)"), under a twentieth "the CPU", in between "both". SDL3's GPU API has no timestamp queries, so the
GPU's own time in milliseconds needs a second run with `NEON_BENCH_GPU=1` too: the CPU then waits for each frame's
fence right after submitting it, and the line reads `gpu ~2.91 ms avg, max 4.90 (submit to done; CPU and GPU
serialised)`, compared with `cpu` for the verdict. That run's fps is lower (the two no longer overlap): read the fps
from the first run. `depth pass` shows only for a scene drawn with the lit depth pass (`depth3_end` reports its
count, capacity and dropped vertices through `renderer_report_pass`); a pass of its own does the same to appear.
`culling` shows with a lit pass too: the mesh copies and ground blocks a frame, and how many went into the main pass and
the shadow maps (`render3d/depth3d_cull.h`, `renderer_report_cull`).

**Which pass takes the time?** `NEON_BENCH_PARTS=1` measures each scene whole and then once without each part, and adds
`where the time goes (gpu ms a frame): whole 2.90 | shadow maps 0.80 | meshes 0.41 | ground 0.60 | streamed 0.02 | 3D pass
2.10 | bloom 0.30 | culling saves 0.52`: each part's cost is the whole frame less the run without it. Run it with
`NEON_BENCH_GPU=1` for the GPU's own milliseconds (with no timestamp queries, this is how the GPU's time is split), and with
`NEON_BENCH_SECONDS` shorter, since each scene runs eight times. `NEON_BENCH_SKIP=shadow,bloom` (any of `shadow`,
`meshes`, `terrain`, `stream`, `cull`, `depth`, `bloom`) leaves parts out of a whole run by hand. The picture is then
not the game's: for measuring only.

**Memory: the GPU ledger, churn and leaks** (`render/gpu_ledger.h`, `core/heapcount.h`). Every GPU object the engine
makes (buffers, textures, transfer buffers, samplers, pipelines, shaders) goes through a wrapper (`gpu_create_buffer`,
`gpu_release_buffer`...) that writes it in a ledger with a short tag (`depth3.mesh`, `terrain.height`, `postfx.target`).
A game with a pass of its own makes its objects the same way, with tags of its own. Each scene's report ends with:
```
BENCH |   gpu memory: 140.1 MB in 12 buffers / 14 textures / 4 transfer (37.6 MB), peak 140.1 MB | gpu objects created a frame: avg 0.00 max 0 (0 frames) | heap allocations a frame: avg 0.00 max 0
```
`gpu memory` is what is alive (the bytes each object asked for). **Created a frame** must be 0 in a steady scene: a
GPU object made every frame (usually a transfer buffer for an upload) is churn. Send per-frame data through a buffer kept
for it, mapped with SDL's cycle flag: the renderer's and the depth pass's vertex buffers do, and `render/gpu_staging.h`
does it for uploads (`depth3_terrain_upload` of a rectangle a frame makes nothing). **Heap allocations a frame** counts
every `SDL_malloc`, `SDL_calloc` and `SDL_realloc` (SDL's own too: `SDL_qsort` allocates, so the engine sorts with
`core/sort.h`); it should be 0 as well. **At shutdown** anything still in the ledger is logged by tag
(`GPU LEAK | depth3.mesh  1 alive, 0.19 MB (1 buffer)`); a Debug build and every unattended run (`--check`, the benchmark,
a snapshot run) then exits with code 3, so a forgotten `depth3_mesh_release` cannot slip by. An overlay reads the same
numbers: `gpu_ledger_live_bytes()`, `gpu_ledger_totals(&t)` (live counts by kind), `gpu_ledger_format` for one line.

**Soak: does anything grow?** `NEON_BENCH=1 NEON_BENCH_SOAK=3 ./<exe>` (a Release build: ASan's quarantine grows a Debug
build's memory on purpose) plays the first game scene of the benchmark's list for three minutes and logs every 30 s
(`NEON_BENCH_SOAK_EVERY=10` changes it):
```
SOAK |   1:00 | gpu 140.1 MB in 45 objects, 0 made | rss 50.6 MB | heap 2774 blocks, 0.00 allocs a frame (max 0) | frame p50 0.31 p99 5.21 ms | vram 4.75 GB (all programs)
SOAK: STABLE | gpu +0.00 MB, +0 objects; rss +0.0 MB; heap +0 blocks; gpu objects made in 0 of 1203342 steady frames (0 objects)
```
`rss` is the process's resident memory, `heap` the SDL heap blocks alive, `vram` the card's use as the AMD or Intel
driver reports it (every program's: a cross-check). The verdict compares the first sample with the least of the last
third: **GROWING** names the number that grew (GPU over 1 MB or 8 objects, RSS over 32 MB, heap over 1000 blocks), and
a verdict of **CHURNING** means GPU objects were made in more than 1 % of the frames after the first sample; either ends
the program with exit code 4. Run a soak after any change to what is made or uploaded each frame.

## Done means
1. `cmake --build build` prints no warning (GCC; Clang too for anything non-trivial).
2. `ctest --test-dir build --output-on-failure` passes, for every game in `NEON_GAMES`.
3. `cmake --build build --target tidy` prints no warning. It reads the kit's tests too, and your game's `tests/*.c` when
   `game.cmake` has `set(NEON_GAME_TIDY_TESTS ON)` (a game made from a starter has it): a check the next lines rely on, usually a pointer they read through, is a `REQUIRE(cond)`,
   which counts the failure and leaves the test function, not a `CHECK`, which goes on (and would read through `NULL`).
   For a change to the engine itself: `tools/check_games.sh <build> <before>` passes, once, at the end, with `<before>` a
   run on the old code: the examples, the three starters (as they are and as generated games) and the canary, Neon
   Bulwark, with its replay fingerprints. It finds the canary beside the engine's main working tree, also when run from
   a linked git worktree elsewhere; `NEON_CHECK_GAMES="/path/a;/path/b"` gives the list instead.
4. The game ran under the sanitizers (a Debug build has them on) with the bot playing, and the frames were looked at;
   it quit with exit code 0 (no GPU object left alive). A change to what is made or uploaded every frame: a soak run
   says STABLE.
5. No `.c` file over 800 lines, no function over 80 (the `sizes` test).
6. Every file starts with a comment saying its job; comments explain ownership and lifetimes for a reader learning C.
7. The documents are up to date: this guide (its chapters in `docs/guide/`), `ARCHITECTURE.md` and `CHANGELOG.md` when the engine gains something, `TECH_DEBT.md`
   for a shortcut, `HANDOVER.md` for where the work stands; at a milestone, `README.md` with fresh pictures of the games and what
   is new.
