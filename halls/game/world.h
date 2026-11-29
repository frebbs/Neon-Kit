/* =============================================================================
 * game/world.h: one play session of NEON HALLS (all the state of a game in
 * progress)
 *
 * A short first-person walk: through an ENTRY HALL and a STORE ROOM to a
 * COURTYARD under the sky, past a door locked with a red key that lies in
 * the store's side alcove, among walkers who give chase, explosive barrels,
 * health and ammo. Reaching the EXIT pad in the courtyard clears the level
 * (the next wave is the same halls again, with points carried over).
 *
 * It is the engine's example of the 3D WORLD KIT, and nearly all of it is
 * the kit's: the player moves by physics/pmove3d.h through the level's
 * brushes (physics/brush3d.h), the doors (systems/doors3d.h) and the
 * barrels (systems/hazards3d.h); the pickups and the key are a
 * systems/pickups3d.h pool; the walkers are systems/walker3d.h's, finding
 * their way on a systems/nav3d.h map; everything is drawn by
 * render3d/props3d.h into the lit pass of render3d/depth3d.h. The game's own
 * part is the level (game/level.c), the gun, the score and the HUD.
 *
 * THE CONTRACT WITH THE KIT is the sample game's (the fields marked "kit"
 * and the world_* functions). The World is plain data plus the rules that
 * change it: it never draws or plays a sound, so the tests run it headless
 * (same seed + same inputs = same game). It is big (the walking map is
 * about 4 MB): the App and the tests keep it in static memory.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "core/difficulty.h"
#include "core/events.h"
#include "core/game_mode.h"
#include "core/rng.h"
#include "input/input.h"
#include "physics/pmove3d.h"
#include "render/art.h"
#include "render/renderer.h"
#include "render/shake.h"
#include "render3d/math3d.h"
#include "systems/doors3d.h"
#include "systems/hazards3d.h"
#include "systems/nav3d.h"
#include "systems/pickups3d.h"
#include "systems/run.h"
#include "systems/walker3d.h"
#include "game/level.h"
#include "game/ship.h"

/* kit: the screens ask for PHASE_PLAYING and PHASE_GAME_OVER. */
typedef enum WorldPhase {
    PHASE_PLAYING,
    PHASE_WAVE_CLEAR,   /* the exit was reached: a breath before the halls again */
    PHASE_GAME_OVER,
} WorldPhase;

/* kit: everything needed to start a game. */
typedef struct GameSetup {
    GameMode   mode;
    Difficulty difficulty;
    Uint64     seed;
    bool       infinite_lives;
    bool       demo;
    int        speed_percent;
    ShipType   ship;            /* the kit chosen (game/ship.h) */
    bool       cheat_ship;
} GameSetup;

/* The pickups' kinds (systems/pickups3d.h's 'kind'). */
typedef enum PickupKind { PICKUP_HEALTH, PICKUP_AMMO, PICKUP_KEY } PickupKind;

/* The hit numbers of a trace (Trace3.hit): brushes, then doors, then barrels. */
enum { HIT_DOORS = LEVEL_MAX_BRUSHES, HIT_BARRELS = LEVEL_MAX_BRUSHES + DOORS3_MAX };

/* What the HUD says for a while. */
typedef enum HallsMessage { MSG_NONE, MSG_NEED_KEY, MSG_GOT_KEY, MSG_EXIT } HallsMessage;

enum { FLASH_MAX = 8 };

/* A blast's light and fireball for the drawing (kept by the rules: deterministic, never read by them). */
typedef struct BlastFlash {
    bool  active;
    Vec3  pos;
    float radius, age;
} BlastFlash;

typedef struct Player {
    PmoveBody body;          /* where, how it moves, where it looks (physics/pmove3d.h) */
    int       health, ammo;
    Keys3     keys;          /* the keys held (systems/doors3d.h) */
    float     fire_cooldown;
    bool      alive;
    float     dead_time;
    float     hurt_flash;    /* 0..1 after a hit (the HUD's red edge) */
    float     pickup_flash;
} Player;

typedef struct World {
    GameSetup  setup;           /* kit */
    GameMode   mode;            /* kit */
    Difficulty difficulty;      /* kit */
    ShipType   ship;            /* kit */
    Uint64     seed;
    Rng        rng;

    WorldPhase phase;           /* kit */
    float      phase_time;      /* kit */
    float      time;

    int        wave;            /* kit: how many times through the halls, from 1 */
    int        score;           /* kit */
    int        lives;           /* kit */
    int        hi_score;        /* kit */
    int        next_extra_life;
    bool       wave_life_lost;
    int        wave_misses;
    int        kills;

    bool       cheated;         /* kit */
    bool       cheat_infinite_lives;
    bool       cheat_immortal;  /* kit */
    bool       demo;            /* kit */
    int        speed_percent;   /* kit */
    float      shake_strength;  /* kit */
    Shake      shake;

    Player     player;
    Level      level;
    Doors3     doors;
    Pickups3   pickups;
    Hazards3   hazards;
    Walkers3   walkers;
    Nav3d      nav;             /* the walkers' map, built with the level */
    PmoveTuning move;           /* the bodies' numbers (pmove3_default_tuning, the kit's speed) */

    /* For the HUD and the drawing (written by the rules, never read by them). */
    HallsMessage message;
    float        message_age;
    Vec3         shot_from, shot_to;    /* the last shot's tracer */
    float        shot_age;
    BlastFlash   flashes[FLASH_MAX];
    int          next_flash;

    EventQueue events;          /* kit */
} World;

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

/* ---- the game's own ----------------------------------------------------------- */

/* Sweeps a box through everything solid: the brushes, the doors, the barrels. */
void world_trace(const World *w, Vec3 start, Vec3 end, Vec3 half, Trace3 *t);
/* True if nothing solid lies between a and b. */
bool world_open_line(const World *w, Vec3 a, Vec3 b);
/* The player's eye between the last tick and this ('alpha' 0..1), and the view. */
Vec3  world_eye(const World *w, float alpha);
float world_yaw(const World *w, float alpha);
float world_pitch(const World *w, float alpha);
/* The walkers' world (the trace, the bodies' numbers, the map, the line of sight). */
Walker3World world_walker_world(const World *w);
/* Puts the player standing at 'feet' looking along 'yaw' (the dev scenes and the tests). */
void world_place_player(World *w, Vec3 feet, float yaw);
/* Adds an event to this tick's queue (with the snapshot every event carries). */
void world_emit(World *w, EventType type, int value, Vec3 at);
