/* =============================================================================
 * game/critters.h: the Sower, the Blight Wisp and the Weaver (DESIGN.md 4,
 * built 2026-11-28), and what they leave behind: seeds and threads
 *
 * This file is only how they MOVE and where they are kept; what they do to
 * the field (seeds sprouting, blight, threads blocking) is the World's job
 * (world_sower.c, world_blight.c, world_weaver.c), like the moth's.
 *
 *   SOWER   drifts diagonally, bouncing off the field's sides, its top and
 *           the root zone's top, dropping SEEDS; after a while it leaves
 *           upwards. A seed sprouts into a crystal unless it is shot first.
 *   WISP    crosses the middle of the field from one side to the other on
 *           a sine path, infecting the crystals it passes (blight).
 *   WEAVER  flies to a gap between two crystals on one row, spins there for
 *           a moment (it can be shot), then leaves a THREAD across the gap
 *           and flies off upwards. A thread blocks shots and Coils until one
 *           of its two anchor crystals is broken.
 *
 * MEMORY: fixed pools inside the World (CritterSet). No pointers, nothing
 * to free; a slot is free when its 'alive' / 'active' is false.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/math.h"
#include <SDL3/SDL_stdinc.h>   /* Uint8 */
#include "core/rng.h"

enum { SOWER_MAX = 4, SEED_MAX = 32, WISP_MAX = 4, WEAVER_MAX = 4, THREAD_MAX = 8 };

typedef struct Sower {
    bool  alive;
    Vec2  pos, prev_pos;   /* prev_pos: last tick (drawing interpolates) */
    Vec2  vel;             /* units per second */
    float life;            /* seconds left before it leaves */
    float drop_timer;      /* seconds to its next seed */
    bool  elite;           /* an Elite (M8, world_rewards.c): bigger, takes 'hp' hits, always drops a capsule */
    Uint8 hp;              /* an Elite's hits left (the last one destroys it) */
} Sower;

typedef struct Seed {
    bool  active;
    int   col, row;
    float timer;           /* seconds until it sprouts */
} Seed;

typedef struct Wisp {
    bool  alive;
    Vec2  pos, prev_pos;
    float dir;             /* +1 travels right, -1 left */
    float base_y;          /* the middle of its sine path */
    float phase;           /* where on the sine it is (radians) */
    bool  elite;           /* an Elite: as the Sower's */
    Uint8 hp;
} Wisp;

typedef enum WeaverState { WEAVER_FLYING, WEAVER_SPINNING, WEAVER_LEAVING } WeaverState;

typedef struct Weaver {
    bool        alive;
    WeaverState state;
    Vec2        pos, prev_pos;
    int         row, col_a, col_b;   /* the gap it spins across: between anchor crystals col_a and col_b on 'row' */
    float       timer;               /* seconds of spinning left */
    bool        announced;           /* its arrival was told (EVT_WEAVER_ARRIVED) */
    bool        elite;               /* an Elite: as the Sower's */
    Uint8       hp;
} Weaver;

typedef struct Thread {
    bool active;
    int  row, col_a, col_b;          /* anchors; the thread fills the cells between them */
} Thread;

typedef struct CritterSet {
    Sower  sowers[SOWER_MAX];
    Seed   seeds[SEED_MAX];
    Wisp   wisps[WISP_MAX];
    Weaver weavers[WEAVER_MAX];
    Thread threads[THREAD_MAX];
} CritterSet;

/* The play band creatures move in: from just under the Coils' entry row to
 * just above the root zone (units). */
float critter_band_top(void);
float critter_band_bottom(void);

/* A new Sower entering at the top from a random side, or NULL (pool full). */
Sower *sower_spawn(CritterSet *s, Rng *rng);
/* One tick of every Sower: drift, bounce, age; leavers off the top are freed. */
void   sowers_move(CritterSet *s, float dt);

/* A new Wisp entering from a random side, or NULL. */
Wisp  *wisp_spawn(CritterSet *s, Rng *rng);
void   wisps_move(CritterSet *s, float dt);

/* A new Weaver at the top, flying to the gap (row, col_a..col_b), or NULL. */
Weaver *weaver_spawn(CritterSet *s, Rng *rng, int row, int col_a, int col_b);
/* Flying and leaving Weavers move; a flying one that reaches its gap starts
 * spinning (returns how many started this tick). Spinning is timed by the World. */
int     weavers_move(CritterSet *s, float dt);

/* How many are alive (each kind). */
int sower_count(const CritterSet *s);
int wisp_count(const CritterSet *s);
int weaver_count(const CritterSet *s);

/* The first living one within 'radius' of p, or -1. An Elite is bigger:
 * its radius is 'radius' x tune.elite_scale. */
int sower_at(const CritterSet *s, Vec2 p, float radius);
int wisp_at(const CritterSet *s, Vec2 p, float radius);
int weaver_at(const CritterSet *s, Vec2 p, float radius);

/* Everyone still flying leaves now (the wave is over): Sowers and Weavers
 * go up, Wisps hurry on. Seeds and threads stay (they are part of the field). */
void critters_scatter(CritterSet *s);
