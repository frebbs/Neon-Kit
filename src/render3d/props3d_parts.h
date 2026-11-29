/* =============================================================================
 * render3d/props3d_parts.h: the pieces the prop builders share (inside the
 * engine's render3d/props3d*.c only; a game includes render3d/props3d.h)
 *
 * A PROPS3 CONTEXT is how one prop is drawn this frame: where it stands,
 * how far the wind has pushed it, how many faces it gets. Its pieces (a
 * tapering SEGMENT of trunk, a GEM of two pyramids base to base, a FROND
 * strip folded along its midrib) are built at rest and every corner is then
 * moved by the wind (props3i_bend) before it is drawn: the higher above the
 * foot, the further it sways, so a trunk bends from the ground up.
 * Drawing only: each call adds faces to the Depth3 and keeps nothing.
 * ============================================================================= */
#pragma once

#include "render3d/props3d.h"

typedef struct Props3Ctx {
    Depth3 *d;
    Vec3  base;              /* its foot */
    float height;            /* metres the wind's bend is measured over */
    Vec3  wind;              /* how far the wind pushes its top sideways now, metres */
    float flutter;           /* metres leaves bob per metre out from the trunk */
    float phase;             /* its own offset in the wind's time */
    float time;
    int   sides;             /* faces round a segment */
    bool  low;
    int   detail;            /* the detail picture its rock-patterned faces wear */
    float detail_strength;
} Props3Ctx;

/* A context for a prop at 'base' 'height' tall: the wind's push from the
 * view ('share' of it: plants sway more than trunks), its phase from the
 * seed and the place, 6 sides (4 when low). */
Props3Ctx props3i_ctx(Depth3 *d, const Props3View *v, Vec3 base, float height, Uint32 seed, float share,
                      float rate);

/* A corner at rest, moved by the wind. */
Vec3 props3i_bend(const Props3Ctx *p, Vec3 v);

/* A flat face of 'n' corners (3 or 4, in order round it), given at rest and
 * bent. 'inside': a point inside the solid it belongs to, so its normal
 * points away from it; NULL: a leaf, its normal turned to face up. */
void props3i_face(const Props3Ctx *p, const Vec3 *rest, int n, const Vec3 *inside, Paint paint, Depth3Pattern pattern);

/* Two directions at right angles to 'axis' and to each other, length 1. */
void props3i_across(Vec3 axis, Vec3 *u, Vec3 *w);
/* The point at 'angle' on the circle of radius r round c in the plane of u and w. */
Vec3 props3i_ring_point(Vec3 c, Vec3 u, Vec3 w, float r, float angle);

/* A SEGMENT: p->sides faces from a circle of radius 'ra' round 'a' to one of
 * 'rb' round 'b', its corners turned by 'turn' round the axis. */
void props3i_segment(const Props3Ctx *p, Vec3 a, Vec3 b, float ra, float rb, float turn, Paint paint,
                     Depth3Pattern pat);
/* A GEM: two pyramids base to base round 'c', 'sides' corners on a circle of
 * radius 'r' across 'up', one tip 'top' along it, the other 'bottom' against it. */
void props3i_gem(const Props3Ctx *p, Vec3 c, Vec3 up, float r, float top, float bottom, int sides, Paint paint,
                 Depth3Pattern pat);
/* A FROND: a leaf strip from 'from' heading out at 'angle' (round the up
 * axis, 0 north), rising at 'rise' radians and bending down 'droop' a step,
 * 'len' metres over 'steps' steps, 'width' at its widest, its colour from
 * 'root' to 'tip'. */
void props3i_frond(const Props3Ctx *p, Vec3 from, float angle, float rise, float droop, float len, float width,
                   int steps, Paint root, Paint tip);
/* The paint 'k' of the way from a to b (colour and glow). */
Paint props3i_paint_mix(Paint a, Paint b, float k);
