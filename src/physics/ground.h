/* =============================================================================
 * physics/ground.h: ground to stand on, and bodies that gravity pulls onto it
 *
 * For side-view games. Two small things that work together:
 *
 *   Ground   the surface of the land, as a HEIGHT MAP: the y of the surface
 *            at evenly spaced points across the field, with straight lines
 *            between them. Hills, plateaus and steps are all just numbers
 *            in one array.
 *   Body     a thing with a position and a velocity. body_step pulls it
 *            down by gravity, stops it on the ground, lets it walk up
 *            gentle slopes and blocks it at steep ones.
 *
 * Everything here is a pure function of its arguments: no globals, no
 * tuning file, no randomness. The game passes its own numbers in a BodyMove,
 * so the same code serves any game and is tested without one.
 *
 * Coordinates are the renderer's: +y is DOWN the screen, so a HIGHER piece
 * of ground has a SMALLER y, and gravity is a positive number.
 *
 * Memory: a Ground is one fixed array, a Body a few floats. Embed them in
 * the game's World; nothing to allocate or free.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/math.h"
#include "render/renderer.h"

/* How many points the surface has: 96 stretches of ground between them. */
enum { GROUND_POINTS = 97 };

typedef struct Ground {
    float y[GROUND_POINTS];   /* the surface's y at each point; point i is at x = i * width / (GROUND_POINTS - 1) */
    float width;              /* how far the points reach, from x = 0 (the field's width) */
} Ground;

/* Flat ground 'width' wide with its surface at 'y'. */
void ground_flat(Ground *g, float width, float y);

/* Raises the land by 'height' between x0 and x1, with a smooth ramp 'ramp'
 * units wide outside each end (a wide ramp makes a hill, a narrow one a
 * plateau with steep sides). A negative height digs a dip. Raises add up. */
void ground_raise(Ground *g, float x0, float x1, float height, float ramp);

/* The surface's y at 'x' (the straight line between the two points around
 * it). Left of the first point or right of the last, that end's y. */
float ground_y_at(const Ground *g, float x);

typedef struct Body {
    Vec2 pos, prev_pos;   /* prev_pos: where it was before the last step (for smooth drawing) */
    Vec2 vel;             /* units per second; the caller sets vel.x to walk and vel.y (negative) to jump */
    bool on_ground;       /* standing on the surface after the last step */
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

/* Draws the land as vectors: a fill from the surface down to 'bottom' and a
 * neon line along the surface. (A game with ground art draws its own
 * sprites over the same height map.) */
void ground_draw(const Ground *g, Renderer *r, float bottom, Color line, Color fill, float line_width);
