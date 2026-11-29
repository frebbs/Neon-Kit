/* =============================================================================
 * physics/brushgrid3d.h: which brushes are where, so a trace tests only a few
 *
 * A level of brushes (physics/brush3d.h) may have hundreds of them, and a
 * game traces many boxes a tick (the player, every monster's moves and
 * looks). Testing every brush each time is slow. A BRUSH GRID lays squares
 * over the level seen from above; each square lists the brushes over it.
 * A trace gathers the brushes listed in the squares its move covers into a
 * SET (one bit per brush: a brush listed in several squares is still tested
 * once) and tests those, in brush order, as a loop over all of them would:
 * the same results, only quicker.
 *
 *   - Built once the brushes stand (brushgrid3_build). Brushes added after
 *     it are in no list, so every gather includes them: a level is always
 *     traced right, indexed or not, only slower.
 *   - A brush over very many squares (the ground, a mountain) is WIDE:
 *     listed once and in every set.
 *   - The grid covers at most 256 m round where most brushes are (the
 *     median of their middles, so scenery far off does not stretch it);
 *     beyond it the edge squares hold what is out there.
 *   - Heights are not looked at: a square lists every brush above or below.
 *
 * Fixed arrays, no allocation: a BrushGrid3 is about 75 KB, so a game keeps
 * one inside its level (static or in the World), not on the stack. At most
 * BRUSHGRID3_MAX_BRUSHES brushes: brushes past that are never in a set (a
 * game with more brushes must not use a grid).
 *
 * The lists are packed one after another: square s's brushes are
 * refs[first[s]] .. refs[first[s + 1] - 1].
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>   /* Uint16, Uint64 */
#include "physics/brush3d.h"
#include "render3d/math3d.h"

enum {
    BRUSHGRID3_SIDE = 64,            /* at most this many squares along each axis */
    BRUSHGRID3_REFS = 32768,         /* at most this many listings in all (more: the grid stays unbuilt) */
    BRUSHGRID3_MAX_BRUSHES = 1024,   /* brushes a set can hold */
};

/* A set of brushes, one bit each: brush i is bit i % 64 of bits[i / 64]. */
typedef struct BrushSet3 {
    Uint64 bits[BRUSHGRID3_MAX_BRUSHES / 64];
} BrushSet3;

typedef struct BrushGrid3 {
    bool   built;                       /* false: every gather says "test them all" */
    int    brush_count;                 /* the brushes indexed: 0 .. brush_count - 1 */
    float  x0, z0;                      /* the corner of square (0, 0) */
    float  cell;                        /* metres a square's side */
    int    side_x, side_z;              /* squares along x and z */
    Uint16 first[BRUSHGRID3_SIDE * BRUSHGRID3_SIDE + 1];
    Uint16 refs[BRUSHGRID3_REFS];       /* brush numbers */
    Uint64 wide[BRUSHGRID3_MAX_BRUSHES / 64];   /* a bit per brush: in every set */
} BrushGrid3;

/* Indexes brushes[0 .. count - 1]. Leaves the grid unbuilt (every brush
 * tested) when there are none, more than BRUSHGRID3_MAX_BRUSHES, or more
 * listings than BRUSHGRID3_REFS. Not for two threads at once (it uses
 * scratch arrays of its own). */
void brushgrid3_build(BrushGrid3 *g, const Brush3 *brushes, int count);

/* The brushes that may touch the box 'lo'..'hi' (any heights), out of
 * 'count' brushes now: their bits in 'set' (cleared here). False when the
 * grid is not built or the box covers much of it: then the caller tests
 * every brush (brushset3_near does that for you). */
bool brushgrid3_gather(const BrushGrid3 *g, int count, Vec3 lo, Vec3 hi, Uint64 *set);

/* As brushgrid3_gather, but always fills the set: with every brush when
 * the grid cannot say. */
void brushset3_near(const BrushGrid3 *g, int count, Vec3 lo, Vec3 hi, BrushSet3 *s);

/* The lowest brush number in the set from 'from' on, -1 when none is left.
 * Walk a set with: for (i = brushset3_next(s, 0); i >= 0; i = brushset3_next(s, i + 1)). */
int brushset3_next(const BrushSet3 *s, int from);

/* Clips the move of a box (centre start..end, 'half' its half size) by
 * every brush near it, brush i numbered i, into trace 't' (as
 * brush3_trace_clip; stops once all_solid). Call between
 * brush3_trace_begin and _finish; movers (physics/mover3d.h) may follow. */
void brushgrid3_trace(const BrushGrid3 *g, const Brush3 *brushes, int count, Vec3 start, Vec3 end, Vec3 half, Trace3 *t);
