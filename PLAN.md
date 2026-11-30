# Plan

## Why
Two games (Neon Bulwark, then Neon Thicket, which was started from a copy of Bulwark) share the same engine code, the
same asset pipeline and the same way of working. Each new game meant copying the old one and stripping it, and an engine
fix in one never reached the other (Thicket's TECH_DEBT TD-001). A third game is coming. Now is the time to turn the
shared part into something that can be reused on purpose.

## Direction (decided 2026-11-28)
Neon Kit grows from "what two games share" into **an engine for building new and different arcade games in code**, with AI
coding agents doing much of the building. It keeps the principles of the two games (plain C, a deterministic world, data in
files, everything testable without a window) and gains features beyond what they had. It stays code-first: no editor and no
scripting language; a game is C files and data files in its own folder.

The engine may change in ways the two earlier games do not fit as they are. They are brought back by **porting** them, and
each change a port has to follow is logged (TECH_DEBT TD-007). **The port of Neon Thicket is the acceptance test:** the engine
is ready when Thicket, refactored into a game folder, builds on it and plays as it did.

**What ships, and how games keep up (decided 2026-11-28):** the engine and its example games ship with vector shapes, simple
animation and basic logic only. Sprites and other art are a game's own, added while it is built. Every new piece of
functionality is added to the engine, so that a game gains it by moving to a newer build; a newer build does not break a game
made on an older one where that can be avoided. The engine has a version, a game names the one it needs, and
[CHANGELOG.md](CHANGELOG.md) says what each version changes for a game. A new version is checked against every game on the
engine at once, `tools/check_games.sh`: the examples here and the games in their own repositories, in one build, one
test run and their replay fingerprints compared with the previous version's (added 2026-11-29).

**Who gives out a version number (decided 2026-11-29):** only a merge to `main`. A feature branch that changes something a
game could notice writes its entry in CHANGELOG.md under `## Unreleased` and leaves `VERSION` alone; the merge to `main`
turns that heading into the next number and raises `VERSION`. A game branch that needs the feature raises its
`NEON_GAME_NEEDS_KIT` to that number when it merges, after the engine's. Two branches worked on at once therefore never
take the same number for different changes, and a game's `NEON_GAME_NEEDS_KIT` always names one engine.

**Games that test the engine (decided 2026-11-28):** a game built on the engine in its own repository may exist to find
what the engine lacks. What it builds that another game could use is written to engine standards from the start and moved
here (Neon Skimmer, a 3D flight game: `render3d/` in 0.8). The gaps it finds are listed in that game's
`ENGINE_CANDIDATES.md` until they are taken up here.

**A 3D example here (decided 2026-11-29):** besides the 3D games in their own repositories, this repository keeps a 3D
example of its own, `orbit/` (a fighter that flies every way up round a ring station), so that the 3D layer, like the
2D one, has a small tested game beside it that shows its parts together, and a change to it is checked by its tests.

**Linux releases (decided 2026-11-29):** every game on the engine can be released as a tarball that a player unpacks
and runs: one folder with a launcher script, the program, its files and its own copy of SDL 3 (many distributions have
no SDL 3 yet); nothing to install but the graphics driver. When it cannot run, it says why and what to try, in the
terminal and in a dialog: the launcher checks what the program could not report itself (the processor, glibc, missing
files), and the program names the step of its start that failed (`core/startup.h`: no desktop, no Vulkan, a missing
file...) with an exit code for each. The releases are built on GitHub Actions, on Ubuntu 22.04 so that they need no
newer glibc than 2.35, and are tried on five clean distributions in containers before they are published with the tag's
GitHub Release (`.github/workflows/linux-release.yml`, shared by every game). A game is released with the engine's
newest `main`, never older than its `NEON_GAME_NEEDS_KIT`: the engine version is not pinned. An AppImage of the same
folder may follow (it is that folder made into one file).

## Definition of done
1. **Neon Bulwark and Neon Thicket both build and play on Neon Kit**, with their own game code, art and data only.
2. **Game 3** (an arcade space shooter, style not decided yet) is started from Neon Kit, not from a copy of a game.
3. The kit has a README and a "make a game in a day" guide that a stranger can follow.

## Hardware
One development machine (Ryzen 9 9950X, 64 GB, Radeon RX 7900 XT, three 4K screens, Arch Linux, KDE Wayland): see [docs/HARDWARE.md](docs/HARDWARE.md). The kit is Linux-first and tested only there.

## Rules for the design
- **Features are added on purpose.** A feature goes into the engine when the sample game or a new game needs it, with a test and a line in ARCHITECTURE.md. (Until 2026-11-28 the rule was "extract, don't invent": only what the two games shared.)
- **Plain C, no runtime cost.** The game supplies its own lists (events, stats, art, sounds, tuning) to the kit through
  small header files ("X-macro" lists), not through a plugin system.
- **Deterministic rules stay deterministic.** The world is a pure function of its seed and its inputs and holds no
  pointers it owns. That is what makes replay tests, balance bots and (later) netplay possible.
- **The sample game always builds and passes.** It is built and tested against every change. Decided 2026-11-30: the gate is the kit, the three starters (as they are and as generated games) and one canary game, Neon Bulwark; every other game is a sample, allowed to lag (Neon Thicket, Neon Skimmer and Neon FPV are archived). The contract may change with no compatibility shim kept; TECH_DEBT's migration notes say what an older game does.

## The big design questions (to settle in the first milestones)
| Question | Leaning |
|---|---|
| How does a game plug in its own events, stats, art ids, sounds and tuning? | A "game manifest": headers the game provides that the kit includes. **K2 has** `game_info.h`, `tuning_list.h`, `events.def`, `stats.def`, `sounds.def`, `art.h`; the sounds' designs and the music list follow with the first port (TECH_DEBT TD-003). See [ARCHITECTURE.md](ARCHITECTURE.md). |
| Where does a game live? | **Decided (K2, 2026-11-28):** in its own folder, apart from the kit. The engine is compiled once with each game folder listed in `NEON_GAMES`. `sample/` in this repo is the tested template; `arena/` (2026-11-28) is the game being built on the engine, kept here while the engine grows with it. A finished game moves to its own repository. |
| How do games consume the kit? | Decide at K7: a git submodule, a subtree, or CMake FetchContent. Until then: a folder in this repo, or a sibling folder named in `-DNEON_GAMES`. |
| Players | `world_update(world, inputs[], player_count, dt)`. One player is the common case; co-op is then a matter of more inputs. |
| Bots | One `Agent` interface that produces the same `Input` as a human, a replay or (later) a network peer: demos, balance campaigns, regression tests and footage capture all use it. |
| Netplay (nice to have) | A later module: deterministic lockstep or rollback, input delay, desync detection by state hash. The only design work now is keeping the players array and the determinism. |

## Milestones
| # | Milestone | Outcome |
|---|---|---|
| K0 | Repo and rules | This repo, its working rules, the plan. |
| K1 ✅ | Import the baseline | Neon Thicket's code (engine layers, game, tools, tests, CMake) copied in **as it is**, without its art and music. It builds with zero warnings, starts (vector graphics, no sound files) and passes its 15 tests. See [docs/IMPORT.md](docs/IMPORT.md). |
| — | Engine features | From K2 on, alongside the milestones below: features the sample game or a new game needs, each with a test. |
| — | A 3D example (2026-11-29) | Engine 0.16: clipping and 3D particles through a camera that rolls. `orbit/`: a fighter with yaw, pitch and roll round a ring station; the engine's 3D parts together in one tested game. |
| — ✅ | Worlds (2026-11-28) | Engine 0.3: a camera; ground with water and bridges in a sliding window; land generated chunk by chunk; solid blocks and vector shapes to make objects from; the mouse; a HUD placed by anchors. The arena becomes a scrolling generated world with crates, platforms and trees, mouse aiming and a zoom. |
| — ✅ | The seam (2026-11-28) | Engine 0.6: modes and difficulties move into the engine, with each game's words in `modes.def`; the engine's 251 numbers get their own list with defaults a game may override; the screens' nouns come from the game; a test keeps game words out of the engine; the size limits cover headers. Fixes: the arena's memory of broken crates, the pointer fighting the keys in menus. |
| — ✅ | Point and click (2026-11-28) | Engine 0.5: the mouse in every menu; an inventory with a row of slots; speech lines and name labels. The rooms game gains a key to find, carry and use on a locked chest, a hero who says what he finds, and names under the pointer. |
| — ✅ | Top-down worlds (2026-11-28) | Engine 0.4: tile maps up to 128 x 72 that a game can change; rooms and corridors generated from a seed; flow fields (the way round the walls). The rooms game gains generated maps with a camera and chests, crawlers that find the way, and the mouse (turn, click to walk, fire). |
| — ✅ | Images by list, versions (2026-11-28) | Engine 0.2: a game lists its images in `game/art.def` and the engine loads those that exist (`render/art.h`, with animation strips); every example draws sprite-or-vector and ships no images. `NEON_GAME_NEEDS_KIT`, the version check and CHANGELOG.md. |
| — ✅ | Three kinds of game (2026-11-28) | Engine: `physics/ground` (land, gravity, slopes, jumps), `physics/tilemap` (rooms, walls, sliding, line of sight), the point-to-segment distance, unattended snapshot runs. Games: the arena gains gravity, land, walkers and flyers in waves, lives, a combo, pickups with timed weapons; `rooms/` is a top-down example. With `sample/` (a fixed shooter) that is one tested game of each kind. [docs/MAKING_A_GAME.md](docs/MAKING_A_GAME.md) is the guide. |
| — ✅ | The arena game, step 1 (2026-11-28) | A second game folder, `arena/`: an empty field and a stick man who walks in any direction and fires the way his gun points. CMake builds several games at once (`NEON_GAMES`), each into `<build>/<id>/`. No engine code changed. |
| K2 ✅ | The sample game and the game manifest | Strip the Thicket game out behind the seam and put a tiny sample game ("hello": a ship that moves and shoots) in its place. Events, stats, art ids, sounds, music and tuning are supplied by the game through manifest headers, so no game words are left in the kit. These are one job, not two: the seam is found by the stripping. |
| K3 | Players and agents | The players array in the update, the `Agent` interface, and the generic replay / campaign harness. |
| K4 | Tools and process | Asset pipeline, capture and media scripts, the publish kit, document and `CLAUDE.md` templates, a `new-game` script. Linux releases (2026-11-29): `tools/release/` and the GitHub workflow that builds, tries and publishes a game's tarball. |
| K5 ✅ | Port Neon Thicket: **the acceptance test** (2026-11-28, ahead of K3 and K4) | Thicket is a game folder in its own repository, built on engine 0.7: its 12 test programs and the engine's pass, and its replay fingerprint is unchanged on all 17 scripted games. What it needed came back as optional lists and hooks (streamed and 4K art, its own sounds and music, dev keys, its keys, its Daily seed); nothing in its rules changed. |
| K6 ✅ | Port Neon Bulwark (2026-11-28) | Bulwark is a game folder in its own repository, built on engine 0.12: its 10 test programs and the engine's pass, and its replay fingerprint is unchanged on all 7 scripted games (with GCC and with Clang, each against the original built by the same compiler). What it needed that another game could use came into the engine as optional parts (a benchmark, craft opened by achievements, shared test helpers, a tuning list in parts); the rest stayed in its folder. What the contract still lacks: TECH_DEBT TD-014 to TD-017. |
| K7 | How games consume the kit | Choose and document submodule / subtree / FetchContent; version and CI the kit against all three consumers. |
| K8 | Game 3 starts | The space shooter is created from the kit. |
| Later | Local co-op, then online play | More inputs into the same world; a network module. |

## Lessons carried over from the two games
- Code in a static library shared by the game and its tests; game logic never calls the window or GPU in its update.
- Numbers live in one tuning file with their meaning; tests compare against the tuned value, not a copy of it.
- Hard size limits (file, function) enforced by a test keep the code reviewable.
- Every asset's model, seed and prompt is recorded; every model's licence is pinned in the repo.
- Everything that ships was viewed, played or listened to by the maintainer and approved; documents say so plainly.
