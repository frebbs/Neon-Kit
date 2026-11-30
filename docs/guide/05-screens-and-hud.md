# The screens round the game, and the HUD

Part of the guide to making a game on Neon Kit: [the contents](../MAKING_A_GAME.md). For every kind of game. The menus, the screens and the HUD. (The map and the radar are in [3D recipes](07-3d-recipes.md); the large HUD, a
bar for a share and the inventory row in [the shared helpers](03-rules-and-lists.md).)

**The HUD somewhere else.** `hud_text(r, anchor, margin_x, margin_y, line, text, size, colour)` with one of nine anchors. Keep the
anchors as whole numbers in the tuning file (`hud_score_anchor = 6`) and the HUD moves without a change to the code.

**The menus' backdrop of drifting lights.** `render/backdrop_lights.h` draws rising motes, blinking fireflies and falling
spores, all from the clock. A game's `backdrop_draw` fills a `BackdropLights` style (start from
`backdrop_lights_default()`, set its counts, colours and numbers, from `tune.*` to keep them tunable) and calls
`backdrop_lights_draw`: `sample/game/backdrop.c` is the whole of it. A game with a light of its own calls
`backdrop_lights_motes`, `_spores` and `_fireflies` and draws its own between them, at `backdrop_lights_time(tick, alpha)`.

**The performance overlay, and lines of your own** (engine 0.32, `ui/perf_overlay.h`). F12 in every build (or SETTINGS:
PERFORMANCE; `NEON_PERF=1` for a snapshot run) shows a panel over everything: fps, the average and p99 frame over the
last second, the CPU's own time, the swapchain and pacer waits, the cap and how it is kept, the depth pass's vertices,
instances and lights, and a graph of the last 240 frames with 16.7 ms and the cap marked; `NEON_PERF_LOG=1` writes the
summary to the log once a second. SDL3's GPU API has no timestamp queries, so the GPU's own time is shown only with
`NEON_PERF_GPU=1`: each frame then waits for its GPU work right after submitting it (a fence), so CPU and GPU no longer
overlap and the fps is lower than in play; without it the swapchain wait is the hint. It costs about 0.013 ms of CPU a frame while shown and nothing hidden. To add numbers
of your own (live walkers, cars on the roads), name a function in `game/game_info.h`:
```c
#define GAME_PERF_LINES my_perf_lines   /* int my_perf_lines(const World *w, char lines[][PERF_LINE_LEN], int max); */
```
It writes up to `max` lines (about 46 characters fit; the font's characters only) and returns how many; it is called
twice a second while the overlay shows, never otherwise. F12 cannot be bound to an action.

**Words on screen.** The vector font has only `A-Z 0-9 - + . : ! < > / %` and space. Each example's tests check its texts.

**The screens' colours: a theme** (`ui/theme.h`, engine 0.28). The title, the menus, the launch, settings, controls,
achievements, high-score, name-entry, pause and how-to-play screens, the DEMO label and the achievement toast take their
colours from one `UiTheme`, by role: `heading` (the logo, the headings, the toast's frame), `subtitle`, `hint`,
`item` and `selected` (a menu's rows), `value`, `bar_off`, `text`, `row`, `empty`, `best`, `warning`, `done`,
`locked`, `letter`, `slot` and `panel`. The defaults are the engine's magenta and cyan. For a game's own look, name a
function in `game/game_info.h` and change only the roles it wants:
```c
/* game/game_info.h */
#define GAME_UI_THEME my_ui_theme
struct UiTheme;
void my_ui_theme(struct UiTheme *theme);

/* game/menus.c */
#include "ui/theme.h"
void my_ui_theme(UiTheme *theme)
{
    theme->heading  = (Color){ 1.0f, 0.55f, 0.15f, 1.0f };   /* amber headings and logo */
    theme->selected = (Color){ 1.0f, 0.8f, 0.3f, 1.0f };
}
```
The engine fills the theme with the defaults and calls the function once, before the first screen is drawn.
`ui_theme()` gives the theme in use to a game's own screens too (its backdrop, its HUD), so they match.
