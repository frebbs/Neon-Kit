/* =============================================================================
 * render3d/view3d.h: a perspective camera, and points of the world on the
 * screen
 *
 * The engine's renderer draws flat 2D triangles and lines. To show a 3D
 * world, each point is PROJECTED: described from the camera (how far right,
 * up and ahead it is), then divided by "ahead", so far things come closer
 * to the middle of the screen. What covers what is settled by the ORDER of
 * drawing, far things first (render3d/painter3d.h).
 *
 * The camera has a YAW (the compass direction it faces: 0 = north, a
 * quarter turn = east) and a PITCH (how far it looks down from level). It
 * never rolls: the horizon stays level, as a flight game's chase view does.
 *
 * Axes: x east, y up, z north. Screen: x right, y DOWN, in game units.
 *
 * Used by orbit/ (through View3R, render3d/orient3d.h, which wraps one) and
 * Neon Skimmer. A View3 is a small struct the caller owns, filled by
 * view3_init (usually once a frame) and then only read: every other
 * function takes it as 'const View3 *'.
 *
 * Example (from orbit/game/ship.c, then a sketch):
 *     View3 v;
 *     view3_init(&v, vec3(0.0f, depth * 0.35f, -depth), 0.0f, 0.35f, 0.6f,
 *                vec2((float)GAME_WIDTH, (float)GAME_HEIGHT), pos, 0.5f);
 *     Vec2 s;
 *     float d;
 *     if (view3_project(&v, p, &s, &d)) renderer_glow(r, s, 40.0f / d, color);
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/math.h"
#include "render3d/math3d.h"

/* The camera: set by view3_init, then read-only (fill it again to move it). */
typedef struct View3 {
    Vec3  eye;            /* where the camera is */
    float sin_yaw, cos_yaw;       /* the yaw, kept as its sine and cosine */
    float sin_pitch, cos_pitch;   /* the pitch (radians down from level) */
    float focal;          /* screen units from the eye to the picture: from the field of view */
    float near;           /* points nearer than this (along the view) are not drawn */
    Vec2  centre;         /* where the view's middle is on the screen */
    Vec2  screen;         /* the screen's size, for "is it on the screen" */
} View3;

/* A point described from the camera: right of it, up from it, ahead of it. */
typedef struct View3Point {
    float right, up, ahead;
} View3Point;

/* A camera at 'eye' facing 'yaw' and looking 'pitch' down (radians), seeing
 * 'fov' radians across the WIDTH of a screen of size 'screen' whose view
 * middle is at 'centre'; nothing nearer than 'near' is projected. Fills
 * '*v', the caller's. */
void view3_init(View3 *v, Vec3 eye, float yaw, float pitch, float fov, Vec2 screen, Vec2 centre, float near);

/* 'p' described from the camera. */
View3Point view3_from_camera(const View3 *v, Vec3 p);

/* Where 'p' lands on the screen ('*screen'), and how far it is along the
 * view ('*depth', may be NULL); both are the caller's variables. False if it is nearer than the near plane
 * (behind the camera, or too close): then 'screen' is not set. */
bool view3_project(const View3 *v, Vec3 p, Vec2 *screen, float *depth);

/* How far along the view 'p' is (negative: behind the camera). The key for
 * drawing far things first. */
float view3_depth(const View3 *v, Vec3 p);

/* True if a ball of 'radius' round 'centre' can show on the screen and is
 * no farther than 'far' along the view. A cheap test to skip things before
 * projecting their every corner. It may say yes for a ball just off a
 * corner of the screen, never no for one that shows. */
bool view3_sphere_visible(const View3 *v, Vec3 centre, float radius, float far);

/* The camera's facing over the ground (level, length 1), and its right. */
Vec3 view3_forward_flat(const View3 *v);
Vec3 view3_right(const View3 *v);
