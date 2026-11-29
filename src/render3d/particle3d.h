/* =============================================================================
 * render3d/particle3d.h: sparks, glows and smoke in a 3D view
 *
 * The 3D cousin of render/particle.h: small, short-lived bits for effects
 * (an engine's exhaust, an explosion, spores drifting off a blight), each a
 * point of the world with a velocity, falling with its own gravity and
 * slowed by its own drag. Purely visual: rules never read them.
 *
 * Three kinds:
 *   PARTICLE3_SPARK  a streak along its velocity, thinner with distance
 *   PARTICLE3_GLOW   a soft round glow that shrinks as it fades
 *   PARTICLE3_SMOKE  a dim soft puff that grows as it fades
 * All three are drawn with shapes only (lines and glows), so they share a
 * draw run with an atlas (render/renderer.h, renderer_set_atlas).
 *
 * Depth: a 3D scene is drawn far to near (render3d/painter3d.h), so the
 * particles go into the same Painter3 as the rest (particles3_add_to_painter,
 * one item each) and each is drawn in its turn (particle3_draw). Without a
 * painter, particles3_draw_all draws them all over the scene.
 *
 * Ownership: the caller owns the Particles3 and its fixed pool (no malloc;
 * about 40 KB: keep it inside a bigger struct or in static memory). It has
 * its OWN random numbers, so effects never change a game's rules or replays.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/rng.h"
#include "render/renderer.h"
#include "render3d/orient3d.h"
#include "render3d/painter3d.h"
#include "render3d/view3d.h"

typedef enum Particle3Kind {
    PARTICLE3_SPARK,
    PARTICLE3_GLOW,
    PARTICLE3_SMOKE,
} Particle3Kind;

typedef struct Particle3 {
    Vec3  pos, prev_pos;   /* prev_pos: last tick's, for smooth drawing between ticks */
    Vec3  vel;             /* units per second */
    Color color;           /* at birth; may be HDR (> 1) to glow */
    float age, life;       /* seconds lived / to live */
    float size;            /* world units: the streak's width, the glow's or puff's radius */
    float grow;            /* SMOKE: how many times bigger it is at the end of its life */
    float drag;            /* share of its speed lost per second (0 = none) */
    float gravity;         /* units per second per second, downwards (y is up) */
    Particle3Kind kind;
    bool  alive;
} Particle3;

enum { PARTICLE3_MAX = 512 };

typedef struct Particles3 {
    Particle3 items[PARTICLE3_MAX];
    int       cursor;   /* where the search for a free slot starts */
    Rng       rng;      /* effects-only randomness */
} Particles3;

/* The ground under (x, z), for particles that must not sink into it: a
 * function of the caller's with its own context (a height map, say). */
typedef float (*Particle3Ground)(const void *ctx, float x, float z);

void particles3_init(Particles3 *ps, Uint64 seed);
void particles3_clear(Particles3 *ps);

/* A zeroed, alive particle at 'pos' to fill in (life 1 s, grow 1), or NULL
 * when the pool is full. The pointer is INTO ps->items: for setting it up
 * now, not for keeping. */
Particle3 *particle3_spawn(Particles3 *ps, Particle3Kind kind, Vec3 pos);

/* One tick. With 'ground' (may be NULL), a spark or glow that reaches the
 * ground dies there, and smoke rests on it. */
void particles3_update(Particles3 *ps, float dt, Particle3Ground ground, const void *ground_ctx);

int particles3_alive(const Particles3 *ps);

/* Adds every live particle in front of the camera to 'p', as 'kind' with
 * its slot as the index, a little nearer by 'bias' (world units) so it is
 * drawn after what it is in. Returns how many were added. */
int particles3_add_to_painter(const Particles3 *ps, Painter3 *p, const View3 *v, Uint16 kind, float bias, float alpha);

/* Draws the particle in slot 'index' ('alpha': how far between the last
 * tick and the next, 0..1). 'fog' (may be NULL) dims it by its depth: the
 * caller's own fog, returning 0..1. */
void particle3_draw(const Particles3 *ps, int index, Renderer *r, const View3 *v, float alpha, float (*fog)(float depth));

/* particle3_draw through a camera that can roll (engine 0.16): a spark's
 * streak and a glow land where the rolled camera sees them. Add them to
 * the painter with &v->base, whose depths are exact (render3d/orient3d.h). */
void particle3_draw_roll(const Particles3 *ps, int index, Renderer *r, const View3R *v, float alpha, float (*fog)(float depth));

/* Draws them all, unsorted (over the scene). */
void particles3_draw_all(const Particles3 *ps, Renderer *r, const View3 *v, float alpha, float (*fog)(float depth));

/* ---- Ready-made effects --------------------------------------------------
 * 'color' is the base colour (not HDR); the effects brighten it. */

/* An explosion: a flash, 'count' sparks thrown out and up, and smoke. */
void particles3_explosion(Particles3 *ps, Vec3 pos, Color color, float size, int count);

/* One puff of exhaust from an engine at 'pos', blown along 'dir' (a unit
 * vector) at 'speed', for an engine at 'strength' (0..1: fewer, fainter
 * puffs at a low throttle). Call it every tick the engine runs. */
void particles3_exhaust(Particles3 *ps, Vec3 pos, Vec3 dir, float speed, Color color, float size, float strength);

/* 'count' slow glowing motes rising from 'pos' (spores, embers). */
void particles3_motes(Particles3 *ps, Vec3 pos, Color color, float size, int count);
