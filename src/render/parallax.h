/* =============================================================================
 * render/parallax.h: far hills that move slower than the world
 *
 * A side-view world feels deep when things far away slide past more slowly
 * than things near: PARALLAX. A ParallaxRidge is one such layer: a line of
 * hills or peaks across the whole screen, filled below, whose shape is a
 * PURE FUNCTION of a seed and of where the camera is. Nothing is stored and
 * nothing is generated ahead: the same camera place always gives the same
 * hills, however far the world has scrolled, forwards or back.
 *
 * A game draws a few of them, the farthest first (slow, pale, tall), in
 * SCREEN coordinates, before its world: after the sky, before
 * camera_begin (render/camera.h).
 *
 * parallax_hash01 is the repeatable "random" number the hills are made
 * from. A game can use it the same way to scatter looks-only things over a
 * world (trees, grass, rocks): give each a slot number and ask. It is
 * core/hash.h's hash_01 under its older name: the same number for the same
 * pair.
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>
#include "render/renderer.h"

typedef struct ParallaxRidge {
    Uint32 seed;         /* which hills: another seed, another skyline */
    float  factor;       /* how much of the camera's movement it follows: 0 stands still (the sky), 1 moves with the world */
    float  base_y;       /* screen y of the lowest a crest can be */
    float  height;       /* how far above base_y the tallest crest can reach, units */
    float  wavelength;   /* units from one big hill to the next */
    float  jagged;       /* 0: rounded hills .. 1: sharp peaks */
    Color  fill;         /* the colour under the crest */
    Color  line;         /* the line along the crest (alpha 0: none) */
    float  line_width;
    float  bottom;       /* the fill reaches down to this screen y */
    float  step;         /* units between two points of the crest (0: 16). Smaller is smoother and costs more vertices */
} ParallaxRidge;

/* A repeatable number in 0 .. just under 1 for the pair (a, b): the same
 * pair always gives the same number, and neighbouring pairs unrelated ones. */
float parallax_hash01(Uint32 a, Uint32 b);

/* How high the crest stands at 'x' along the layer (the layer's own
 * coordinate: screen x + camera x * factor), from 0 (at base_y) to 1 (the
 * full height). */
float parallax_ridge_at(const ParallaxRidge *p, float x);

/* Draws the layer across the screen for a camera at world x 'camera_x':
 * the fill, then the line. 9 vertices a step with no line, 15 with one
 * (about 1800 for the whole screen at the default step). */
void parallax_ridge_draw(Renderer *r, const ParallaxRidge *p, float camera_x);
