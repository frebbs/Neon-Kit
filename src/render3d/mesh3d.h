/* =============================================================================
 * render3d/mesh3d.h: 3D vector shapes
 *
 * The 3D cousin of the engine's render/shape.h: a small solid described as
 * DATA, in its own units with its origin where it stands on the ground
 * (y up). It has
 *   - POINTS: its corners;
 *   - LINES: thin parts (a trunk, an aerial), drawn first, under the rest;
 *   - FACES: triangles, each filled and with chosen edges outlined in neon.
 * Faces are drawn far to near (within the shape) and are opaque, so the
 * outlines on its far side are hidden by its near faces.
 *
 * Colours come from a PALETTE the caller passes, by slot number, so one
 * shape can be drawn in several colour schemes (a healthy tree and a
 * blighted one). A face's fill can be lit by its slope to a light.
 *
 * The shape's tables are 'static const' data in the caller's code: the
 * Mesh3 only points at them (it borrows them; nothing is copied or freed).
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>
#include "render/renderer.h"
#include "render3d/view3d.h"

enum { MESH3_MAX_POINTS = 48, MESH3_MAX_FACES = 48 };

/* Edge flags of a face: which of its three edges get an outline. */
enum { MESH3_EDGE_AB = 1, MESH3_EDGE_BC = 2, MESH3_EDGE_CA = 4, MESH3_EDGES_ALL = 7 };

typedef struct Mesh3Line {
    Uint8 a, b;        /* point numbers */
    Uint8 color;       /* palette slot */
} Mesh3Line;

typedef struct Mesh3Face {
    Uint8 a, b, c;     /* point numbers */
    Uint8 fill;        /* palette slot of the fill */
    Uint8 line;        /* palette slot of the outlines */
    Uint8 edges;       /* MESH3_EDGE_* flags: which edges are outlined */
} Mesh3Face;

typedef struct Mesh3 {
    const Vec3      *points;
    int              point_count;
    const Mesh3Line *lines;
    int              line_count;
    const Mesh3Face *faces;
    int              face_count;
} Mesh3;

/* How a mesh is drawn this time. */
typedef struct Mesh3Style {
    const Color *palette;     /* the colours, by slot */
    float        line_width;  /* outline width on the screen, units, at 'line_ref_depth' */
    float        line_ref_depth;   /* the depth at which lines have that width; 0: always that width */
    float        brightness;  /* times every colour (fog, flashing...) */
    const Vec3  *light;       /* the direction light comes FROM (length 1), or NULL: fills unlit */
    float        ambient;     /* 0..1: the share of a fill's colour that faces away from the light keep */
} Mesh3Style;

/* Draws 'mesh' standing at 'pos', 'scale' times its own size, turned 'yaw'
 * radians (the same sense as the camera's: a quarter turn faces east). If
 * any point is nearer than the near plane the mesh is not drawn. */
void mesh3_draw(Renderer *r, const View3 *v, const Mesh3 *mesh, Vec3 pos, float scale, float yaw, const Mesh3Style *style);
