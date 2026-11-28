/* =============================================================================
 * game/moth.h: the Lantern Moth, the first creature (DESIGN.md 4)
 *
 * A moth of light that flies LOOPS down into the root zone, drifts towards
 * the Pruner for a while, then leaves off the nearest side. It EATS every
 * crystal it flies over (the World does the eating: world_creatures.c); each
 * lumen it eats makes it brighter and worth more when shot. Touching it costs
 * a life. In the Harvest Run, HARMLESS moths join the lumens: they don't eat
 * and can't hurt, they are just points.
 *
 * MOVEMENT: each moth circles a CENTRE (pos = centre + a squashed circle),
 * and the centre is what travels: down at moth_descent to the middle of the
 * root zone, sideways towards the Pruner at moth_drift, then away at
 * moth_leave_speed. The circling is what makes it read as a moth.
 *
 * MEMORY: a fixed pool (MOTH_MAX) inside the World. No pointers, nothing
 * to free.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/math.h"
#include <SDL3/SDL_stdinc.h>   /* Uint8 */
#include "core/rng.h"

enum { MOTH_MAX = 8 };

typedef struct Moth {
    bool  alive;
    bool  harmless;       /* a Harvest Run moth: no eating, no harm */
    Vec2  pos, prev_pos;  /* prev_pos: last tick (drawing interpolates) */
    Vec2  centre;         /* the point it circles */
    float angle;          /* where on its loop it is (radians) */
    float spin;           /* +1 / -1: which way it loops */
    float settle_y;       /* the height its centre sinks to (the root zone; higher for a Harvest Run moth) */
    float hunt;           /* seconds spent settled so far (a harmless moth never leaves by itself) */
    bool  leaving;
    float leave_dir;      /* -1 / +1 once leaving */
    int   lumens;         /* lumens eaten: brighter, worth more */
    bool  elite;          /* an Elite (M8): bigger, takes 'hp' hits, always drops a capsule */
    Uint8 hp;             /* an Elite's hits left (the last one destroys it); unused for the others */
} Moth;

typedef struct MothSwarm {
    Moth moths[MOTH_MAX];
} MothSwarm;

void moth_swarm_clear(MothSwarm *s);
int  moth_count(const MothSwarm *s);

/* A new moth at the top of the field (random x in the middle part) that
 * sinks to 'settle_y', or NULL if the pool is full. */
Moth *moth_spawn(MothSwarm *s, Rng *rng, float settle_y, bool harmless);

/* One tick: every moth loops on, its centre heading for 'target_x' (the
 * Pruner) once settled. Moths that have flown off the screen are freed. */
void moth_update(MothSwarm *s, float target_x, float dt);

/* All moths leave now (the wave is over). */
void moth_scatter(MothSwarm *s);

/* The first living moth within 'radius' of p (-1 if none). An Elite is
 * bigger: its radius is 'radius' x tune.elite_scale. */
int  moth_at(const MothSwarm *s, Vec2 p, float radius);
