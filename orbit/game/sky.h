/* =============================================================================
 * game/sky.h: what is far away: the stars, the gas giant and its rings, the
 * sun, and the dust that streams past
 *
 * Everything here is drawn through the camera (a View3R, which may roll)
 * but is so far off that it moves only as the camera TURNS: its places are
 * worked out from the eye each frame (eye + a direction x a great
 * distance). Nothing is stored: each star is a hash of its number
 * (render/parallax.h's parallax_hash01), so the sky is the same every
 * frame and costs no memory. The dust is the same idea in a grid of boxes
 * round the eye: one mote per box, where the box's hash puts it, so it
 * slides past as the fighter flies and shows how fast it goes.
 * Shared by the game (scene_draw.c) and the menus (backdrop.c).
 * ============================================================================= */
#pragma once

#include "render/renderer.h"
#include "render3d/orient3d.h"

/* The stars, 'strength' (0..1) bright, twinkling with 'time' (seconds). */
void sky_stars(Renderer *r, const View3R *v, float strength, float time);

/* The sun's glow, the gas giant and its rings. */
void sky_planet(Renderer *r, const View3R *v, float strength);

/* The dust round the eye, streaked along 'vel' (the camera's velocity,
 * metres per second). */
void sky_dust(Renderer *r, const View3R *v, Vec3 vel);
