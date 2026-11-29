/* =============================================================================
 * game/world.h: one play session of this game (all the state of a game in
 * progress)
 *
 * A top-down shooter in one walled room bigger than the screen: the player
 * walks (the walls stop him and he slides along them), aims with the mouse
 * or the way he moves, and fires; enemies come through gates in the walls,
 * wave by wave, and walk at him. One touching him costs a life.
 *
 * The World is plain data plus the rules that change it (world.c). It never
 * draws during an update and never touches the window, so the tests can run
 * whole games headless, fast and repeatably (same seed + same inputs = same
 * game). Drawing is world_draw.c, which only reads it.
 *
 * THE CONTRACT WITH THE ENGINE. The engine's screens (src/states) and the
 * App (src/core/app.c) use only what is marked "kit" below. Everything else
 * is this game's own business. ARCHITECTURE.md has the whole contract.
 *
 * Ownership: the World holds no pointers it owns. Everything is embedded
 * (fixed-size arrays with 'active' flags instead of malloc), so a World can
 * be copied, reset with world_start, or thrown away without any clean-up.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "core/difficulty.h"
#include "core/events.h"
#include "core/game_mode.h"
#include "core/math.h"
#include "core/rng.h"
#include "input/input.h"
#include "physics/flow.h"      /* FlowField: the way to the player round the walls */
#include "physics/shots2d.h"   /* Shots2D: the pool of the player's shots */
#include "physics/tilemap.h"   /* Tilemap: the room, written as text */
#include "render/art.h"
#include "render/camera.h"     /* Camera: the room is bigger than the screen */
#include "render/particle.h"
#include "render/renderer.h"
#include "render/shake.h"      /* Shake: screen shake from trauma */
#include "systems/run.h"       /* RunCombo: the points multiplier */
#include "game/ship.h"

/* kit: the screens ask for PHASE_PLAYING (play time counts) and
 * PHASE_GAME_OVER (the score tables, "play again"). */
typedef enum WorldPhase {
    PHASE_WAVE_INTRO,   /* "WAVE n / GET READY": the player can move and fire, no enemies yet */
    PHASE_PLAYING,
    PHASE_WAVE_CLEAR,   /* every enemy gone: a short breath before the next wave */
    PHASE_GAME_OVER,
} WorldPhase;

/* kit: everything needed to start a game. Filled in by the App (or a test). */
typedef struct GameSetup {
    GameMode   mode;
    Difficulty difficulty;
    Uint64     seed;            /* the same seed always plays the same game */
    bool       infinite_lives;  /* dev cheat: the run is marked cheated */
    bool       demo;            /* attract mode: nothing counts */
    int        speed_percent;   /* the game speed setting (100 / 85 / 70); 0 = 100 */
    ShipType   ship;            /* the craft chosen on the launch screen (game/ship.h) */
    bool       cheat_ship;      /* that craft is only open thanks to the dev cheat */
} GameSetup;

/* The pools' sizes. 'enum' constants (not #define) so the debugger knows
 * their names. They are capacities, not tuning: the tuning file says how
 * many a wave brings, up to these. */
enum { ENEMY_MAX = 48, GATE_MAX = 12 };

/* YOUR GAME: your enemies. This one walks at the player, round the walls. */
typedef struct Enemy {
    Vec2  pos, prev_pos;   /* prev_pos: where it was last tick (for smooth drawing) */
    float speed;           /* units per second */
    int   hp;              /* hits left */
    float flash;           /* seconds of the white "hit" flash left (drawing only) */
    bool  active;
} Enemy;

typedef struct Player {
    Vec2  pos, prev_pos;
    Vec2  aim;             /* the way the gun points (length 1) */
    Vec2  cursor;          /* where the mouse points, in the room */
    float mouse_idle;      /* seconds since the mouse was last moved or clicked */
    bool  mouse_aim;       /* the mouse is in use: he aims at the cursor */
    bool  alive;
    float invuln;          /* seconds of invulnerability left (after a respawn) */
    float dead_time;       /* seconds since he was hit (while !alive) */
    float fire_cooldown;   /* seconds until the next shot may leave */
} Player;

typedef struct World {
    GameSetup  setup;           /* kit: how this game was started ("play again" reuses it) */
    GameMode   mode;            /* kit */
    Difficulty difficulty;      /* kit */
    ShipType   ship;            /* kit */
    Uint64     seed;
    Rng        rng;             /* the rules' randomness (seeded from 'seed') */

    WorldPhase phase;           /* kit */
    float      phase_time;      /* kit: seconds in the current phase */
    float      time;            /* seconds since the game started (for animation) */

    int        wave;            /* kit */
    int        score;           /* kit */
    int        lives;           /* kit */
    int        hi_score;        /* kit: the table's best, shown in the HUD (set by the App) */
    int        next_extra_life; /* the score that earns the next life (systems/run.h) */
    bool       wave_life_lost;  /* a life was lost this wave (the "flawless" flag) */
    int        wave_misses;     /* shots that hit nothing this wave (the "perfect" flag) */
    RunCombo   combo;           /* the multiplier for enemy points (systems/run.h) */

    bool       cheated;              /* kit: a dev cheat was used: nothing counts */
    bool       cheat_infinite_lives;
    bool       cheat_immortal;       /* kit: nothing can hurt the player (dev cheat) */
    bool       demo;                 /* kit */
    int        speed_percent;        /* kit: < 100: a slowed game, no hi-score (accessibility) */
    float      shake_strength;       /* kit: 0..1 from the settings (accessibility) */
    Shake      shake;                /* screen shake: its trauma (render/shake.h) */

    Tilemap    room;            /* the walls (physics/tilemap.h); 'E' cells are the gates */
    Vec2       gates[GATE_MAX]; /* where enemies come in (the middles of the 'E' cells) */
    int        gate_count;
    FlowField  flow;            /* the way to the player from every cell (physics/flow.h), built when he changes cell */
    Camera     camera;          /* follows the player, kept inside the room (render/camera.h) */

    Player     player;
    Shots2D    shots;           /* the player's shots (physics/shots2d.h) */
    Enemy      enemies[ENEMY_MAX];
    int        enemies_to_spawn;   /* enemies of this wave that have not come in yet */
    float      spawn_timer;        /* seconds until the next one comes in */

    ParticleSystem particles;   /* effects only: never read by the rules */
    EventQueue     events;      /* kit: this tick's events; the App dispatches them */
} World;

/* ---- kit: the functions the engine calls -------------------------------- */

/* Starts a fresh game at wave 1's intro. Emits EVT_GAME_STARTED and
 * EVT_WAVE_STARTED. 'setup' is only read (and copied): it may even point at
 * w->setup itself. */
void world_start(World *w, const GameSetup *setup);

/* One fixed tick (dt is always GAME_TICK_DT). The events queue is cleared
 * at the start of every update, so it holds only this tick's events. */
void world_update(World *w, const Input *in, float dt);

/* Draws the room and the HUD (world_draw.c). 'alpha' (0..1) interpolates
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
 * Each marks the run cheated: it never enters the tables or counts for
 * achievements. */
void world_cheat_set_infinite_lives(World *w, bool on);
void world_cheat_set_immortal(World *w, bool on);
void world_cheat_skip_wave(World *w);    /* straight to the next wave's intro */
void world_cheat_clear_wave(World *w);   /* every enemy gone: the wave ends */

/* ---- this game's own (the HUD, the demo bot and the tests use these) ---- */

/* How many enemies wave 'wave' brings. */
int world_wave_enemies(int wave);

/* How many enemies are in the room now. */
int world_enemies_alive(const World *w);
