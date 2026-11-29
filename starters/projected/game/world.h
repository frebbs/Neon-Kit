/* =============================================================================
 * game/world.h: one play session (all the state of a game in progress)
 *
 * The player walks a square field of neon grid between dark pillars, seen
 * through their own eyes. Drones drift in from the edge, bobbing, and close
 * in; a shot brings one down, a touch costs a life. A wave is over when its
 * drones are all down; the game is over when the lives are.
 *
 * The World is plain data plus the rules that change it (world.c). It
 * never draws, plays a sound or reads the clock, so the tests run whole
 * games headless and repeatably (same seed + same inputs = same game).
 * Drawing (scene_draw.c) only reads it.
 *
 * THE CONTRACT WITH THE ENGINE (ARCHITECTURE.md): the functions under
 * "engine:" below, and the fields marked "engine". Everything else is the
 * game's own and may look however the game likes.
 *
 * Axes, as render3d has them: x east, y up, z north; the field's middle is
 * the origin and the ground is y = 0. Units are metres.
 *
 * Ownership: the World holds no pointer it owns. Everything is embedded
 * (fixed arrays with 'active' flags instead of malloc), so a World can be
 * copied, restarted with world_start or dropped without any clean-up. It is
 * big (the effects pool, the event queue), so the App and the tests keep it
 * in static memory, never on the stack.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "core/difficulty.h"
#include "core/events.h"
#include "core/game_mode.h"
#include "core/rng.h"
#include "input/input.h"
#include "physics/collide3d.h"
#include "render/art.h"
#include "render/renderer.h"
#include "render/shake.h"
#include "render3d/particle3d.h"
#include "render3d/view3d.h"
#include "systems/run.h"
#include "game/ship.h"

/* engine: the screens ask for PHASE_PLAYING (play time counts) and
 * PHASE_GAME_OVER (the score tables, "play again"). */
typedef enum WorldPhase {
    PHASE_WAVE_INTRO,   /* "WAVE n": walk and shoot, no drones yet */
    PHASE_PLAYING,
    PHASE_WAVE_CLEAR,   /* every drone down: a breath before the next wave */
    PHASE_GAME_OVER,
} WorldPhase;

/* engine: everything needed to start a game, filled in by the App (or a test). */
typedef struct GameSetup {
    GameMode   mode;
    Difficulty difficulty;
    Uint64     seed;            /* the same seed always plays the same game */
    bool       infinite_lives;  /* dev cheat: the run is marked cheated */
    bool       demo;            /* attract mode: nothing counts */
    int        speed_percent;   /* the game speed setting (100 / 85 / 70); 0 = 100 */
    ShipType   ship;            /* the craft chosen on the launch screen */
    bool       cheat_ship;      /* only open thanks to the dev cheat: the run is marked cheated */
} GameSetup;

/* The pools' sizes: 'enum' constants (not #define), so a debugger knows them. */
enum { SHOT_MAX = 16, DRONE_MAX = 32, PILLAR_MAX = 16 };

/* YOUR GAME: the things in its world, each a struct in a fixed pool. */
typedef struct Shot {
    Vec3  pos, prev_pos, vel;   /* prev_pos: where it was last tick (for smooth drawing) */
    float life;                 /* seconds left before it is spent */
    bool  active;
} Shot;

/* A drone: drifts towards the player at its own speed, bobbing up and down. */
typedef struct Drone {
    Vec3  pos, prev_pos;
    float speed;                /* metres per second */
    float phase;                /* radians: where in its bob (and spin) it started */
    bool  active;
} Drone;

/* A pillar: a box standing on the ground, in the way of walkers and shots. */
typedef struct Pillar {
    Aabb3 box;                  /* physics/collide3d.h */
} Pillar;

typedef struct Player {
    Vec3  pos, prev_pos;        /* the feet, on the ground */
    float yaw, pitch;           /* where the eyes look (radians: render3d/view3d.h's sense) */
    float prev_yaw, prev_pitch;
    bool  alive;
    float invuln;               /* seconds of safety left after a respawn */
    float dead_time;            /* seconds since it was hit (while !alive) */
    float fire_cooldown;        /* seconds until the next shot may leave */
} Player;

typedef struct World {
    GameSetup  setup;           /* engine: how this game was started ("play again" reuses it) */
    GameMode   mode;            /* engine */
    Difficulty difficulty;      /* engine */
    ShipType   ship;            /* engine: the craft chosen */
    Uint64     seed;
    Rng        rng;             /* the rules' randomness (seeded from 'seed') */

    WorldPhase phase;           /* engine */
    float      phase_time;      /* engine: seconds in the current phase */
    float      time;            /* seconds since the game started */

    int        wave;            /* engine */
    int        score;           /* engine */
    int        lives;           /* engine */
    int        hi_score;        /* engine: the table's best, for the HUD (set by the App) */
    int        next_extra_life; /* the score that earns the next life */
    bool       wave_life_lost;  /* a life was lost this wave (the "flawless" flag) */
    int        wave_misses;     /* shots that hit nothing this wave (the "perfect" flag) */
    RunCombo   combo;           /* the multiplier for quick kills (systems/run.h) */

    bool       cheated;              /* engine: a dev cheat was used: nothing counts */
    bool       cheat_infinite_lives;
    bool       cheat_immortal;       /* engine */
    bool       demo;                 /* engine */
    int        speed_percent;        /* engine: < 100: a slowed game, no high score */
    float      shake_strength;       /* engine: 0..1 from the accessibility settings */
    Shake      shake;                /* screen shake: trauma 0..1, decaying (render/shake.h) */

    Player     player;
    Shot       shots[SHOT_MAX];
    Drone      drones[DRONE_MAX];
    Pillar     pillars[PILLAR_MAX];
    int        pillar_count;
    int        drones_to_spawn;      /* drones of this wave not yet arrived */
    float      spawn_timer;          /* seconds until the next one arrives */

    /* For DRAWING only (the rules never read them): the mouse's motion since
     * the last tick (world_frame_input), and whether the last tick turned by
     * the mouse. The view is then drawn at the last tick's direction plus
     * that motion, so it follows the mouse with no tick of lag. */
    float      look_dx, look_dy;     /* window pixels, as Input.mouse_dx */
    bool       mouse_turned;

    Particles3 fx;              /* sparks (render3d/particle3d.h): effects only, never read by the rules */
    EventQueue events;          /* engine: this tick's events; the App dispatches them */
} World;

/* ---- engine: the functions the engine calls ----------------------------- */

/* A fresh game at wave 1's intro; emits EVT_GAME_STARTED and EVT_WAVE_STARTED.
 * 'setup' is only read (copied first): it may point at w->setup itself. */
void world_start(World *w, const GameSetup *setup);

/* One fixed tick (dt is GAME_TICK_DT). The event queue is cleared first, so
 * it holds only this tick's events. */
void world_update(World *w, const Input *in, float dt);

/* The 3D scene and the HUD (scene_draw.c). 'alpha' (0..1) is how far the
 * frame is between the last tick and the next. 'art' may be NULL. */
void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha);

bool  world_hiscore_counts(const World *w);   /* no cheat, full speed, not the demo */
void  world_set_speed(World *w, int percent);
float world_music_intensity(const World *w);  /* 0 calm .. 1 tense */
void  world_apply_autofire(const World *w, Input *in);
void  world_cheat_set_infinite_lives(World *w, bool on);
void  world_cheat_set_immortal(World *w, bool on);
void  world_cheat_skip_wave(World *w);
void  world_cheat_clear_wave(World *w);

/* ---- the game's own, shared by its files ------------------------------- */

/* How many drones wave 'wave' brings (at most DRONE_MAX), and how many fly now. */
int world_wave_drones(int wave);
int world_drones_alive(const World *w);

/* Where the eyes are and which way they look, 'alpha' of the way to the
 * next tick: the drawing's camera (scene_draw.c) and the bot's aim. */
Vec3  world_eye(const World *w, float alpha);
float world_view_yaw(const World *w, float alpha);
float world_view_pitch(const World *w, float alpha);

/* The camera for that eye (render3d/view3d.h), from the tuning file's field
 * of view and near plane, for the 1920 x 1080 screen. */
void world_view(View3 *v, Vec3 eye, float yaw, float pitch);

/* The ground grid and the stars from view 'v', 'strength' (0..1) bright:
 * the play field's floor and the menus' backdrop (scene_draw.c). */
void scene_draw_ground(Renderer *r, const View3 *v, float strength, float time);
