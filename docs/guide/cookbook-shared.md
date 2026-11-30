# Cookbook: what every game has

Part of the guide to making a game on Neon Kit: [the contents](../MAKING_A_GAME.md). Recipes for every kind of game,
2D, projected or depth: the lists a game hands the engine (its events, sounds, stats, numbers, actions, settings and
names), the run's rules, the World's contract with the engine, the demo bot and the tests. Every starter
([`starters/2d/`](../../starters/2d/), [`starters/projected/`](../../starters/projected/), [`starters/depth/`](../../starters/depth/)) has each of these in its smallest form; the snippets below
are copied from the example games and checked by `tools/check_docs.py`. The details are in [the rules, the lists and
the numbers](03-rules-and-lists.md), [controls and settings](04-controls-and-settings.md), [the screens and the
HUD](05-screens-and-hud.md) and [testing](08-testing.md). The cookbooks for each kind: [2D](cookbook-2d.md), [3D
projected](cookbook-projected.md), [3D depth](cookbook-depth.md).

## I want ... (the table)
| I want | Header or list | Functions, types and macros | Where a game does it |
|---|---|---|---|
| the engine to run my rules | `game/world.h` (the contract) | `world_start`, `world_update`, `world_draw`, `GameSetup`, `WorldPhase` | `halls/game/world.h` |
| an event of my own | `game/events.def`, `core/events.h` | `GAME_EVENT`, `GameEvent`, `events_push`, `events_clear` | `sample/game/events.def`, `sample/game/world.c` |
| a sound for an event | `game/sounds.def`, `audio/sfx.h` | `GAME_EVENT_SOUND`, `SfxId` | `sample/game/sounds.def` |
| a sound of my own, designed as data | `game/sfx.def`, `audio/sfx.h` | `GAME_SFX`, `GAME_SFX_IMPORTANT` | [rules and lists](03-rules-and-lists.md) |
| a sound that depends on the event | `game/game_info.h` | `GAME_SOUND_FOR_EVENT` | [rules and lists](03-rules-and-lists.md) |
| a tuned number | `game/tuning_list.h`, `data/tuning.cfg`, `core/tuning.h` | `TF`, `TI`, `TFA`, `TIA`, `tune.name` | `sample/game/tuning_list.h` |
| a lifetime stat | `game/stats.def`, `systems/stats.h` | `GAME_STAT`, `STAT_ADD`, `STAT_BEST` | `sample/game/stats.def` |
| an achievement | `data/achievements.txt` | `[id]`, `event`, `count`, filters | `sample/data/achievements.txt` |
| score, extra lives and a combo | `systems/run.h` | `run_points`, `run_lives_due`, `run_life_won`, `run_combo_hit`, `run_combo_tick` | `sample/game/world.c`, `rooms/game/world.c` |
| a cheat that marks the run | `systems/run.h` | `run_cheat_switch`, `run_speed_percent` | `halls/game/world.c` |
| my own actions and keys | `game/actions.def`, `input/input.h` | `GAME_ACTION`, `GAME_AXIS`, `input_down`, `input_pressed`, `input_amount`, `GAME_CONTROLS_VERSION` | `orbit/game/actions.def` |
| my own settings | `game/settings.def`, `systems/save.h` | `GAME_SETTING`, `GAME_APPLY_SETTINGS` | `orbit/game/settings.def`, `orbit/game/world.c` |
| the game's name and save folder | `game/game_info.h` | `GAME_NAME`, `GAME_TAGLINE`, `GAME_WINDOW_NAME`, `GAME_SAVE_ORG`, `GAME_SAVE_APP` | `halls/game/game_info.h` |
| the screens' nouns | `game/game_info.h`, `core/words.h` | `GAME_WORD_WAVE`, `GAME_WORD_WAVES`, `GAME_WORD_CRAFT` | `halls/game/game_info.h` |
| the screens' colours | `game/game_info.h`, `ui/theme.h` | `GAME_UI_THEME`, `UiTheme`, `ui_theme_defaults` | [screens and HUD](05-screens-and-hud.md) |
| the craft the player chooses | `game/ship.h` | `ShipType`, `SHIP_COUNT`, `ShipDef`, `ship_def`, `ship_unlocked_by`, `ship_draw` | `sample/game/ship.h` |
| HOW TO PLAY | `states/howto.h`, `game/game_info.h` | `HowtoPage`, `game_howto_pages`, `HOWTO_KEYS_OF`, `GAME_HOWTO_PICTURE` | `sample/game/howto_pages.c` |
| pictures with a vector fallback | `game/art.def`, `render/art.h` | `GAME_ART`, `art_get` | `sample/game/art.def` |
| music | `game/music.def` | `GAME_MUSIC`, `GAME_MUSIC_WANTED` | `src/defaults/game/music.def` |
| a text file of my own | `systems/lineparse.h` | `lineparse_init`, `lineparse_next_line`, `lineparse_word`, `lineparse_whole`, `lineparse_decimal` | [rules and lists](03-rules-and-lists.md) |
| a test of the rules | `tests/test_common.h` | `CHECK`, `REQUIRE` (check, then leave the test), `start_game`, `run_ticks`, `saw_event` | `sample/tests/test_sample.c` |
| a Debug scene to look at | `game/game_info.h` | `GAME_DEV_SCENE` | `halls/game/dev.c`; each starter's `game/dev.c` (`NEON_GAME_VIEW`) |

## The World and the engine
The engine calls a handful of functions a game's `game/world.h` declares; ARCHITECTURE.md lists the contract, and the
fields marked `kit` are the ones the engine reads. `world_update` is the rules (no drawing, no sound, no clock);
`world_draw` only reads the World (`const`) and draws it, `alpha` of the way to the next tick.
<!-- from: halls/game/world.h -->
```c
/* ---- kit ---------------------------------------------------------------------- */

void  world_start(World *w, const GameSetup *setup);
void  world_update(World *w, const Input *in, float dt);
void  world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha);   /* world_draw.c */
bool  world_hiscore_counts(const World *w);
void  world_set_speed(World *w, int percent);
float world_music_intensity(const World *w);
void  world_apply_autofire(const World *w, Input *in);
void  world_cheat_set_infinite_lives(World *w, bool on);
void  world_cheat_set_immortal(World *w, bool on);
void  world_cheat_skip_wave(World *w);
void  world_cheat_clear_wave(World *w);
```

## An event
A game's own events are one line each in `game/events.def`, an X-macro list the engine includes (so it has no
`#pragma once`). Each says what its `value` means.
<!-- from: halls/game/events.def -->
```c
GAME_EVENT(WALKER_DOWN,    "walker_down")     /* a walker was killed; value = its kind (0 a shambler, 1 a hound) */
GAME_EVENT(WALKER_SPOTTED, "walker_spotted")  /* a walker saw the player and gives chase; value = its kind */
GAME_EVENT(WALKER_SWING,   "walker_swing")    /* a walker began a blow; value = its kind */
GAME_EVENT(PICKUP_TAKEN,   "pickup_taken")    /* health or ammo was picked up; value = 0 health, 1 ammo */
GAME_EVENT(KEY_TAKEN,      "key_taken")       /* the keycard was picked up; value = its kind */
GAME_EVENT(DOOR_OPENED,    "door_opened")     /* a door began to open; value = its key (0: a plain door) */
GAME_EVENT(DOOR_LOCKED,    "door_locked")     /* the player came to a locked door without its key; value = the key */
GAME_EVENT(BARREL_BLAST,   "barrel_blast")    /* a barrel went off; value = metres from the player */
```

The rules emit an event with the snapshot every event carries (wave, lives, score, difficulty...), which achievements and
stats filter on:
<!-- from: sample/game/world.c -->
```c
static void emit(World *w, EventType type, int value, float x)
{
    GameEvent e = {
        .type = type, .value = value, .x = x,
        .wave = w->wave, .lives = w->lives, .score = w->score,
        .difficulty = (int)w->difficulty, .mode = (int)w->mode,
        .flawless = !w->wave_life_lost, .perfect = w->wave_misses == 0,
        .cheated = w->cheated || w->demo,
    };
    events_push(&w->events, &e);
}
```

## A sound for an event
`game/sounds.def` says which sound each of the game's events plays and how loud. The sounds are the engine's
(`audio/sfx.h`) and the game's own (`game/sfx.def`: each designed as numbers, `GAME_SFX(ID, "name", { design })`). An
event with no row is silent.
<!-- from: sample/game/sounds.def -->
```c
GAME_EVENT_SOUND(POD_SHOT, POP, 0.9f)
```

A game's own sound, as the engine's header shows it:
<!-- from: src/audio/sfx.h -->
```c
    /* The GAME's own sounds follow (optional: game/sfx.def). Each line
     *
     *     GAME_SFX(LASER, "laser", { .layer_count = 1, .layers = { { WAVE_SQUARE, 900.0f, 200.0f, ... } } })
     *
     * becomes SFX_LASER here, a name for tools ("laser"), and its design:
     * an SfxDef written out as data (audio/sfx_internal.h says what the
     * numbers are). A line GAME_SFX_IMPORTANT(LASER) marks one that must
     * never be dropped when many sounds play at once. */
```

## A tuned number
Every number a designer would change goes in `game/tuning_list.h` (its name, its range, what it means) and
`data/tuning.cfg` (its value); the build bakes the file in and stops if one is missing or out of range. The code reads
`tune.name`. A Debug build re-reads the file with F7.
<!-- from: sample/game/tuning_list.h -->
```c
TSECTION("Game flow and scoring")
TF(wave_intro_time, 0.0f, 7.2f,
   "seconds of WAVE n / GET READY before the wave starts")
TF(combo_window, 0.0f, 10.0f,
   "seconds after shooting a pod in which the next one raises the combo")
TI(combo_max, 1, 99,
   "highest combo multiplier (pod and head points are multiplied by it)")
TI(wave_clear_bonus, 0, 100000,
   "points for clearing a wave, times the wave number")
TI(extra_life_every, 0, 10000000,
   "an extra life every this many points (0 = never)")
```

<!-- from: sample/data/tuning.cfg -->
```ini
# ---------------- Game flow and scoring ----------------

# seconds of WAVE n / GET READY before the wave starts
wave_intro_time = 1.8

# seconds after shooting a pod in which the next one raises the combo
combo_window = 1.1

# highest combo multiplier (pod and head points are multiplied by it)
combo_max = 8

# points for clearing a wave, times the wave number
wave_clear_bonus = 100

# an extra life every this many points (0 = never)
extra_life_every = 30000
```

## A lifetime stat
One line in `game/stats.def`: its key in the stats file, its label, whether it adds up or keeps the best, and the event
that changes it.
<!-- from: sample/game/stats.def -->
```c
GAME_STAT(PODS, "pods", "PODS SHOT", STAT_ADD, POD_SHOT, 1)
```

## An achievement
One section in `data/achievements.txt`: a name and a description in the vector font's letters, the event that counts,
how many, and filters. Never rename an id once players have progress.
<!-- from: sample/data/achievements.txt -->
```ini
[first_flight]
name  = FIRST FLIGHT
desc  = START YOUR FIRST GAME
event = game_started

[first_pod]
name  = FIRST POD
desc  = SHOOT A POD
event = pod_shot
icon  = kill
```

## Score, extra lives and a combo
`systems/run.h` has the run's rules every arcade game repeats: points times the difficulty's multiplier, rounded; an
extra life every N points up to a most. They return what changed, so the game emits its own events.
<!-- from: sample/game/world.c -->
```c
static void add_score(World *w, int points, float x)
{
    const int gained = run_points(points, difficulty_profile(w->difficulty)->score_multiplier);
    if (gained <= 0) return;
    w->score += gained;
    emit(w, EVT_SCORE_CHANGED, gained, x);
    for (int due = run_lives_due(w->score, &w->next_extra_life, tune.extra_life_every); due > 0; due--) {
        if (run_life_won(&w->lives, tune.lives_max)) emit(w, EVT_EXTRA_LIFE, 0, x);
    }
}
```

A combo: one more for each quick hit (`run_combo_hit`), back to 1 when too slow (`run_combo_tick`).
<!-- from: rooms/game/world.c -->
```c
static void destroy_enemy(World *w, Enemy *e, bool by_shot)
{
    e->active = false;
    particles_explosion(&w->particles, e->pos, ENEMY_SPARK);
    shake_add(&w->shake, tune.trauma_enemy, 1.0f);
    if (!by_shot) return;
    if (run_combo_hit(&w->combo, tune.combo_window, tune.combo_max)) emit(w, EVT_COMBO_CHANGED, w->combo.level, e->pos.x);
    emit(w, EVT_ENEMY_SHOT, w->combo.level, e->pos.x);
    add_score(w, tune.score_enemy * w->combo.level, e->pos.x);
}
```

## Cheats and slowed runs
A run that was helped never counts for scores or achievements: `run_cheat_switch` sets a cheat and marks the run, and the
World answers `world_hiscore_counts`.
<!-- from: halls/game/world.c -->
```c
bool world_hiscore_counts(const World *w)
{
    return !w->cheated && !w->demo && w->speed_percent >= 100;
}

void world_set_speed(World *w, int percent)
{
    w->speed_percent = run_speed_percent(w->speed_percent, percent);
}

float world_music_intensity(const World *w)
{
    if (w->phase != PHASE_PLAYING) return 0.3f;
    int chasing = 0;
    for (int i = 0; i < WALKERS3_MAX; i++) chasing += w->walkers.items[i].state == WALKER3_CHASE ? 1 : 0;
    return SDL_min(1.0f, 0.4f + 0.2f * (float)chasing);
}

void world_apply_autofire(const World *w, Input *in)
{
    if (w->phase == PHASE_GAME_OVER) return;
    input_autofire(in, ACTION_FIRE, false);
}

void world_cheat_set_infinite_lives(World *w, bool on)
{
    run_cheat_switch(&w->cheat_infinite_lives, &w->cheated, on);
}

void world_cheat_set_immortal(World *w, bool on)
{
    run_cheat_switch(&w->cheat_immortal, &w->cheated, on);
}
```

## Actions and keys
`game/actions.def` lists what the player can do: a save name, the controls screen's words, flags, two keys, two pad
buttons and a mouse button; then the axes, each from two actions and a stick. The engine keeps only pause, the menu keys
and the developer keys. When a default changes after players have saves, raise `GAME_CONTROLS_VERSION`.
<!-- from: orbit/game/actions.def -->
```c
/*          id            save name      words              flags                  key 1                key 2                  pad 1                              pad 2                     mouse */
GAME_ACTION(FIRE,         "fire",        "FIRE",            INPUT_ACTION_CONFIRMS, SDL_SCANCODE_LCTRL,  SDL_SCANCODE_UNKNOWN,  SDL_GAMEPAD_BUTTON_WEST,           INPUT_PAD_NONE,           INPUT_MOUSE_LEFT)
GAME_ACTION(THRUST,       "thrust",      "THRUST",          INPUT_ACTION_MOVES,    SDL_SCANCODE_W,      SDL_SCANCODE_UNKNOWN,  INPUT_PAD_RT,                      INPUT_PAD_NONE,           INPUT_MOUSE_NONE)
GAME_ACTION(BRAKE,        "brake",       "BRAKE",           INPUT_ACTION_MOVES,    SDL_SCANCODE_S,      SDL_SCANCODE_UNKNOWN,  INPUT_PAD_LT,                      INPUT_PAD_NONE,           INPUT_MOUSE_NONE)
GAME_ACTION(SLIDE_LEFT,   "slide_left",  "SLIDE LEFT",      INPUT_ACTION_MOVES,    SDL_SCANCODE_A,      SDL_SCANCODE_UNKNOWN,  SDL_GAMEPAD_BUTTON_DPAD_LEFT,      INPUT_PAD_NONE,           INPUT_MOUSE_NONE)
GAME_ACTION(SLIDE_RIGHT,  "slide_right", "SLIDE RIGHT",     INPUT_ACTION_MOVES,    SDL_SCANCODE_D,      SDL_SCANCODE_UNKNOWN,  SDL_GAMEPAD_BUTTON_DPAD_RIGHT,     INPUT_PAD_NONE,           INPUT_MOUSE_NONE)
    ...
/* The axes. The first two are also Input.move_x / move_y: sliding sideways, and thrust (-1) or brake (+1). */
/*        id      negative       positive       stick */
GAME_AXIS(MOVE_X, SLIDE_LEFT,    SLIDE_RIGHT,   INPUT_STICK_LEFT_X)
GAME_AXIS(MOVE_Y, THRUST,        BRAKE,         INPUT_STICK_LEFT_Y)
GAME_AXIS(LOOK_X, TURN_LEFT,     TURN_RIGHT,    INPUT_STICK_RIGHT_X)
GAME_AXIS(LOOK_Y, NOSE_UP,       NOSE_DOWN,     INPUT_STICK_RIGHT_Y)
GAME_AXIS(ROLL,   ROLL_LEFT,     ROLL_RIGHT,    INPUT_STICK_NONE)
```

## A setting of the game's own
`game/settings.def` adds rows to the settings screen (a bar or words for each value), saved as `game_<name>`; the engine
hands the values to the game's `GAME_APPLY_SETTINGS` function after every change and every start of a game.
<!-- from: orbit/game/settings.def -->
```c
/*           id            save name       words           values default  words for each value */
GAME_SETTING(MOUSE_SPEED,  "mouse_speed",  "MOUSE SPEED",  9,     4,       "")
GAME_SETTING(INVERT,       "invert",       "INVERT PITCH", 2,     0,       "OFF|ON")
GAME_SETTING(VIEW,         "view",         "VIEW",         2,     0,       "CHASE|COCKPIT")
GAME_SETTING(AIM_HELP,     "aim_help",     "AIM HELP",     2,     0,       "ON|OFF")
```

<!-- from: orbit/game/world.c -->
```c
void orbit_apply_settings(World *w, const int *values)
{
    /* MOUSE SPEED's bar of 9 steps: 0.4x .. 2.0x, step 4 (the default) is 1x. */
    w->mouse_speed = 0.4f + 0.15f * (float)values[GAME_SETTING_MOUSE_SPEED];
    w->invert_pitch = values[GAME_SETTING_INVERT] == 1;
    w->cockpit = values[GAME_SETTING_VIEW] == 1;
    w->aim_help = values[GAME_SETTING_AIM_HELP] == 0;
}
```

## The game's names and hooks
`game/game_info.h` names the game, its window and its save folder, and the hooks: functions of the game's own that the
engine calls when they are named here. **Every game needs its own `GAME_SAVE_ORG` and `GAME_SAVE_APP`**: two games with
the same names overwrite each other's saves.
<!-- from: halls/game/game_info.h -->
```c
#define GAME_NAME         "NEON HALLS"                 /* the logo on the title screen (the vector font) */
#define GAME_TAGLINE      "FIND THE KEY. FIND THE WAY OUT"
#define GAME_WINDOW_NAME  "Neon Halls"
#define GAME_SAVE_ORG     "neonkit"
#define GAME_SAVE_APP     "neon-halls"                 /* ~/.local/share/neonkit/neon-halls/ */
#define GAME_WORD_CRAFT   "KIT"                        /* the engine's screens: what the player chooses */

/* While a game is played the engine captures the pointer, and the mouse's
 * motion (Input.mouse_dx / mouse_dy) turns the view. */
#define GAME_MOUSE_LOOK   1
```

## The craft the player chooses
`game/ship.h` gives the engine the craft (a ship, a fighter, a kit: `GAME_WORD_CRAFT` names them): how many, a table of
`ShipDef`s, which event opens each, and how to draw one on the launch screen.
<!-- from: sample/game/ship.h -->
```c
typedef enum ShipType {
    SHIP_BALANCED,   /* "THE ARROW" */
    SHIP_FAST,       /* "THE DART" */
    SHIP_HEAVY,      /* "THE WEDGE" */
    SHIP_COUNT
} ShipType;

typedef struct ShipDef {
    const char *name;         /* "THE DART" */
    const char *about;        /* one line for the launch screen */
    const char *unlock_text;  /* how to earn it ("" for the one that is always open) */
    ArtId       art;          /* its sprite */
    Color       color;        /* its neon colour (the vector hull, its name) */
    /* Filled in from the tuning file every time the row is read: */
    float speed;              /* x the plain speed */
    float shot_speed;         /* x the shot's speed (below 1: each shot is in flight longer) */
    float hit_radius;         /* x how near a pod must come to destroy it */
    float draw_scale;         /* x its drawn size */
    int   extra_shots;        /* shots that may be in flight at once, on top of tune.player_shots */
} ShipDef;
```

## HOW TO PLAY
The screen is the engine's; the pages are the game's, a `static const` table returned by `game_howto_pages`.
<!-- from: sample/game/howto_pages.c -->
```c
const HowtoPage *game_howto_pages(int *count)
{
    *count = (int)(sizeof PAGES / sizeof PAGES[0]);   /* bytes of the table / bytes of one page */
    return PAGES;   /* the array's name turns into a pointer to its first page */
}
```

A row whose `icon` is `HOWTO_KEYS_OF(ACTION_X)` is a KEYS row (engine 0.30): it prints the keys bound to that
action now, after any rebinding on the controls screen, with its name (if not `""`) in front. The key column is as wide
as the page's widest key words.
<!-- from: sample/game/howto_pages.c -->
```c
        { HOWTO_KEYS_OF(ACTION_FIRE), WHITE, GOLD, false, "HOLD", "FIRE" },   /* "HOLD LEFT CTRL OR Z", as bound now */
        { HOWTO_KEYS_OF(ACTION_MENU), WHITE, GOLD, false, "", "PAUSE" },
```
A row's picture, while its image is not loaded, is the game's to draw: name a function as `GAME_HOWTO_PICTURE` in
`game/game_info.h` and draw the thing's vector shape there (true: drawn; false: the screen's dot).
<!-- from: sample/game/howto_pages.c -->
```c
bool sample_howto_picture(Renderer *r, const HowtoRow *row, float x, float y, float size, float time)
{
    const Vec2 c = vec2(x, y);
    if (row->icon == ART_SHIP_A) {
        ship_draw(r, NULL, SHIP_BALANCED, c, size * 0.8f, 0.0f, 1.0f);   /* NULL art: the vector hull */
        return true;
    }
    if (row->icon == ART_POD) {
        /* The pod's diamond, as world_draw.c draws it, pulsing gently. */
        const float half = size * 0.4f, pulse = 0.85f + 0.15f * SDL_sinf(time * 5.0f);
        const Vec2 shape[4] = { { 0, -half }, { half * 0.8f, 0 }, { 0, half }, { -half * 0.8f, 0 } };
        neon_poly(r, shape, 4, c, 3.0f, color_scale(row->color, pulse));
        return true;
    }
    return false;
}
```

## Pictures with a vector fallback
`game/art.def` lists the images a game may have; every one is optional. Until its file exists, `art_get` returns NULL and
the thing is drawn as its vector shape ([2D cookbook](cookbook-2d.md), "Drawing with neon lines").
<!-- from: sample/game/art.def -->
```c
GAME_ART(SHIP_A, "assets/sprites/ship_a.png")   /* the three craft (game/ship.h) */
GAME_ART(SHIP_B, "assets/sprites/ship_b.png")
GAME_ART(SHIP_C, "assets/sprites/ship_c.png")
GAME_ART(POD,    "assets/sprites/pod.png")      /* the drifting target */
```

## Music
`game/music.def` lists the tracks (`GAME_MUSIC(ID, "stem")`); a game without it gets the engine's default, one track for
play. `GAME_MUSIC_WANTED` chooses which plays.
<!-- from: src/defaults/game/music.def -->
```c
GAME_MUSIC(GAME, "game")
```

## A text file of the game's own
`systems/lineparse.h` is the pieces of a reader: lines without comments, words, comma items, whole and decimal numbers,
keywords, the first mistake with its line number.
<!-- from: src/systems/lineparse.h -->
```c
/* Copies the next line of the text at '*at' into 'line' ('size' bytes,
 * '\0'-ended), without its '#' comment and its newline (a '\r' stays: words
 * are cut at it), moves '*at' past it and counts it in lp->line. '*too_long'
 * (out) says whether characters were dropped because the line did not fit.
 * False at the end of the text (nothing read). */
bool lineparse_next_line(LineParse *lp, const char **at, char *line, size_t size, bool *too_long);
    ...
/* The next word of '*rest' (spaces, tabs and '\r' between words), cut off
 * with a '\0', or NULL at the end (also when '*rest' is NULL). '*rest' moves
 * on past it: a pointer to a pointer, so this function can move the
 * caller's pointer. The word points into the caller's line. */
char *lineparse_word(char **rest);
    ...
/* The next comma-separated item of '*rest', cut off in place, or NULL at the
 * end (also for an empty rest). After the last item '*rest' is NULL. */
char *lineparse_item(char **rest);
    ...
/* A whole number filling all of 'text', -100000 .. 100000, into '*out'.
 * False (and '*out' untouched) for anything else. */
bool lineparse_whole(const char *text, int *out);
    ...
/* A decimal number filling all of 'text', -1e6 .. 1e6, not NaN, into
 * '*out'. False (and '*out' untouched) for anything else. */
bool lineparse_decimal(const char *text, float *out);
    ...
/* The index of 'word' in the 'count' strings of 'keys' (an array of
 * pointers to constant strings, usually a static const table), or -1. The
 * match is exact: case counts. */
int lineparse_key(const char *word, const char *const *keys, int count);
```

## A test of the rules
A game's test plays its World headless: start a game, fill an `Input` by hand (or from the demo bot), run ticks, check
the state and the events. A World is big, so tests keep it `static`. The same seed and inputs must give the same game:
<!-- from: sample/tests/test_sample.c -->
```c
/* The same seed and the same inputs play the same game. */
static void test_deterministic(void)
{
    static World a, b;
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_HARD, .seed = 4242 };
    world_start(&a, &setup);
    world_start(&b, &setup);
    Input ia, ib;
    memset(&ia, 0, sizeof ia);
    memset(&ib, 0, sizeof ib);
    for (int t = 0; t < GAME_TICK_RATE * 40; t++) {
        demo_bot_input(&a, &ia, (Uint64)t);
        demo_bot_input(&b, &ib, (Uint64)t);
        world_update(&a, &ia, GAME_TICK_DT);
        world_update(&b, &ib, GAME_TICK_DT);
    }
    CHECK(a.score == b.score && a.wave == b.wave && a.lives == b.lives);
    CHECK(a.player.pos.x == b.player.pos.x && world_pods_alive(&a) == world_pods_alive(&b));
    CHECK(a.score > 0);   /* the bot does shoot pods */
}
```

## A Debug scene to look at
A Debug build's `GAME_DEV_SCENE` hook lets an environment variable put the game somewhere worth a snapshot; it marks the
run cheated. Run with `NEON_SCENE=play NEON_SNAP=<dir>/shot NEON_SNAP_AT=4,12` and the variable ([testing](08-testing.md)).
<!-- from: halls/game/dev.c -->
```c
void halls_dev_scene(World *w, int stage)
{
    if (stage != 1) return;
    const char *view = SDL_getenv("NEON_HALLS_VIEW");   /* borrowed: owned by the environment */
    if (view == NULL) return;
    if (SDL_strcmp(view, "store") == 0) {
        put(w, 2.0f, -10.5f, -0.6f, 0.05f);
    } else if (SDL_strcmp(view, "door") == 0) {
        put(w, 0.0f, -2.5f, 0.0f, -0.05f);
    } else if (SDL_strcmp(view, "courtyard") == 0) {
        w->player.keys = keys3_with(w->player.keys, LEVEL_RED_KEY);
        put(w, -1.0f, 3.5f, 0.1f, -0.08f);
    } else if (SDL_strcmp(view, "alcove") == 0) {
        put(w, 6.0f, -6.0f, SDL_PI_F * 0.5f, 0.05f);
    }
}
```
