/* =============================================================================
 * render/camera.h: a view onto a world bigger than the screen
 *
 * A game's world has its own coordinates ("world units"), and it may be
 * much wider or taller than the 1920 x 1080 screen. The Camera says which
 * part of it is on screen: 'pos' is the world point shown at the centre of
 * the screen, 'zoom' how much bigger than life it is drawn (1 = one world
 * unit is one screen unit; 0.5 shows twice as much world each way).
 *
 * Draw the world between camera_begin and camera_end: everything drawn in
 * between is given in WORLD coordinates and lands in the right place. Draw
 * the HUD after camera_end, in screen coordinates, so it stays put.
 *
 * The camera moves in the game's fixed ticks, like everything else, so it
 * keeps where it was the tick before ('prev_pos') and camera_begin draws
 * from in between the two: scrolling is smooth at any frame rate.
 *
 * A Camera is a few floats: embed it in the World. A game with one screen
 * needs none.
 * ============================================================================= */
#pragma once

#include "core/math.h"
#include "render/renderer.h"

typedef struct Camera {
    Vec2  pos, prev_pos;   /* the world point at the centre of the screen, now and one tick ago */
    float zoom;            /* 1 = life size; below 1 shows more of the world */
} Camera;

/* A camera looking at 'pos' at life size. */
void camera_init(Camera *c, Vec2 pos);

/* One tick of following: moves the camera towards 'target', covering the
 * share 'rate' x dt of the distance left (a high rate sticks to the target,
 * a low one drifts after it; rate x dt of 1 or more jumps straight there). */
void camera_follow(Camera *c, Vec2 target, float rate, float dt);

/* Keeps the VIEW inside the world's edges 'min' .. 'max' (world units): the
 * camera stops before the screen would show anything outside them. A world
 * smaller than the view is centred. Call after camera_follow. */
void camera_clamp(Camera *c, Vec2 min, Vec2 max);

/* The world coordinates of the view's top-left and bottom-right corners. */
void camera_view(const Camera *c, Vec2 *top_left, Vec2 *bottom_right);

/* A point in the world -> where it is on the screen, and the other way
 * (what the mouse is pointing at). */
Vec2 camera_to_screen(const Camera *c, Vec2 world);
Vec2 camera_to_world(const Camera *c, Vec2 screen);

/* Everything drawn from here to camera_end is in world coordinates. 'alpha'
 * (0..1) is how far the frame is between the last tick and the next;
 * 'shake' is added on screen (a screen-shake offset, or zero). */
void camera_begin(const Camera *c, Renderer *r, float alpha, Vec2 shake);

/* Back to screen coordinates (for the HUD). */
void camera_end(Renderer *r);
