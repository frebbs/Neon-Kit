/* =============================================================================
 * render3d/mesh3d_oriented.h: a 3D vector shape turned any way round
 *
 * mesh3_draw (mesh3d.h) turns a shape by a yaw: right for a tree or a tower.
 * mesh3_draw_oriented does the same job for a shape with a full ORIENTATION
 * (a Basis3 from render3d/orient3d.h): a craft that banks and loops, a
 * tumbling rock. The Mesh3 data and its Mesh3Style are the same ones.
 *
 * It can also leave out the faces turned AWAY from the camera (back-face
 * culling). On a closed shape those are always hidden by the near faces, so
 * not drawing them saves about half the triangles and stops the far side's
 * outlines flickering through where two faces sort closely. For that the
 * shape's faces must all be WOUND the same way: seen from outside the
 * shape, each face's corners a, b, c go CLOCKWISE. (With x east, y up,
 * z north the direction cross(b - a, c - a) then points out of the shape.)
 *
 * Two entry points, one for each kind of camera: View3 (yaw and pitch) and
 * View3R (which can roll).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "render/renderer.h"
#include "render3d/mesh3d.h"
#include "render3d/orient3d.h"
#include "render3d/view3d.h"

/* How an oriented mesh is drawn: mesh3d.h's style and two switches. A
 * struct INSIDE a struct: 'base' is a whole Mesh3Style stored here (not a
 * pointer to one), set as .base = { .palette = ..., ... } or by assigning
 * an existing style to it. Fields left out are false. */
typedef struct Mesh3OrientedStyle {
    Mesh3Style base;
    bool cull_back;       /* leave out faces turned away from the camera: closed shapes with
                             clockwise faces only (see above); the mesh's Lines are always drawn */
    bool light_one_side;  /* a face turned away from the light keeps only 'ambient'. False: lit by
                             its slope whichever side faces the light, as mesh3_draw does. Needs
                             the same clockwise faces */
} Mesh3OrientedStyle;

/* Draws 'mesh' with its origin at 'pos', 'scale' times its own size (more
 * than 0), turned so its own +x, +y and +z point along basis->right, ->up
 * and ->forward. If any point is nearer than the near plane the mesh is not
 * drawn. With the basis of a yaw alone (basis3_from_yaw_pitch_roll(yaw, 0,
 * 0)) and both switches off it draws what mesh3_draw draws. Nothing is kept:
 * every pointer is only read during the call. */
void mesh3_draw_oriented(Renderer *r, const View3 *v, const Mesh3 *mesh, Vec3 pos, float scale, const Basis3 *basis,
                         const Mesh3OrientedStyle *style);

/* The same through a camera that can roll. */
void mesh3_draw_oriented_roll(Renderer *r, const View3R *v, const Mesh3 *mesh, Vec3 pos, float scale, const Basis3 *basis,
                              const Mesh3OrientedStyle *style);
