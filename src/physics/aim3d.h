/* =============================================================================
 * physics/aim3d.h: hitting a moving target with a falling shot, and a lock
 *
 * A game whose shots fall (a lobbed shell, a cannon ball, a thrown stone)
 * and are fired from something that moves faces a hard sum: where to point
 * so that the shot, carrying the shooter's own speed and pulled down by
 * gravity, meets the target where the target WILL be. This file does it:
 *
 *   aim3_solution      the direction to fire, or false if no shot can reach
 *   Aim3Lock           a target lock: the candidate nearest the line the
 *                      guns point along (within a cone and a range) becomes
 *                      the target; held there for 'need' seconds it is
 *                      LOCKED; each tick it is solved again
 *   aim3_fire_direction  the guns' own way, or the solution when locked and
 *                      within 'assist' radians of it (a little help, or none)
 *
 * Pure functions of their arguments: the game owns the Aim3Lock (a few
 * numbers) and its candidates (an array it fills each tick; in a world
 * that wraps, each at its copy nearest the shooter). Grown in Neon Skimmer.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "render3d/math3d.h"

/* How the shots fly: their speed leaving the guns, the gravity pulling them
 * down (units per second per second, along -y), and how long they last. */
typedef struct Aim3Shot {
    float speed, gravity, life;
} Aim3Shot;

/* The direction (length 1) to fire from 'from', shots carrying 'carry' (the
 * shooter's velocity), to meet a target at 'target' moving at 'target_vel'.
 * False if no shot in its life reaches it. */
bool aim3_solution(Vec3 from, Vec3 carry, Vec3 target, Vec3 target_vel, Aim3Shot shot, Vec3 *dir);

/* One thing that may be targeted. */
typedef struct Aim3Candidate {
    Vec3 pos, vel;
    bool active;
} Aim3Candidate;

typedef struct Aim3Lock {
    int   target;   /* the candidate in the cone (its index), or -1 */
    float held;     /* seconds it has been the target */
    bool  locked;   /* held for the time needed */
    bool  solved;   /* 'aim' holds a solution */
    Vec3  aim;      /* the solution: the way to point (length 1) */
    Vec3  at;       /* the target's place */
} Aim3Lock;

/* A lock with no target. */
void aim3_lock_clear(Aim3Lock *lock);

/* One tick: picks the target among 'count' candidates round 'gun' (the
 * guns' direction, length 1) within 'cone' radians and 'range' units of
 * 'from', holds it, locks it after 'need' seconds, and solves for it. A
 * 'cone' of 0 means no target. A new target starts the lock again. */
void aim3_lock_update(Aim3Lock *lock, const Aim3Candidate *candidates, int count, Vec3 from, Vec3 carry, Vec3 gun,
                      float cone, float range, float need, Aim3Shot shot, float dt);

/* The direction to fire: the solution if locked, solved and within
 * 'assist' radians of 'gun', else 'gun' itself. */
Vec3 aim3_fire_direction(const Aim3Lock *lock, Vec3 gun, float assist);
