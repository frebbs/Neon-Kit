# Neon Kit for developers

Everything for building, testing and working on the engine. The engine's front page is [README.md](README.md); making
a game on it is [docs/MAKING_A_GAME.md](docs/MAKING_A_GAME.md).

## ▸ Build from source

Needs Linux, CMake 3.25+, Ninja, a C17 compiler (GCC or Clang), SDL3, Python 3, and `glslc` (shaderc) or
`glslangValidator`.
```sh
git clone https://github.com/frebbs/Neon-Kit.git neon-kit
cd neon-kit
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/orbit/neon_orbit                       # also ./build/halls/neon_halls, ./build/arena/neon_arena, ./build/rooms/neon_rooms, ./build/sample/neon_sample
                                               # and the starters: ./build/starter_2d/neon_starter_2d, ./build/starter_projected/..., ./build/starter_depth/...
ctest --test-dir build --output-on-failure     # the engine's tests and every example's
```
Each example's program lands in `build/<folder>/` (a starter's in `build/starter_<kind>/`). A Debug build
(`-DCMAKE_BUILD_TYPE=Debug`) has ASan and UBSan (`-DNEON_SANITIZE=OFF` turns them off), the debug scenes and the
snapshot recorder; CLion opens the folder as it is (`CMakePresets.json`). A game in its own repository builds the
engine from a folder beside it (`../neon-kit`, or `-DNEON_KIT_DIR=`); `NEON_GAMES` builds several games in one
folder (absolute paths).

## ▸ The repository

| Folder | What it holds |
|---|---|
| `src/` | The engine, in layers (`core`, `render`, `render3d`, `physics`, `input`, `audio`, `ui`, `systems`, `states`) and four parts a game takes (core, 2d, 3d, fps): [ARCHITECTURE.md](ARCHITECTURE.md) |
| `starters/` | The smallest whole game of each kind (2d, projected, depth): what `tools/new_game.py` copies |
| `sample/`, `arena/`, `rooms/`, `orbit/`, `halls/` | The example games |
| `tests/` | The engine's tests, built and run once per game |
| `tools/` | `new_game.py`, `check_games.sh` (the gate), `capture_media.py` (README media), `release/`, the size, docs, parts and words checks, tuning and asset tools |
| `docs/` | The guide (`MAKING_A_GAME.md`, `guide/`), the reference (`reference/`, made from the headers), diagrams, media |

## ▸ Tests, checks and the gate

```sh
ctest --test-dir build --output-on-failure      # the engine's tests with every game in the build
cmake --build build --target tidy               # clang-tidy, must print no warnings
tools/check_games.sh <build> [<before>]         # the gate, once at the end of an engine change
```
**The gate** (decided 2026-11-30): the engine's tests and the examples; the three starters, as they are and as games
generated from them by `tools/new_game.py` (the starters are the compatibility surface, and keep 2D and 3D kept up
alike); and the canary, Neon Bulwark (`../8bitGame`), with its replay fingerprints compared against `<before>`. About
40 seconds on 12 threads (`NEON_CHECK_JOBS`, 12 unless set). Every other game on the engine is a sample, allowed to lag.

A change is **done** when it builds with zero warnings (GCC, and Clang for anything non-trivial), the tests pass,
clang-tidy is clean, it runs under the sanitizers with a bot playing and the frames were looked at, and the docs are
updated. Size limits are enforced by a test: a source file at most 800 lines, a test file 1200, a function 80. The
contract with games may change; no compatibility shim is kept, and [TECH_DEBT.md](TECH_DEBT.md)'s migration notes say
what an older game does.

## ▸ Looking at a game without playing it

| Variable | What it does |
|---|---|
| `NEON_SCENE=play\|bot\|launch\|achievements\|howto\|scores` | Opens straight on a scene (Debug builds, or `-DNEON_MEDIA=ON`) |
| `NEON_SNAP=<path> NEON_SNAP_AT=<s,s>` | Saves raw frames at those seconds of game time (BGRA 1920 x 1080) |
| `--check`, `--version` | Tests the computer without playing (exit code 0: it runs); prints the versions |
| a game's own `NEON_<GAME>_...` | Its views and settings (`NEON_HALLS_VIEW`, `NEON_ORBIT_VIEW`, `NEON_HALLS_LIGHTS=n`...): each example's README |

Wayland gives no way to inject keys: scenes and snapshots are how frames are looked at.

## ▸ Measuring

| Tool | What it says |
|---|---|
| F12 (or `NEON_PERF=1`) | The performance overlay: fps, average, p99 and worst frame, CPU, swapchain and pacer waits, the depth pass's vertices, instances and lights, GPU memory; `NEON_PERF_GPU=1` the GPU's own ms, `NEON_PERF_LOG=1` once a second in the log |
| `NEON_BENCH=1` | The benchmark: each scene's frame times, CPU- or GPU-bound, the depth pass's peaks, culling, memory and allocations a frame |
| `NEON_BENCH_GPU=1`, `NEON_BENCH_PARTS=1`, `NEON_BENCH_SKIP=...` | The GPU's own time; where the time goes, part by part |
| `NEON_BENCH_SOAK=<minutes>` | A soak run: STABLE, GROWING or CHURNING (GPU objects, RSS, heap) |

Measure in a Release build. [docs/guide/08-testing.md](docs/guide/08-testing.md) has the details.

## ▸ The README's pictures and clips

Every picture and clip on the front page is made by `tools/capture_media.py` from a shots file in `docs/media/`
(`shots-<game>.cfg`), with a media build. Neon World (the 3D test bed, `../neon-world`) is built into it:
```sh
cmake -S . -B build-media -G Ninja -DCMAKE_BUILD_TYPE=Release -DNEON_MEDIA=ON "-DNEON_GAMES=sample;arena;rooms;orbit;halls;$PWD/../neon-world"
cmake --build build-media
tools/capture_media.py docs/media/shots-world.cfg build-media/neon_world/neon_world    # Neon World's hero, clips and stills
tools/capture_media.py docs/media/shots-kit.cfg build-media/orbit/neon_orbit           # the showreel
tools/capture_media.py docs/media/shots-halls.cfg build-media/halls/neon_halls         # and one per example
```
Each run plays on a throwaway profile, in game time, so the same shots file gives the same footage.
[docs/README_STANDARD.md](docs/README_STANDARD.md) is how a game's own README is laid out.

## ▸ Releases

`tools/release/package.sh <game> --out <dir>` builds, tests and packs a Linux tarball with its own SDL 3 and a launcher
that says what is missing; GitHub Actions builds, tries it on five distributions and publishes it
([docs/guide/10-releases.md](docs/guide/10-releases.md)).

## ▸ The documents

| Document | What it is |
|---|---|
| [ARCHITECTURE.md](ARCHITECTURE.md) | The layers and parts, the contract between the engine and a game, the gate |
| [CHANGELOG.md](CHANGELOG.md) | What each version changed for a game: "Must" and "May" |
| [PLAN.md](PLAN.md) | Decisions and milestones |
| [TECH_DEBT.md](TECH_DEBT.md) | Shortcuts taken knowingly, and the migration notes for older games |
| HANDOVER.md (private, not in this repo) | Where the work stands |
| [docs/MAKING_A_GAME.md](docs/MAKING_A_GAME.md) | The guide, with its chapters in [docs/guide/](docs/guide/) and the cookbooks |
| [docs/reference/](docs/reference/README.md) | Every public header and function, made from the headers' comments |
| [docs/diagrams/](docs/diagrams/) | The layers and flows as pictures |
| [CLAUDE.md](CLAUDE.md) | The working rules, for a person or an AI coding agent |
| [docs/HARDWARE.md](docs/HARDWARE.md) | The machine it is built and tested on |

## ▸ The feature list

| | |
|---|---|
| **Drawing** | An SDL_GPU renderer that batches shapes; HDR bloom and an optional CRT filter; neon lines, rings, arcs and domes; a vector font; particles; a camera that follows, clamps, zooms and shakes; parallax ridges; a layered starfield; menu backdrops of drifting lights; sprites, animation strips, video loops from one atlas, streamed and 4K images, each with a vector fallback |
| **3D** | A perspective camera, and one that rolls; a chase camera; quaternions and steering; far-to-near drawing with no depth buffer; 3D vector meshes, lit and turned any way round, with back-face culling; near-plane clipping; billboards; textured triangles in one draw run; 3D particles; stars and dust round the camera; fog; a lit, depth-buffered pass of a game's own (sun and shadows, point lights, fog, sky and clouds, patterned surfaces) and posed solids for it |
| **Lit 3D at scale** | Meshes and a height-field ground kept on the GPU, drawn by instancing (up to 32,768 copies a frame); culling of copies, ground blocks and shadow casters; up to 4,096 point and spot lights a frame, clustered; a copy's own glow and see-through; a frame-rate cap with vsync on or off; a GPU memory ledger with a leak check, allocation counts and a soak run |
| **Worlds** | Land as a height map with water and bridges, generated chunk by chunk; a wrapping 3D height map with pads and outposts, scattered props and its drawing; wrapping worlds; noise; solid blocks; walls of cells that chip and grow back; tile maps up to 128 x 72 cells, generated rooms and corridors, path-finding round the walls; a spreading grid (fire, blight, swarm); rooms of convex brushes, with doors and lifts that move; a walking map of a 3D world for monsters |
| **Physics** | Bodies with gravity, slopes and jumps; sliding along walls; 2D shot pools; 3D collisions (balls, boxes, capsules, cylinders, rays, swept balls); aiming a falling shot at a moving target, with a target lock; Quake's player movement (walk, run, jump, crouch, steps) through traces against brushes |
| **Controls** | Keyboard, gamepad and mouse (buttons and wheel); a game lists its own actions in its own words; rebinding on a controls screen built from that list; analog sticks and triggers; mouse-look; autofire |
| **Sound** | A mixer; a retro synth whose sounds are data; music streamed from OGG on its own thread; sounds played by the game's events, panned by where they happen |
| **Game kit** | A stack of screens; menus and toasts; an event bus; Classic, Endless, a Daily run and a Campaign of missions, four difficulties; the run's rules (points, combos, extra lives); a tuning file baked into the build and reloaded with a key while playing; save files; a game's own settings; an inventory, speech lines and labels for point and click; a weapon rack; a HUD with bars, a minimap, a radar and a lock sight; a reader for a game's own text files; a 3D world kit: props, doors and keys, pickups, explosive barrels, walkers |
| **Accessibility** | Reduced flashing, a colour aid (danger told by shape, not hue), a larger HUD, game speed, autofire |
| **Releases** | A Linux tarball of any game, with its own SDL 3 and a launcher that says why it did not start and what to install; `--check` and `--version`; built, tried on five distributions and published by GitHub Actions |
| **Tests and tools** | Rules that run headless and deterministic; a replay fingerprint that proves a refactor changed nothing; bots that play through the same input path as a person; a renderer that only collects vertices, for testing drawing; snapshot runs and one media tool for every game's README pictures and clips; a benchmark; zero warnings, clang-tidy, ASan and UBSan, and size limits on every file and function, all checked by the build |


## ▸ What's new

**0.33** (2026-11-30): four times the mesh copies a frame (32,768), a copy with both a reach and a glow, and a World of
any size (the App is static).
**0.32** (2026-11-30): a frame-rate cap the player chooses and a performance overlay; a GPU memory ledger, a leak check
and a soak run; culling of meshes, ground and shadow casters; up to 4,096 point and spot lights a frame; the gate
became the starters and one canary.
**0.31** (2026-11-30): meshes kept on the GPU and drawn by instancing; the ground as a height field on the GPU; the
benchmark says CPU- or GPU-bound.

[CHANGELOG.md](CHANGELOG.md) has every version back to 0.1.
