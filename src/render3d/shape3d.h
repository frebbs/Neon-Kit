/* =============================================================================
 * render3d/shape3d.h: small solid shapes for the 3D pass, placed by a frame
 *
 * Bodies, props, pickups and a gun in view can be built from a few simple
 * solids: boxes, prisms (columns of a few sides) and four-sided pyramids,
 * each placed by a FRAME: a point and three directions of length 1 at right
 * angles (x to the right, y up, z ahead, as the camera's axes). A limb is a
 * frame made from its parent's (moved to the joint, then turned a little),
 * so a whole body is a tree of frames, each built from the one above it.
 *
 * Every face is given its own outward normal, so it is lit as a solid. The
 * shapes are drawn through depth3_polygon (render3d/depth3d.h), with no
 * allocation: a face's corners are a small array on the stack. They work in
 * a collecting Depth3 too (depth3_begin_collect), so a game's drawing of its
 * things can be tested headless. Optional: nothing here runs unless called.
 *
 * Used by halls/ and Neon FPV (bodies, a gun in view, pickups), and by
 * render3d/props3d.h, which builds its crates and figures from these. Pure
 * functions: the frame helpers return new values; the shape_ functions
 * only add faces to 'd', the Depth3 being drawn into (borrowed for the call).
 *
 * Example (from halls/game/scene_draw.c):
 *     const Frame3 f = frame3_yaw(c, 0.0f);
 *     shape_box_in(d, &f, vec3(0, 0, 0), vec3((hi.x - lo.x) * 0.5f, 0.02f, (hi.z - lo.z) * 0.5f),
 *                  (Paint){ { 0.2f, 1.0f, 0.5f, 1 }, 1.2f * pulse });
 *     // a frame moved, turned and scaled: a gun in view (from Neon FPV's game/viewmodel.c)
 *     const Frame3 g = frame3_turn(frame3_move(eye, at), -kick * tune.viewmodel_kick_pitch, -0.06f, 0.0f);
 *     shape_prism_in(d, &g, vec3(x, 0.01f, 0.1f), 0.0115f, 0.095f, 8, dark);   // a barrel along z
 * ============================================================================= */
#pragma once

#include "render/color.h"     /* color_mix */
#include "render3d/depth3d.h"
#include "render3d/depth3d_mesh.h"   /* Depth3Instance, for frame3_instance */

/* A place and a way of facing: 'o' the origin, x / y / z its axes (length
 * 1), and 's' a scale: what is placed in it is s times its given size (the
 * gun in view is modelled at a natural size and shown smaller). */
typedef struct Frame3 {
    Vec3  o, x, y, z;
    float s;
} Frame3;

/* The colour and glow of a surface (Depth3Vertex's albedo and emissive). */
typedef struct Paint {
    Color color;
    float glow;
} Paint;

/* An upright frame at 'o' facing 'yaw' (0: +z, a quarter turn: +x). */
Frame3 frame3_yaw(Vec3 o, float yaw);
/* A frame from three axes as given (each should be length 1, at right angles). */
Frame3 frame3_axes(Vec3 o, Vec3 x, Vec3 y, Vec3 z);
/* The same frame, everything placed in it 'k' times smaller or larger. */
Frame3 frame3_scaled(Frame3 f, float k);
/* A point given in the frame's own coordinates (times its scale), in the world. */
Vec3 frame3_point(const Frame3 *f, Vec3 local);
/* A direction given in the frame's coordinates, in the world (not scaled). */
Vec3 frame3_dir(const Frame3 *f, Vec3 local);
/* An instance of a retained mesh (render3d/depth3d_mesh.h) placed by the
 * frame: the mesh's origin at 'o', its axes the frame's times its scale,
 * white tint, glow 1. A lander or a planet modelled round its own origin,
 * drawn where its frame says:
 *     const Depth3Instance at = frame3_instance(&f);
 *     depth3_mesh_draw(d, &g_lander, &at); */
Depth3Instance frame3_instance(const Frame3 *f);
/* The same axes and scale, the origin moved to 'local' (a point in the frame). */
Frame3 frame3_move(Frame3 f, Vec3 local);
/* Turned about its OWN axes, in this order: 'pitch' about x (positive tips
 * y towards z: a nod forward), 'yaw' about y (positive turns z towards x:
 * to the right), 'roll' about z (positive tips y towards x: a lean right). */
Frame3 frame3_turn(Frame3 f, float pitch, float yaw, float roll);

/* THE BOX: centre 'c', axes ax / ay / az (length 1, at right angles), half
 * sizes 'h' along them. Six faces. */
void shape_box(Depth3 *d, Vec3 c, Vec3 ax, Vec3 ay, Vec3 az, Vec3 h, Paint p);
/* A box in a frame: its centre at 'c' in the frame's coordinates, its axes the frame's. */
void shape_box_in(Depth3 *d, const Frame3 *f, Vec3 c, Vec3 h, Paint p);
/* A box from 'top' half size to 'bottom' half size (x and z; y is the
 * half height): a tapered block, such as a chest wider than the waist. */
void shape_taper_in(Depth3 *d, const Frame3 *f, Vec3 c, float half_y, float top_x, float top_z, float bottom_x,
                    float bottom_z, Paint p);
/* A prism of 'sides' sides (3..12) round the frame's z axis through 'c',
 * from c.z - half_len to c.z + half_len, 'radius' to its corners. */
void shape_prism_in(Depth3 *d, const Frame3 *f, Vec3 c, float radius, float half_len, int sides, Paint p);
/* A pyramid on a square base: the base's centre 'base' (half size 'half'
 * across the frame's x and y), its tip 'len' along the frame's z. */
void shape_spike_in(Depth3 *d, const Frame3 *f, Vec3 base, float half, float len, Paint p);
/* A flat quad facing the eye: centre 'c', the camera's right and up
 * (depth3_camera_axes), 'half' its half size; its normal points back at the eye. */
void shape_quad_facing(Depth3 *d, Vec3 c, Vec3 right, Vec3 up, float half, Paint p);
/* A thin flat strip from 'a' to 'b', 'half_a' wide either side at a and
 * 'half_b' at b, turned to face 'eye' as well as it can (a streak, a tracer). */
void shape_streak(Depth3 *d, Vec3 a, Vec3 b, float half_a, float half_b, Vec3 eye, Paint p);

/* A VEIL: a soft see-through disc facing the eye (a puff of smoke or dust,
 * a fireball), centre 'c', 'radius' to its rim, 'sides' corners (3..12)
 * turned by 'turn' radians; 'right' and 'up' are the camera's axes. Its
 * middle has the see-through given (0 solid .. 1 gone); towards the rim it
 * thins to nothing over the look's veil_soft_edge of the radius (Depth3Look,
 * depth3_set_look), so it has no hard edge; and every corner thins away as
 * it comes within the look's veil_near_fade metres of 'eye', gone at its
 * veil_near (the near plane), so a puff
 * the camera passes through never fills the view as a solid sheet. Its
 * vertices carry the see-through as a VEIL (DEPTH3_VEIL + s): a veil casts
 * no shadow. Ignores depth3_set_see_through. */
void shape_veil(Depth3 *d, Vec3 c, Vec3 eye, Vec3 right, Vec3 up, float radius, int sides, float turn, float see_through,
                Paint p);
