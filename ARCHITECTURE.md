# Architecture

How the code is laid out and how a game plugs into the kit. [PLAN.md](PLAN.md) has the milestones; [docs/IMPORT.md](docs/IMPORT.md)
says where the code came from.

## Two parts
| Part | Where | What |
|---|---|---|
| **The kit** | `src/`, `tools/`, `tests/`, `assets/shaders/` | Everything the games share. It knows no game's words. |
| **A game** | its own folder; here `sample/` | Its rules, drawing, lists, data and tests. |

The kit is **compiled together with one game**. The game supplies its lists as header files that the kit includes, so there is
no ready-made kit library, only "the kit built for this game". CMake's `NEON_GAME_DIR` names the game's folder; it defaults to
`sample/`. Another game is built with `cmake -S . -B build-mygame -DNEON_GAME_DIR=/path/to/mygame`.

## The kit's layers (`src/`)
| Folder | Job |
|---|---|
| `render` | SDL_GPU renderer, post-effects (bloom, CRT), shaders, textures, the vector font, neon lines, the particle pool |
| `input` | keyboard and gamepad, actions, rebinding |
| `audio` | mixer, WAV and OGG music with a loader thread, the synth, event to sound |
| `ui` | menus and toasts |
| `core` | the App and main loop, the event bus, RNG, paths, tuning, snapshots, Debug scenes |
| `systems` | save file, key-value files, score tables, achievements, stats |
| `states` | the screens: title, launch, play, pause, settings, accessibility, controls, achievements, high scores, name entry, demo, how to play |

A layer includes only layers above it in this table, plus the game's contract headers.

## A game's folder
```
sample/
  game.cmake          its executable's name, its source list, its tests
  game/               its code and its manifest (below)
  data/tuning.cfg     every tuned number (baked into the build)
  data/achievements.txt
  assets/             sprites, backgrounds, music, sfx (the sample has none: it draws vectors)
  tests/              its own tests (they link the kit's tests/test_common.c)
```

## The contract: what a game must supply
**Manifest (lists the kit includes, "X-macros"):**
| File | Gives the kit |
|---|---|
| `game/game_info.h` | the game's name, window title and save folder |
| `game/tuning_list.h` | the name, range and meaning of every tuned number (the kit's menu and HUD numbers are in it too) |
| `game/events.def` | the game's own events, after the kit's ten (`core/events.h`) |
| `game/stats.def` | the game's own lifetime stats, after the kit's (`systems/stats.h`) |
| `game/sounds.def` | which sound each of its events plays |
| `game/art.h` | `ArtId`, `Art`, `art_load / art_release / art_get / art_dot`; ten achievement icons in `AchIcon` order |

**Headers and functions the kit calls:**
| Header | The kit uses |
|---|---|
| `game/world.h` | `World`, `GameSetup`, `WorldPhase` (`PHASE_PLAYING`, `PHASE_GAME_OVER`); `world_start / update / draw`, `world_hiscore_counts`, `world_set_speed`, `world_music_intensity`, `world_apply_autofire`, `world_cheat_set_immortal / skip_wave / clear_wave`; the fields marked "kit" in the sample's `world.h` |
| `game/demo_bot.h` | `demo_bot_input`: the scripted player of the attract mode |
| `game/backdrop.h` | `backdrop_draw`, `backdrop_draw_title`: what moves behind the menus |
| `game/mode.h` | `GameMode` (three modes), `game_mode_name`, `game_mode_about`, `game_mode_daily_seed` |
| `game/difficulty.h` | `Difficulty` (four levels), `difficulty_profile` |
| `game/ship.h` | `ShipType` (three craft), `ship_def`, `ship_unlocked_by`, `ship_draw` |
| `states/howto.h` (kit) | the game defines `game_howto_pages` |

The contract is what the two source games share today, not a designed interface: it changes as the ports (K5, K6) and game 3 show
what a game really needs. Known rough edges are in [TECH_DEBT.md](TECH_DEBT.md).

## Rules that hold everywhere
- **The world is deterministic.** `world_update` is a pure function of the seed and the inputs; it never draws, plays a sound or
  touches the window. It emits events; the App hands them to the listeners (sounds, achievements, stats, craft unlocks).
- **No malloc in the game loop.** Pools are fixed arrays with `active` flags, embedded in the `World`.
- **Numbers live in `tuning.cfg`**, checked against `tuning_list.h` and baked in at build time; a Debug build re-reads the file with F7.
- **Everything has a vector fallback.** A missing image or music file is logged and the game carries on.

## Tests
`ctest` runs the kit's tests (`systems`, `achievements`), the game's (`sample`), the tuning bake's refusal of a broken file, and the
size limits (`tools/check_sizes.py`, which also checks the game's folder).
