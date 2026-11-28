/* =============================================================================
 * physics/ground.h: ground to stand on, and bodies that gravity pulls onto it
 *
 * For side-view games. Two small things that work together:
 *
 *   Ground   the surface of the land, as a HEIGHT MAP: the y of the surface
 *            at evenly spaced points, with straight lines between them.
 *            Each stretch between two points also has a KIND: land, WATER
 *            (a gap: nothing to stand on) or a BRIDGE over a gap. Hills,
 *            plateaus, pools and bridges are all built with a few calls.
 *   Body     a thing with a position and a velocity. body_step pulls it
 *            down by gravity, stops it on the ground, lets it walk up
 *            gentle slopes and blocks it at steep ones, and says when it
 *            has fallen into water.
 *
 * The Ground is a WINDOW onto a world that may be much longer than it: it
 * holds GROUND_POINTS points starting at world x = origin, and ground_shift
 * slides it along (physics/landgen.h fills in the new end as a game moves).
 * A game with one screen of land never needs to know: ground_flat makes a
 * window that starts at x = 0.
 *
 * Everything here is a pure function of its arguments: no globals, no
 * tuning file, no randomness. The game passes its own numbers in a BodyMove,
 * so the same code serves any game and is tested without one.
 *
 * Coordinates are the renderer's: +y is DOWN the screen, so a HIGHER piece
 * of ground has a SMALLER y, and gravity is a positive number.
 *
 * Memory: a Ground is two fixed arrays, a Body a few floats. Embed them in
 * the game's World; nothing to allocate or free.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/math.h"
#include "render/renderer.h"

/* How many points the window has: 256 stretches of ground between them. */
enum { GROUND_POINTS = 257 };

typedef enum GroundKind {
    GROUND_LAND,     /* solid: stood and walked on */
    GROUND_WATER,    /* a gap filled with water: a body falls in */
    GROUND_BRIDGE,   /* a deck across a gap: walked on like land, water underneath */
} GroundKind;

typedef struct Ground {
    float y[GROUND_POINTS];              /* the surface's y at each point; point i is at x = origin + i * spacing */
    unsigned char kind[GROUND_POINTS];   /* a GroundKind for the stretch from point i to point i + 1 (one byte each: 'unsigned char' is the smallest whole-number type) */
    float spacing;                       /* the distance between two points */
    float origin;                        /* the world x of point 0 */
    float water_y;                       /* the y of the water's surface in every gap */
} Ground;

/* Flat land at height 'y', its points 'spacing' apart, the first at world x
 * 'origin'. The water's surface (where there will be any) is 'water_drop'
 * below the land. */
void ground_init(Ground *g, float spacing, float origin, float y, float water_drop);

/* Flat land 'width' wide starting at x = 0, with its surface at 'y': the
 * whole window stretched over one field. */
void ground_flat(Ground *g, float width, float y);

/* Raises the land by 'height' between x0 and x1, with a smooth ramp 'ramp'
 * units wide outside each end (a wide ramp makes a hill, a narrow one a
 * plateau with steep sides). A negative height digs a dip. Raises add up. */
void ground_raise(Ground *g, float x0, float x1, float height, float ramp);

/* Turns the land between x0 and x1 into a gap of water 'depth' deep: there
 * is nothing to stand on, and a body that walks off the bank falls in. */
void ground_water(Ground *g, float x0, float x1, float depth);

/* Lays a bridge from the bank at x0 to the bank at x1 (over a gap made with
 * ground_water, usually): a straight deck that is walked on like land. */
void ground_bridge(Ground *g, float x0, float x1);

/* The surface's y at 'x' (the straight line between the two points around
 * it). Left of the first point or right of the last, that end's y. */
float ground_y_at(const Ground *g, float x);

/* The kind of the stretch 'x' is on (GROUND_LAND outside the window). */
GroundKind ground_kind_at(const Ground *g, float x);

/* The world x of the window's two ends. */
float ground_min_x(const Ground *g);
float ground_max_x(const Ground *g);

/* Slides the window by 'stretches' points: to the right if positive, to the
 * left if negative. What leaves is forgotten; the stretches that come in
 * are flat land at the height of the end they join (a generator such as
 * physics/landgen.h then shapes them). */
void ground_shift(Ground *g, int stretches);

typedef struct Body {
    Vec2 pos, prev_pos;   /* prev_pos: where it was before the last step (for smooth drawing) */
    Vec2 vel;             /* units per second; the caller sets vel.x to walk and vel.y (negative) to jump */
    bool on_ground;       /* standing on the surface after the last step */
    bool in_water;        /* over a gap and below the water's surface after the last step: the game decides what that costs */
} Body;

/* The numbers a body moves by: the game's (usually from its tuning file). */
typedef struct BodyMove {
    float gravity;     /* downward acceleration, units per second squared */
    float max_fall;    /* the fastest it may fall, units per second */
    float max_climb;   /* the steepest slope it walks up: rise per unit of run (1 = 45 degrees) */
    float snap;        /* walking downhill it stays on the ground if the surface is at most this far below its feet */
    float feet;        /* how far its feet are below 'pos' */
    float min_x, max_x; /* it never leaves this stretch */
} BodyMove;

/* One step of 'dt' seconds: sideways by vel.x (stopped by a slope steeper
 * than max_climb and by min_x / max_x), then down by gravity, landing on
 * the ground. 'm' and 'g' are only read. */
void body_step(Body *b, const Ground *g, const BodyMove *m, float dt);

/* How the ground is drawn as vectors. */
typedef struct GroundStyle {
    Color land_line, land_fill;     /* the neon line along the surface, and the fill under it */
    Color water_line, water_fill;   /* the rippling line on the water, and the water itself */
    Color bridge;                   /* a bridge's deck and posts */
    float line_width;
    float bottom;                   /* fills reach down to this y */
    float time;                     /* seconds: the water's ripple moves with it */
    float view_min, view_max;       /* only the stretches between these world x are drawn (both 0: all of them) */
} GroundStyle;

/* Draws the window: land, water and bridges. (A game with ground art draws
 * its own sprites over the same height map.) */
void ground_draw_styled(const Ground *g, Renderer *r, const GroundStyle *style);

/* The same with only the land's two colours chosen: water is drawn blue and
 * still, bridges amber. */
void ground_draw(const Ground *g, Renderer *r, float bottom, Color line, Color fill, float line_width);
