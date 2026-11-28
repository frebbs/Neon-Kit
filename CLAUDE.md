# CLAUDE.md: Neon Kit

Guidance for Claude (and anyone else) working in this repository.
**Read HANDOVER.md (private, not in this repo) first** in every new session. It says where we left off.

## Project
A framework for arcade-style games in **C17 + SDL3** (SDL_GPU on Vulkan), built with CMake, extracted from two finished
games, Neon Bulwark (`~/neon-bulwark`) and Neon Thicket (`~/neon-thicket`).
[PLAN.md](PLAN.md) is the plan and its milestones. The IDE is **CLion**. The code doubles as a way to learn C memory and pointers:
comments are written for a reader with basic C experience.
**Status: K0 to K2 done (the kit in `src/`, the sample game in `sample/`); K3 (players and agents) is next.**
**Layout:** the kit knows no game's words; a game is its own folder and the kit is compiled with the one `NEON_GAME_DIR` names. Read [ARCHITECTURE.md](ARCHITECTURE.md) before moving code between the two.

## Hardware
The one development and test machine is described in [docs/HARDWARE.md](docs/HARDWARE.md) (Ryzen 9 9950X, 64 GB, Radeon RX 7900 XT 20 GB, three 4K screens, Arch Linux, KDE on Wayland; a local ComfyUI shares the GPU).
Wayland gives no way to inject keyboard input: use the debug-build scene and snapshot variables to look at the game.

## How we work
- **Extract, don't invent:** copy what the two games share, from the newer one (Thicket) first; add a feature only when a game needs it.
- **Every game stays buildable.** From K5 on, a kit change is not done until the ported games and the sample game still build, pass their tests, and (for pure refactors) give the same replay fingerprint.
- **Comment for a learner:** every file starts with a block saying its job; explain ownership, lifetimes, `const`, `sizeof`, arrays vs pointers.
- Size limits (enforced by a test once the code is in): a `src/` file at most 800 lines, a test file 1200, a function 80.
- A change is **done** only when: zero warnings (GCC, and Clang if non-trivial), tests pass, clang-tidy clean, it runs under ASan, and the docs are updated.

## What goes in the repository
Everything tracked is written to be read by the public: code, comments and documents are **impersonal**. No records of
conversations between people or with an AI agent, no "who asked for what", no private circumstances. State decisions and
their reasons as facts ("Decided 2026-11-28: ..."). Session memory that cannot be public goes in `NOTES.local.md`
(gitignored, kept only on the development machine): read it at the start of a session, add to it at the end.

## Documentation
Update docs as part of the change: PLAN.md (decisions, milestones), ARCHITECTURE.md (layout, the kit / game contract), TECH_DEBT.md (shortcuts),
HANDOVER.md (end of every session: state, branch, next steps, open questions), README.md (what a user needs).

## The author's review (important)
Everything that is merged was viewed, played, heard or read by the author and approved by them; a short "yes", "merge"
or "go ahead" means exactly that. In any document, never describe work they approved as untried, unfinished or waiting for a look. Write "reviewed and approved by the author". Work not yet shown to them is described as
awaiting their review in chat only.

## Git workflow
- **Never work on `main` directly.** Each milestone or feature gets its own branch (`feature/k1-import`, ...).
- Commit when the author approves; merging to `main` needs their go-ahead. After a merge, delete the branch.
- Commit messages end with the Co-Authored-By attribution line.
- Remote: the author's private GitLab (create `neon-kit` there when asked). A public GitHub copy is made from a filtered clone by a publish script outside this repo (K4), as for the two games: never add a GitHub remote here. Don't push anywhere unless asked.

## Assets
Generated with the local ComfyUI (`~/ai/ComfyUI`); the pipeline and the rules about recording every prompt and seed and pinning every model's licence come from the two games (K4).

## Build and run
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/neon_sample                           # the sample game; no art ships yet, so it draws vectors and logs the missing files
ctest --test-dir build --output-on-failure    # 5 tests (systems, achievements, the sample game, tuning bake, the size check)
NEON_SCENE=bot NEON_SNAP=/tmp/shot NEON_SNAP_AT=4,12 ./build/neon_sample   # Debug: the bot plays, two frames saved (core/snap.h)
cmake --build build --target tidy             # clang-tidy, must print no warnings
```
Debug builds use ASan + UBSan. A change is done only when the build has zero warnings (GCC, and Clang if non-trivial), the tests pass, tidy is clean, and the docs are updated.
