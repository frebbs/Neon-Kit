/* =============================================================================
 * game/world.h: one play session of the ARENA game (all the state of a game
 * in progress)
 *
 * The arena is an empty field and one figure: a stick man with a gun. He
 * walks in any direction over the whole screen, the gun points the way he
 * is walking, and FIRE shoots that way. There is nothing to shoot yet:
 * enemies and objects come later. The screens and the HUD are the engine's
 * and the sample game's, unchanged.
 *
 * The World is plain data plus the rules that change it. It never draws
 * during an update and never touches the window, so the tests can run whole
 * games headless, fast and repeatably (same seed + same inputs = same game).
 *
 * THE CONTRACT WITH THE ENGINE is the same as the sample game's (see
 * ARCHITECTURE.md): the fields and functions marked "engine" below.
 *
 * Ownership: the World holds no pointers it owns. Everything is embedded
 * (fixed-size arrays with 'active' flags instead of malloc), so a World can
 * be copied, reset with world_start, or thrown away without any clean-up.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "core/events.h"
#include "core/math.h"
#include "core/rng.h"
#include "input/input.h"
#include "render/particle.h"
#include "render/renderer.h"
#include "game/art.h"
#include "game/difficulty.h"
#include "game/mode.h"
#include "game/ship.h"

/* engine: the screens ask for PHASE_PLAYING (play time counts) and
 * PHASE_GAME_OVER (the score tables, "play again"). */
typedef enum WorldPhase {
    PHASE_WAVE_INTRO,   /* "WAVE n / GET READY": the figure can already move and fire */
    PHASE_PLAYING,
    PHASE_WAVE_CLEAR,   /* (not reached yet: nothing ends a wave in an empty arena) */
    PHASE_GAME_OVER,    /* (not reached yet: nothing can hurt the figure) */
} WorldPhase;

/* engine: everything needed to start a game. Filled in by the App (or a test). */
typedef struct GameSetup {
    GameMode   mode;
    Difficulty difficulty;
    Uint64     seed;            /* the same seed always plays the same game */
    bool       infinite_lives;  /* dev cheat: the run is marked cheated */
    bool       demo;            /* attract mode: nothing counts */
    int        speed_percent;   /* the game speed setting (100 / 85 / 70); 0 = 100 */
    ShipType   ship;            /* the figure played (game/ship.h); 0 = the balanced one */
    bool       cheat_ship;      /* that figure is only open thanks to the dev cheat: the run is marked cheated */
} GameSetup;

/* The shot pool's size. An 'enum' constant (not #define) so the debugger knows its name. */
enum { SHOT_MAX = 16 };

typedef struct Shot {
    Vec2 pos, prev_pos;    /* prev_pos: where it was last tick (for smooth drawing) */
    Vec2 dir;              /* which way it flies, length 1 */
    bool active;
} Shot;

typedef struct Player {
    Vec2  pos, prev_pos;   /* the middle of the figure */
    Vec2  aim;             /* where the gun points, length 1: the way he last walked */
    bool  alive;
    bool  moving;          /* walked this tick (drawing: the legs swing) */
    float invuln;          /* seconds of invulnerability left (after a respawn; unused until something can hurt him) */
    float fire_cooldown;   /* seconds until the next shot may leave */
    float stride;          /* radians: how far through a step the legs are (grows with the distance walked) */
} Player;

typedef struct World {
    GameSetup  setup;           /* engine: how this game was started ("play again" reuses it) */
    GameMode   mode;            /* engine */
    Difficulty difficulty;      /* engine */
    ShipType   ship;            /* engine: the figure played */
    Uint64     seed;
    Rng        rng;             /* the rules' randomness (seeded from 'seed'; nothing draws from it yet) */

    WorldPhase phase;           /* engine */
    float      phase_time;      /* engine: seconds in the current phase */
    float      time;            /* seconds since the game started (for animation) */

    int        wave;            /* engine */
    int        score;           /* engine */
    int        lives;           /* engine */
    int        hi_score;        /* engine: the table's best, shown in the HUD (set by the App) */

    bool       cheated;              /* engine: a dev cheat was used: nothing counts */
    bool       cheat_infinite_lives;
    bool       cheat_immortal;       /* engine: nothing can hurt the figure (dev cheat) */
    bool       demo;                 /* engine */
    int        speed_percent;        /* engine: < 100: a slowed game, no hi-score (accessibility) */
    float      shake_strength;       /* engine: 0..1 from the settings (accessibility) */
    float      trauma;               /* 0..1 screen shake, decaying */

    Player     player;
    Shot       shots[SHOT_MAX];

    ParticleSystem particles;   /* effects only: never read by the rules */
    EventQueue     events;      /* engine: this tick's events; the App dispatches them */
} World;

/* ---- engine: the functions the engine calls ------------------------------ */

/* Starts a fresh game at wave 1's intro, the figure in the middle of the
 * screen. Emits EVT_GAME_STARTED and EVT_WAVE_STARTED. 'setup' is only read
 * (and copied): it may even point at w->setup itself. */
void world_start(World *w, const GameSetup *setup);

/* One fixed tick (dt is always GAME_TICK_DT). The events queue is cleared
 * at the start of every update, so it holds only this tick's events. */
void world_update(World *w, const Input *in, float dt);

/* Draws the field and the HUD (world_draw.c). 'alpha' (0..1) interpolates
 * between the last two ticks. 'art' may be NULL (vector shapes only). */
void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha);

/* True if this run may enter the high-score tables: no cheat, full speed,
 * not the demo. */
bool world_hiscore_counts(const World *w);

/* The accessibility game speed (100 / 85 / 70 %): below 100 marks the run. */
void world_set_speed(World *w, int percent);

/* How intense the adaptive music should be, 0 (calm) .. 1 (full). */
float world_music_intensity(const World *w);

/* Auto-fire (accessibility): holds FIRE in the given input copy. */
void world_apply_autofire(const World *w, Input *in);

/* Dev cheats (Debug builds bind keys to them; the tests call them directly).
 * Each marks the run cheated. */
void world_cheat_set_infinite_lives(World *w, bool on);
void world_cheat_set_immortal(World *w, bool on);
void world_cheat_skip_wave(World *w);               /* straight to the next wave's intro */
void world_cheat_clear_wave(World *w);              /* (nothing to clear yet: it only marks the run) */

/* ---- the game's own (drawing, the demo bot and the tests use these) ------- */

/* How tall the figure played is, in game units. */
float world_player_height(const World *w);

/* How many shots the figure played may have in flight at once. */
int world_shot_limit(const World *w);

/* How many shots are in flight now. */
int world_shots_active(const World *w);
