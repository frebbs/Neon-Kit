# Plan

## Why
Two games (Neon Bulwark, then Neon Thicket, which was started from a copy of Bulwark) share the same engine code, the
same asset pipeline and the same way of working. Each new game meant copying the old one and stripping it, and an engine
fix in one never reached the other (Thicket's TECH_DEBT TD-001). A third game is coming. Now is the time to turn the
shared part into something that can be reused on purpose.

## Definition of done
1. **Neon Bulwark and Neon Thicket both build and play on Neon Kit**, with their own game code, art and data only.
2. **Game 3** (an arcade space shooter, style not decided yet) is started from Neon Kit, not from a copy of a game.
3. The kit has a README and a "make a game in a day" guide that a stranger can follow.

## Hardware
One development machine (Ryzen 9 9950X, 64 GB, Radeon RX 7900 XT, three 4K screens, Arch Linux, KDE Wayland): see [docs/HARDWARE.md](docs/HARDWARE.md). The kit is Linux-first and tested only there.

## Rules for the design
- **Extract, don't invent.** The kit contains only what the two games really share. A feature is added when a game needs it.
- **Plain C, no runtime cost.** The game supplies its own lists (events, stats, art, sounds, tuning) to the kit through
  small header files ("X-macro" lists), not through a plugin system.
- **Deterministic rules stay deterministic.** The world is a pure function of its seed and its inputs and holds no
  pointers it owns. That is what makes replay tests, balance bots and (later) netplay possible.
- **Every game stays buildable.** The two ported games and the sample game are built and tested against every kit change.

## The big design questions (to settle in the first milestones)
| Question | Leaning |
|---|---|
| How does a game plug in its own events, stats, art ids, sounds and tuning? | A "game manifest": headers the game provides that the kit includes. **K2 has** `game_info.h`, `tuning_list.h`, `events.def`, `stats.def`, `sounds.def`, `art.h`; the sounds' designs and the music list follow with the first port (TECH_DEBT TD-003). See [ARCHITECTURE.md](ARCHITECTURE.md). |
| Where does a game live? | **Decided (K2, 2026-11-28):** in its own folder, apart from the kit. The kit is compiled with the game that `NEON_GAME_DIR` names; the sample game is `sample/` in this repo and is the template. Each real game is its own repository beside this one. |
| How do games consume the kit? | Decide at K7: a git submodule, a subtree, or CMake FetchContent. Until then: a sibling folder and `-DNEON_GAME_DIR`. |
| Players | `world_update(world, inputs[], player_count, dt)`. One player is the common case; co-op is then a matter of more inputs. |
| Bots | One `Agent` interface that produces the same `Input` as a human, a replay or (later) a network peer: demos, balance campaigns, regression tests and footage capture all use it. |
| Netplay (nice to have) | A later module: deterministic lockstep or rollback, input delay, desync detection by state hash. The only design work now is keeping the players array and the determinism. |

## Milestones
| # | Milestone | Outcome |
|---|---|---|
| K0 | Repo and rules | This repo, its working rules, the plan. |
| K1 ✅ | Import the baseline | Neon Thicket's code (engine layers, game, tools, tests, CMake) copied in **as it is**, without its art and music. It builds with zero warnings, starts (vector graphics, no sound files) and passes its 15 tests. See [docs/IMPORT.md](docs/IMPORT.md). |
| K2 ✅ | The sample game and the game manifest | Strip the Thicket game out behind the seam and put a tiny sample game ("hello": a ship that moves and shoots) in its place. Events, stats, art ids, sounds, music and tuning are supplied by the game through manifest headers, so no game words are left in the kit. These are one job, not two: the seam is found by the stripping. |
| K3 | Players and agents | The players array in the update, the `Agent` interface, and the generic replay / campaign harness. |
| K4 | Tools and process | Asset pipeline, capture and media scripts, the publish kit, document and `CLAUDE.md` templates, a `new-game` script. |
| K5 | Port Neon Thicket | Thicket builds on the kit; its replay fingerprint is unchanged. |
| K6 | Port Neon Bulwark | The same for Bulwark. |
| K7 | How games consume the kit | Choose and document submodule / subtree / FetchContent; version and CI the kit against all three consumers. |
| K8 | Game 3 starts | The space shooter is created from the kit. |
| Later | Local co-op, then online play | More inputs into the same world; a network module. |

## Lessons carried over from the two games
- Code in a static library shared by the game and its tests; game logic never calls the window or GPU in its update.
- Numbers live in one tuning file with their meaning; tests compare against the tuned value, not a copy of it.
- Hard size limits (file, function) enforced by a test keep the code reviewable.
- Every asset's model, seed and prompt is recorded; every model's licence is pinned in the repo.
- Everything that ships was viewed, played or listened to by the maintainer and approved; documents say so plainly.
