/* =============================================================================
 * game/pruner.h: the player's craft and its shots
 *
 * The Pruner moves freely (8 directions, analogue on a stick) inside the
 * root zone at the bottom of the field. Crystals block it. It fires straight
 * up: by default ONE shot may be in flight, so a shot that hits something
 * close lets the next one out sooner (the genre's skill rule; craft,
 * upgrades and capsule weapons change the numbers: PrunerStats). A shot keeps
 * its own DIRECTION, because a mirror crystal can turn it diagonally
 * (world_shots.c).
 *
 * Plain data embedded in the World; the shots are a small fixed pool.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/math.h"
#include "input/input.h"
#include "game/grid.h"

enum { PRUNER_SHOT_MAX = 16 };   /* the pool; PrunerStats.shots sets how many may fly at once (a SPREAD fan's side shots need room too) */

typedef struct Shot {
    Vec2 pos, prev_pos;
    Vec2 dir;                  /* which way it flies, length 1: SHOT_UP, or a diagonal after a mirror */
    bool active;
    bool bounced;              /* a mirror has turned it: it no longer counts as a miss when it leaves */
    bool side;                 /* a side shot of a SPREAD fan: it doesn't count against the shots-in-flight limit, nor as a miss */
    int  mirror_col, mirror_row;   /* the mirror that last turned it (it flies out of that cell untouched) */
    int  pierce;               /* PIERCE / OVERDRIVE: segments it can still go through after destroying one */
} Shot;

/* Straight up (+y is down). A macro, so it can also be used inside a
 * designated initialiser: (Shot){ .dir = SHOT_UP, ... }. */
#define SHOT_UP ((Vec2){ 0.0f, -1.0f })

/* The numbers the Pruner flies by. They start as the tuning file's
 * (pruner_base_stats); the World rewrites them every tick from the craft
 * chosen, the upgrades taken and the capsule weapon that is on
 * (world_rewards.c), so pruner.c itself never needs to know about any of
 * those: it only reads this. */
typedef struct PrunerStats {
    float speed;           /* units per second */
    float fire_cooldown;   /* seconds between shots, at least */
    float dash_cooldown;   /* seconds between dashes */
    float shot_speed;      /* units per second */
    int   shots;           /* straight shots that may be in flight at once */
    int   fan;             /* shots leaving at once: 1, or 3 / 5 with SPREAD (one straight, the rest in pairs to its sides) */
    float fan_angle;       /* radians between neighbouring shots of a fan */
    int   pierce;          /* segments a shot goes through (0 = it stops at the first) */
} PrunerStats;

typedef struct Pruner {
    Vec2  pos, prev_pos;   /* prev_pos: where it was last tick (for smooth drawing) */
    bool  alive;
    float invuln;          /* seconds of invulnerability left (after a respawn) */
    float dead_time;       /* seconds since it was destroyed (while !alive) */
    float fire_cooldown;   /* seconds until the next shot may leave */
    float tilt;            /* -1..1: leaning into its sideways movement (drawing only) */
    /* The SLIP DASH: a short burst of speed, untouchable while it lasts (so
     * it can slip THROUGH a Coil), then a cooldown before the next one. */
    float dash_time;       /* seconds of dash left (0 = not dashing) */
    float dash_cooldown;   /* seconds until the next dash is allowed */
    Vec2  dash_dir;        /* which way this dash goes (length 1) */
    float facing_x;        /* -1 / +1: the last sideways way it moved (a dash with no direction pushed goes this way) */
    bool  dashed;          /* a dash started this tick (for the World's effects and events) */
    PrunerStats stats;     /* set by pruner_spawn, then by the World every tick */
    Shot  shots[PRUNER_SHOT_MAX];
} Pruner;

/* The plain Pruner's numbers, straight from the tuning file. */
PrunerStats pruner_base_stats(void);

/* A fresh Pruner at its starting place (bottom centre), invulnerable for
 * 'invuln' seconds, with no shots in flight. */
void pruner_spawn(Pruner *p, float invuln);

/* True if touching a Coil segment destroys it now: not while invulnerable
 * after a respawn, nor in the middle of a dash. */
bool pruner_vulnerable(const Pruner *p);

/* True if the Pruner's collision square (plus a small margin) overlaps grid
 * cell (col, row). A crystal must never grow in such a cell: the Pruner would
 * be inside it and every move would be refused. */
bool pruner_touches_cell(const Pruner *p, int col, int row);

/* The lowest grid row the Pruner can get BELOW (its shots only fly up). A
 * crystal under this row could never be shot, so none may grow there. From
 * the Pruner's size and how near the bottom edge it may go. */
int  pruner_lowest_shootable_row(void);

/* Moves it by the input, kept inside the root zone and out of crystals.
 * Returns true if it fired this tick (the World emits the event). */
bool pruner_update(Pruner *p, const Input *in, const Grid *g, float dt);

/* Moves the shots along their directions at stats.shot_speed. The World then
 * looks for hits along each one's path and retires those that left the
 * field (pruner_shot_outside). */
void pruner_update_shots(Pruner *p, float dt);

/* True if the shot has left the field (the top, or a side after a mirror). */
bool pruner_shot_outside(const Shot *s);

/* How many shots are in flight (a fan's side shots included). */
int  pruner_shots_active(const Pruner *p);

/* How many STRAIGHT shots are in flight: the number the shots-in-flight
 * limit looks at. */
int  pruner_shots_straight(const Pruner *p);
