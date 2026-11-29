# The rules, the lists and the numbers

Part of the guide to making a game on Neon Kit: [the contents](../MAKING_A_GAME.md). For every kind of game; [the cookbook for every kind](cookbook-shared.md)
is the short route with code to copy. Recipes for what every game has: its tuned numbers, events, sounds, stats, achievements, score, craft, missions and
its own files.

**The engine's numbers.** Where the engine's menus and screens put things, the difficulty rows and the like are listed in
`src/core/tuning_kit_list.h` with defaults in `src/core/tuning_kit.cfg`. A game needs no line for them. To change one for a game,
write `name = value` in that game's `data/tuning.cfg` (the arena and the rooms game do it for `player_shots`). The engine's
difficulty rows are the five every game has (lives, respawn time, score multiplier, the wave curve's two numbers); a game's
own per-level numbers are rows in its own list, read through a struct of its own (Neon Bulwark's `game/difficulty.h`).

**The engine's words.** Its screens say WAVE and CRAFT unless `game/game_info.h` defines `GAME_WORD_WAVE`, `GAME_WORD_WAVES` and
`GAME_WORD_CRAFT` (the rooms game: ROOM, ROOMS, HERO). The modes' names and their one-line descriptions are `game/modes.def`.

**A bigger game: its own sounds, music and big pictures.** All optional. `game/sfx.def` adds sounds to the synth, each a design
written as data (`GAME_SFX`); `game/music.def` lists the music tracks; `GAME_ART_STREAMED` lines in `game/art.def` are images too
big to keep loaded, which the engine streams in when the game's `GAME_ART_WANTED` hook asks for them. A hook is a function of
the game's own, named by a `#define` in `game/game_info.h`; ARCHITECTURE.md lists them all. Neon Thicket (its own repository)
uses every one.

**A game in its own repository.** Give it the same folders (`game/`, `data/`, `tests/`, `game.cmake`) and a `CMakeLists.txt` of a
few lines that sets `NEON_GAMES` to its own folder and calls `add_subdirectory(<the engine's folder> kit)`: the game then builds
from its own folder (`cmake -S . -B build`), its programs land in `build/kit/<id>/`, and `ctest` runs the engine's tests and
its own. Or build it from the engine: `-DNEON_GAMES=/path/to/the/game`. In `game.cmake`, `NEON_GAME_DIR` is the game's folder;
`NEON_GAME_GENERATED`, `NEON_GAME_ASSET_FOLDERS`, `NEON_GAME_DEFINITIONS` and `NEON_GAME_TOOLS` add its own build steps, asset
folders, definitions and command-line tools; `NEON_GAME_SHADERS` its own GLSL shaders (the recipe "A GPU pass of your own" in [3D recipes](07-3d-recipes.md)); `NEON_GAME_TIDY_TESTS ON` lets clang-tidy read its tests too ([testing](08-testing.md), "Done means"); `NEON_GAME_TEST_SOURCES` lists helper files linked into every one of its tests
(Neon Bulwark's `tests/common.c`: its wave file loaded once, "get to the first boss"). The engine's `tests/test_common.h`
already gives every test `CHECK`, `REQUIRE`, `start_game`, `fake_input`, `run_ticks` and `saw_event`: name a game's helpers something else,
and do not name a game test `systems`, `achievements`, `physics`, `render3d`, `run`, `helpers` or `parts` (the engine's own, run for every game).

**A tuned number.** Add `TF(name, min, max, "what it means")` (or `TI` for a whole number) to `game/tuning_list.h` and
`name = value` to `data/tuning.cfg`. The build stops if one is missing or out of range. Read it as `tune.name`. In a Debug build
F7 re-reads the file while playing. **A list near the 800-line limit** is split into parts: move sections into
`game/tuning_list_<part>.h` files (the same lines, no `#pragma once`) and leave `#include "game/tuning_list_<part>.h"` lines in
`game/tuning_list.h`; the bake and the compiler read them in place (Neon Bulwark has four parts for its 900 numbers).

**An event.** Add `GAME_EVENT(THING_HAPPENED, "thing_happened")` to `game/events.def`; emit it from the rules with the world's
`emit` helper. Its `value` is yours to define: say what it means in the comment.

**A sound for it.** Add `GAME_EVENT_SOUND(THING_HAPPENED, POP, 0.9f)` to `game/sounds.def`. The sounds available are in
`src/audio/sfx.h`, plus the game's own (`game/sfx.def`, above). The engine's ten events have their rows in the engine; a
game that wants another sound for one of them (its own shot) picks it in its `GAME_SOUND_FOR_EVENT` hook.

**Score, extra lives and a combo** (`systems/run.h`). Keep `score`, `lives` and `next_extra_life` as ints in the World
and embed a `RunCombo combo`; `run_combo_reset(&w->combo)` in `world_start`. The engine keeps the rules and returns what
changed; the game emits its own events, so each carries its own snapshot:
```c
if (run_combo_hit(&w->combo, tune.combo_window, tune.combo_max)) emit(w, EVT_COMBO_CHANGED, w->combo.level, x);
const int gained = run_points(points * w->combo.level, difficulty_profile(w->difficulty)->score_multiplier);
if (gained > 0) {
    w->score += gained;
    emit(w, EVT_SCORE_CHANGED, gained, x);
    for (int due = run_lives_due(w->score, &w->next_extra_life, tune.extra_life_every); due > 0; due--)
        if (run_life_won(&w->lives, tune.lives_max)) emit(w, EVT_EXTRA_LIFE, 0, x);   /* one event per life */
}
```
Each tick: `if (run_combo_tick(&w->combo, dt)) emit(... 1 ...)`; a life lost: `if (run_combo_break(&w->combo)) emit(... 1 ...)`.
A game's own twist stays in the game: a longer window from an upgrade is just another `window`; a second multiplier is
rounded the same way, `(int)((float)points * a * b + 0.5f)`; a combo by kill counts uses `run_combo_hit_table`. The
contract's small rules have helpers too: `run_speed_percent` in `world_set_speed`, `run_cheat_switch` in the cheats and
`input_autofire(in, ACTION_FIRE, false)` in `world_apply_autofire` (`true`: pressed every tick, for a gun that fires per press).

**A lifetime stat.** Add `GAME_STAT(THINGS, "things", "THINGS DONE", STAT_ADD, THING_HAPPENED, 1)` to `game/stats.def`. It shows on
the stats page and is saved.

**An achievement.** Add a section to `data/achievements.txt` naming the event, a count and optional filters (the file's header lists
them). No code.

**An enemy kind.** Add it to the game's enemy enum, give it its numbers in the tuning list, move it in the enemies' update, draw it
in `world_draw.c`, and test it by placing one with the game's spawn function (see `arena/tests/test_arena.c`).

**Collected weapons** (`systems/rack.h`). `rack_init(&rack, count, max_level, fallback)`, mark the slot that never
runs out (`rack.unlimited[0] = true`), set each `capacity`, then `rack_add` from crates, `rack_upgrade`,
`rack_cycle(&rack, +1)` on NEXT, and `rack_spend` on each trigger pull (true: it ran out, the fallback is in hand).

**Marked scores** (0.18). One table for every way of playing, with a note on the runs played with help: name two
functions in `game/game_info.h`. `#define GAME_SCORE_MARK my_score_mark` takes `(const World *w)` when a run enters a
table and returns its mark, a number 0..99 (0: none), stored with the entry (`ScoreEntry.mark`, the fifth number of its
line in scores.cfg; older files read as 0). `#define GAME_SCORE_MARK_WORD my_score_mark_word` takes a mark and returns
the word the high-score table prints, smaller, after the craft's name (or NULL for none). Neon Skimmer marks runs
flown on its ASSISTED and STEADY piloting (`game/options.c`); the mark is the most helpful option flown at any tick of
the run, so switching back to the plain option for the end does not clear it.

**A craft opened by an achievement.** The engine opens a craft when an event earns it (`ship_unlocked_by`, remembered in
the save file). A game that would rather say "the achievement `first_boss` opens this one" names a function in
`game/game_info.h` (`#define GAME_SHIP_ACHIEVEMENT my_ship_achievement`) taking the craft's number and returning the
achievement's id, or NULL for none: the craft is open from the moment that achievement is unlocked, and
`ship_unlocked_by` can simply return false. Neon Bulwark does it (`game/ship.c`), which is also how its players kept
the ships they had earned before the game moved to the engine.

**A campaign** (engine 0.17). Add a fourth line to `game/modes.def`, `GAME_MODE(CAMPAIGN, "CAMPAIGN", "...")`: the
launch screen offers it, it has its own score tables, and `World.mode` is `MODE_CAMPAIGN`. The missions are the game's
(a list such as `game/missions.def`, a briefing drawn by its `world_draw`, the goals judged in its `world_update`).
To remember which missions are won, emit an event when one is (its value can carry the mission's number and score)
and count it with RECORDS: `game/stats.def` lines whose label is `""` (`STAT_BEST` keeps the best), saved in
`stats.cfg` but never shown. Name a function in `game/game_info.h` (`#define GAME_READ_STATS my_read_stats`, taking
`(struct World *w, const struct Stats *stats)`): the engine calls it after `world_start` in every played game, and it
copies the records into the World. A cheated run emits nothing that counts, so a cheat opens nothing. Neon Skimmer's
`game/campaign.c` is the worked example.

**A text file of your own** (`systems/lineparse.h`: levels, waves, rooms). `lineparse_init(&lp, error, sizeof error)`;
`while (!lp.failed && lineparse_next_line(&lp, &at, line, sizeof line, &too_long))`, then cut the line with
`lineparse_word` and lists with `lineparse_item`, read numbers with `lineparse_whole` / `lineparse_decimal` and words
with `lineparse_key`, and report with `return lineparse_fail(&lp, "...", ...)`: the error reads "line 12: ...". The
grammar is yours.

**Small shared helpers: use them instead of writing your own.** Each is one include; all are pure functions or plain data,
with nothing to set up or free.
- *A repeatable "random" number for looks-only things* (where a star sits, a firefly's speed): `hash_01(i, channel)`, 0..1
  (`core/hash.h`; `parallax_hash01` is the same). A game that already places things with another hash keeps it: Neon
  Bulwark's is `hash_mix_u32` / `hash_mix01`, Neon Skimmer's grid hash `hash_lattice01(seed, salt, i, j)`.
- *Smooth noise on a grid that wraps* (a height map, where forests grow): `noise_wrap_fractal(seed, octaves, base_period,
  roughness, size, i, j)` for land, `noise_wrap(seed, salt, period, size, i, j)` for one layer (`core/noise.h`; `size` a
  power of two).
- *Easing:* `smoothstepf(t)` (an S-curve, 0..1 in, 0..1 out: clamp first), `approachf(from, to, step)`, and
  `x += (target - x) * ease_share(rate, dt)` for something that follows and catches up (`core/math.h`).
- *A world that wraps round* (`physics/wrap.h`): `wrap_floor` to put a place back inside, `wrap_once` for a mover and its
  last place, `wrap_delta_round` for the short way from a to b, `wrap_near_round_xz` for the copy of a thing nearest the
  camera (draw and aim at that one), `wrap_int_pow2` / `wrap_int_delta_pow2` for grid cells. A game moving its own copies
  in picks the function with ITS formula (the header lists them), so its numbers stay the same.
- *Circles of straight pieces* (`render/neon.h`): `neon_ring` (and `neon_ring_plain`, not brightened), `neon_ngon` (a
  hexagon, a turning star), `neon_arc` (a timer ring that drains from the top), `neon_dome` (a half or whole blast).
  `color_lerp(a, b, t)` blends two colours (`render/color.h`).
- *The large HUD:* draw HUD text at `hud_size(r, size, tune.hud_large_scale)`; a piece that should grow away from an edge
  goes to `hud_grow(v, edge, hud_size_scale(r, tune.hud_large_scale))` (`ui/hud.h`).
- *A bar for a share* (health, fuel, a boss): a `HudBarStyle` (fill, optional box under it, optional frame, an optional low
  colour that blinks, steady with REDUCE FLASHING) and `hud_bar(r, at, width, height, share, time, &style)` (`ui/hud.h`;
  the orbit example's shield and boost).
- *Slots of specials the player cycles through and uses:* `inventory_setup(&inv, 3, true)` (three slots, the first caught
  in hand), `inventory_cycle(&inv, +1 or -1)`, `inventory_selected_item`, `inventory_remove_selected`, and
  `inventory_set_capacity` for an upgrade (`ui/inventory.h`). Without `keep_in_hand` the hand is empty (-1) until chosen.

**The craft, and what the engine reads of them** (`game/ship.h`). The launch screen offers the craft of the game's
`ShipType` list (`SHIP_COUNT` of them, the first always open). The engine reads `ship_def(type)`'s `name`, `about`,
`unlock_text` and `color`, and, for the launch screen's line of numbers, `speed`, `shot_speed` and `extra_shots`
unless the game prints its own line with `GAME_SHIP_STATS`; it calls `ship_unlocked_by` with every event and
`ship_draw` on the menus. The save file keeps the craft earned by POSITION (engine 0.28): `ship_2_unlocked`,
`ship_3_unlocked` and so on, so the craft's names are the game's own and `SHIP_FAST` / `SHIP_HEAVY` are no longer
needed (a game that has them keeps them; they change nothing). A save written before 0.28 has `ship_fast_unlocked` and
`ship_heavy_unlocked`: they are still read, as the second and the third craft.

**How long a save file may grow.** `save.cfg` holds the engine's settings (about 25 lines), one line for each craft
after the first, the controls' version, five lines for each action (two keys, two pad buttons, a mouse button) and one
for each of the game's settings. A line is at most 64 bytes, so a game with 20 actions writes about 3 KB.
`SAVE_TEXT_MAX` (`systems/save.h`) is the most `save_format` can write for the game's own lists, worked out when it is
compiled: the engine's writer and its tests use a buffer that big, so a game may add actions freely (and a test of a
game's own that formats a save should do the same: `static char text[SAVE_TEXT_MAX];`).

**Streamed pictures by what is on screen.** A game with `GAME_ART_STREAMED` pictures names `GAME_ART_WANTED_ON` in
`game/game_info.h` (`int my_art_wanted(const World *w, const ScreenView *view, ArtId *want, int max)`) and is told each
frame what the screens show (`states/state.h`): `game_shown` (play or the demo is drawn, under the pause menu too),
`game_waiting` (a game is on the stack even when covered: paused under SETTINGS or the name entry), `backdrop_shown` (the
menus' backdrop is drawn), `title_loop_shown` (the title's picture is drawn), and the `top`, `bottom` and `shown` screens.
Every picture left out of the list is let go, so keep a wave's background while `game_waiting`, not only while
`game_shown`: otherwise opening SETTINGS from the pause menu drops it and it loads again on the way back.
```c
int my_art_wanted(const World *w, const ScreenView *view, ArtId *want, int max)
{
    int n = 0;
    if (view->game_waiting && n < max) want[n++] = art_background(w->wave);   /* kept under SETTINGS too */
    if (view->backdrop_shown && n < max) want[n++] = ART_MENU_SKY;
    return n;
}
```
The older `GAME_ART_WANTED(world, in_menus, ...)` still works (`in_menus` is `title_loop_shown`); a game names one of the two.

**A one-time step at start-up.** `GAME_STARTED_UP` names `void my_started_up(const char *save_folder)`, called once by
`app_init` after the window opens and before the engine reads `save.cfg`, `scores.cfg`, `stats.cfg` and
`achievements.cfg`. `save_folder` is the game's pref folder, ending in `/` (borrowed for the call), or NULL in an
unattended run (a snapshot, a benchmark, `--check`: no player file is written) or when SDL has none. This is where a game
brings over files from an older version of itself: the saves of the folder it used before it was renamed, or old best
scores turned into `scores.cfg` lines. Files written there are read as the game's own a moment later. Copy, never move:
a player who goes back to the old version keeps its files.

**The Daily run's day.** The Daily's date (`app_today`) is UTC's by default, so the run turns over for everyone at the
same moment and the screens say `UTC` beside the date. A game that shipped with local days writes
`#define GAME_DAILY_LOCAL_DAY 1` in `game/game_info.h`: the day is then the player's own date, and the screens print the
date alone. `game_mode_daily_date(time, local)` (`core/game_mode.h`) is the conversion, for a test of the game's own.
