# CLAUDE.md: Neon Kit

Guidance for Claude (and anyone else) working in this repository.
**Read HANDOVER.md (private, not in this repo) first** in every new session. It says where the work stands.

## Project
An engine for building arcade-style games in code, in **C17 + SDL3** (SDL_GPU on Vulkan), built with CMake, grown from two finished
games, Neon Bulwark (the sibling folder `../8bitGame`) and Neon Thicket (`../neon-thicket`).
[PLAN.md](PLAN.md) is the plan and its milestones. The IDE is **CLion**. The code doubles as a way to learn C memory and pointers:
comments are written for a reader with basic C experience.
**Status: K0 to K2, K5 and K6 done (engine 0.16; both earlier games are ported and build on it from their own repositories: Neon Thicket in `../neon-thicket`, Neon Bulwark in `../8bitGame`; Neon Skimmer, `../lander`, is the first 3D game on it); K3 (players and agents) is next.**
**Layout:** the engine (`src/`) names no game and takes the words its screens print from the game (`core/words.h`, the `.def` lists; the `kit.words` test checks); a game is its own folder, and CMake builds the engine once with each folder in `NEON_GAMES`: `sample/` (a fixed shooter, the tested template), `arena/` (side view with gravity, the game being built), `rooms/` (top-down rooms) `orbit/` (3D: a fighter with yaw, pitch and roll round a ring station, the engine's 3D example) and `halls/` (3D on foot: a first-person walk through brush rooms and a courtyard, the example of the 3D world kit), and three **starters**, one per kind of game (`starters/2d`, `starters/projected`: 3D through the 2D batch, `starters/depth`: the lit depth pass), which `tools/new_game.py` copies into a new game's repository (`kit.new_game` tests it). **Starting or changing a game: follow [docs/MAKING_A_GAME.md](docs/MAKING_A_GAME.md)** (the contents; the chapters are in `docs/guide/`) and keep it current. Read [ARCHITECTURE.md](ARCHITECTURE.md) before moving code between the two.

## Hardware
The one development and test machine is described in [docs/HARDWARE.md](docs/HARDWARE.md) (Ryzen 9 9950X, 64 GB, Radeon RX 7900 XT 20 GB, three 4K screens, Arch Linux, KDE on Wayland; a local ComfyUI shares the GPU).
Wayland gives no way to inject keyboard input: use the debug-build scene and snapshot variables to look at the game.

## Working rules
- **The engine ships vectors and basic logic only.** No image, music or other art files in this repository's games: art is a game's own business while it is being built. Every thing drawn has a vector shape; a picture is an optional line in the game's `art.def`.
- **New functionality goes into the engine** (`src/`) whenever another game could use it, so a game gains it by moving to a newer build. **The contract may change** (decided 2026-11-30): no compatibility shims, no old function names or flags kept for old behaviour; change what is wrong and delete the old path. A change that alters what a game supplies or calls gets one line in CHANGELOG.md's migration notes (what an older game does to build on it) and changes the example games, the starters and the canary in the same branch. **Only a merge to `main` raises `VERSION`:** on a branch, the CHANGELOG entry goes under `## Unreleased` and the merge gives it its number (PLAN.md). (The two earlier games live in their own repositories and are changed there.)
- **Features are added on purpose:** when the sample game or a new game needs one, with a test and a line in ARCHITECTURE.md. Code-first: no editor, no scripting language.
- **The gate: the kit, the starters and one canary** (decided 2026-11-30). A change to the engine is done when `tools/check_games.sh <build> [<before>]` passes, ONCE, at the end of the change: the engine's tests and the examples here; the three starters (2d, projected, depth), each as it is and as a game generated from it by `tools/new_game.py` (the starters are the compatibility surface, and keep 2D and 3D equally kept up); and the canary, Neon Bulwark (`../8bitGame`): its tests and, for a pure refactor, the same replay fingerprints. Every other game is a sample: allowed to lag, fixed when it is next worked on. Neon Thicket, Neon Skimmer and Neon FPV are archived (their repositories are left as they are). Keep the 2d starter genuinely maintained, not a copy of `sample`.
- **Comment for a learner:** every file starts with a block saying its job; explain ownership, lifetimes, `const`, `sizeof`, arrays vs pointers.
- **Every file in `src/` belongs to one part** (core, 2d, 3d, fps: the `NEON_KIT_PART_*` lists in CMakeLists.txt); a new file goes in one list, and includes follow the parts (`kit.parts`, ARCHITECTURE.md "Parts").
- Size limits (enforced by a test): a `src/` or game file (`.c` or `.h`) at most 800 lines, a test file 1200, a function 80.
- A change is **done** only when: zero warnings (GCC, and Clang if non-trivial), tests pass, clang-tidy clean, it runs under ASan, and the docs are updated.

## What goes in the repository
Everything tracked is written to be read by the public: code, comments and documents are **impersonal**. No records of
conversations between people or with an AI agent, no "who asked for what", no private circumstances. State decisions and
their reasons as facts ("Decided 2026-11-28: ..."). Session memory that cannot be public goes in `NOTES.local.md`
(gitignored, kept only on the development machine): read it at the start of a session, add to it at the end.

## Documentation
Update docs as part of the change: PLAN.md (decisions, milestones), ARCHITECTURE.md (layout, the kit / game contract), docs/MAKING_A_GAME.md and its chapters in docs/guide/ (the guide for developers and AI agents: a recipe for every new engine feature, in the chapter it belongs to, and its title in the contents), docs/reference/ (a page per public header, made from its comments by `tools/api_index.py --write`; the `kit.api_reference` test fails when a page differs from its header), the header comments themselves (every public header opens with its job, pattern, ownership and an ` * Example (from <file>):`; every public function and type has a comment directly above it; behaviour kept on purpose says "On purpose:"), the cookbooks (`docs/guide/cookbook-*.md`: snippets are verbatim copies marked `<!-- from: path -->`, checked by `kit.docs`), the starters when the way a game is made changes, CHANGELOG.md (what each engine version changes for a game), TECH_DEBT.md (shortcuts),
HANDOVER.md (end of every session: state, branch, next steps, open questions), README.md (what a user needs).
**At every milestone the README is brought up to date** to [docs/README_STANDARD.md](docs/README_STANDARD.md) (the layout every game's README follows): fresh pictures and a short clip of the example games as they are now
(`tools/capture_media.py docs/media/shots-<game>.cfg <program>`; files in `docs/media/`), and a "What's new" summary of the CHANGELOG's latest entry.

## The maintainer's review (important)
Everything that is merged was viewed, played, heard or read by the maintainer and approved; a short "yes", "merge"
or "go ahead" means exactly that. In any document, never describe approved work as untried, unfinished or waiting for a look. Write "reviewed and approved by the maintainer". Work not yet shown is described as
awaiting review in chat only.

## Git workflow
- **Never work on `main` directly.** Each milestone or feature gets its own branch (`feature/k1-import`, ...).
- Commit when the maintainer approves; merging to `main` needs a go-ahead. After a merge, delete the branch.
- Commit messages end with the Co-Authored-By attribution line.
- Remote: `origin`, a private GitLab. A public GitHub copy is made from a filtered clone by a publish script outside this repo (K4), as for the two games: never add a GitHub remote here. Don't push anywhere unless asked.

## Assets
Generated with a local ComfyUI (the tools find it through `COMFYUI_DIR`); the pipeline and the rules about recording every prompt and seed and pinning every model's licence come from the two games (K4).

## Build and run
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/arena/neon_arena                      # also ./build/sample/neon_sample, ./build/rooms/neon_rooms, ./build/orbit/neon_orbit and ./build/halls/neon_halls; no art ships yet: vectors, and a log of the missing files
ctest --test-dir build --output-on-failure    # 197 tests: kit.release_files, kit.capture_media, kit.words, kit.api_reference, kit.api_index_parse, kit.docs, kit.parts, kit.new_game, kit.tuning_parts, kit.tuning_parts_missing, kit.tuning_override, kit.optional_lists, and 23 for each of the eight game folders, the examples and the starters (<game>.systems, .achievements, .physics, .render3d, .run, .helpers, .parts, .world3d, .nav3d, .depth3d, .brush3d, .props3d, .doors3d, .pickups3d, .hazards3d, .walker3d, .events3d, .defaults, .land3d, .water3d, its own, .tuning_bake_rejects, .sizes; orbit has two of its own)
cd build/arena && NEON_SCENE=bot NEON_SNAP=/tmp/shot NEON_SNAP_AT=4,12 ./neon_arena   # Debug: the bot plays, two frames saved (core/snap.h); such a run reads no input and writes no player files
cmake --build build --target tidy             # clang-tidy, must print no warnings
tools/capture_media.py docs/media/shots-orbit.cfg build/orbit/neon_orbit   # the README's pictures and clips (docs/README_STANDARD.md; -DNEON_MEDIA=ON keeps them in a Release build)
tools/check_games.sh <build> [<before>]       # the engine change gate: the examples and the three games in one build, one ctest, replay fingerprints compared with <before>
```
Debug builds use ASan + UBSan. A change is done only when the build has zero warnings (GCC, and Clang if non-trivial), the tests pass, tidy is clean, and the docs are updated.
