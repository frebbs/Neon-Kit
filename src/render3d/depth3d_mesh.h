/* =============================================================================
 * render3d/depth3d_mesh.h: retained meshes, drawn many times by instancing
 *
 * OPTIONAL, beside the streamed vertices of render3d/depth3d.h: a game that
 * never calls depth3_mesh_init pays nothing (no pipeline, no buffer).
 *
 * WHY. The lit pass's own vertices are written by the CPU every frame and
 * copied to the GPU again (depth3_polygon, the shapes): fine for what moves
 * or changes, wasteful for what does not. A rock drawn 700 times is the same
 * few hundred vertices 700 times, rebuilt and re-sent every frame. A MESH is
 * made ONCE from an array of Depth3Vertex and kept in a GPU buffer of its
 * own; each frame the game only says where its copies go (an INSTANCE: a
 * place, three axes, a tint and a glow, optionally a glow colour and a
 * see-through, 80 bytes on the GPU), and depth3_end draws all
 * the copies of one mesh in ONE draw ("instancing"): the GPU repeats the
 * mesh for each instance, moving every vertex by that instance's transform.
 *
 * THE TRANSFORM (Depth3Instance): a vertex p of the mesh goes to
 *     pos + x * p.x + y * p.y + z * p.z
 * so x, y and z are where the mesh's own axes go, and their lengths scale it
 * (any 3 x 3 basis: turned, scaled, stretched, even mirrored). Its NORMAL is
 * moved by the inverse transpose of that basis (worked out in the shader by
 * cross products, so it stays at right angles to the surface under a
 * stretch), then made length 1. The albedo is times 'tint', the glow times
 * 'glow'. A GLOW COLOUR (zero by default) makes the glow that colour
 * instead of the tinted albedo's, so a lit window, a lamp's bulb or a hit
 * flash glows in its own colour while the surface keeps its tint (and such a
 * copy keeps casting its shadow, whatever its glow). A SEE-THROUGH (0 by
 * default) leaves out that share of the copy's pixels, as
 * depth3_set_see_through does for streamed faces. Patterns and detail pictures are drawn from the WORLD position
 * (kit_depth3d.frag): each copy of a rock shows a different patch of the
 * rock pattern, and a moving copy's pattern slides over it.
 *
 * MAKING A MESH from shape code: draw it into a COLLECTING pass
 * (depth3_begin_collect) round the origin, then give those vertices to
 * depth3_mesh_init. Anything that draws into a Depth3 (props3_rock, the
 * shapes) can make a mesh that way.
 *
 * SHADOWS: an instance added before depth3_end_casters casts a shadow, one
 * added after does not (as streamed vertices); all are drawn in the shadow
 * pass by instancing too. A vertex that would not cast streamed (the sky,
 * glow above 0.5, see-through above a half) does not cast here either.
 *
 * OWNERSHIP AND LIFETIME: the caller owns the Depth3Mesh struct; the mesh
 * owns its GPU buffer and a CPU copy of its vertices (48 bytes each:
 * kept so a collecting pass can draw it, and the tests can count it), both
 * freed by depth3_mesh_release. It borrows the pass's device: release it
 * before depth3_shutdown. A mesh must stay alive until the depth3_end of
 * every frame it was drawn in (the pass keeps a pointer to it until then).
 * The instance list is fixed (DEPTH3_MAX_INSTANCES a frame, allocated once
 * with the first mesh): no allocation per frame.
 *
 * CULLING (render3d/depth3d_cull.h): depth3_mesh_init puts a sphere round
 * the mesh; depth3_end places it with each copy and leaves the copy out of
 * every pass that cannot show it: the main pass when it is outside the
 * camera's view, a shadow map when it is outside that map or its shadow
 * cannot fall on anything in view. A copy may also be given a REACH
 * (depth3_mesh_draw_reach): drawn only within a distance of the eye, or
 * while it spans enough pixels; a game picks a simpler mesh far off with
 * depth3_instance_bounds and depth3_projected_radius. A collecting pass
 * culls nothing: it writes every copy, so tests count them as before.
 *
 * TESTS AND HEADLESS: on a collecting pass, or one with no GPU, a mesh is
 * its CPU copy only, and depth3_mesh_draw into a collecting pass writes the
 * moved vertices (depth3_instance_vertex, the shader's arithmetic on the
 * CPU) into the caller's array, counted and checked like any others.
 *
 * Example (as Neon World's rocks would use it):
 *     static Depth3Vertex shape[4096];            // built once, round the origin
 *     Depth3 collect;
 *     depth3_begin_collect(&collect, shape, 4096);
 *     (void)depth3_begin(&collect, NULL);
 *     shape_box(&collect, vec3(0, 0, 0), vec3(1, 0, 0), vec3(0, 1, 0), vec3(0, 0, 1), vec3(0.5f, 0.3f, 0.4f), grey);
 *     static Depth3Mesh rock;                     // the game's, for the run
 *     (void)depth3_mesh_init(&rock, &g_pass, shape, collect.count);
 *     // each frame, between depth3_begin and depth3_end:
 *     for (int i = 0; i < rock_count; i++) {
 *         const Depth3Instance at = depth3_instance(rocks[i].pos, rocks[i].yaw, rocks[i].size);
 *         depth3_mesh_draw(&g_pass, &rock, &at);
 *     }
 *     depth3_mesh_release(&rock);                 // in the GPU shutdown hook, before depth3_shutdown
 * ============================================================================= */
#pragma once

#include "render3d/depth3d.h"

/* Instances a frame, all meshes together (80 bytes each on the GPU: 640 KB, once). */
enum { DEPTH3_MAX_INSTANCES = 32768 };   /* a 4 km city: buildings, windows, lamps, ground tiles (8192 before 0.33) */

/* A mesh kept on the GPU. The caller owns the struct (a static or a field;
 * never copied while in use); its fields are the mesh's own: read them,
 * change nothing. Zeroed by a failed depth3_mesh_init and by
 * depth3_mesh_release, so a zeroed mesh is a safe "nothing". */
typedef struct Depth3Mesh {
    SDL_GPUDevice *gpu;        /* BORROWED: the pass's device (NULL: a CPU-only mesh) */
    SDL_GPUBuffer *buffer;     /* OWNED: the vertices on the GPU (NULL when CPU-only) */
    Depth3Vertex  *vertices;   /* OWNED: the CPU copy, 'count' of them */
    Uint32         count;      /* vertices: whole triangles, a multiple of 3 */
    Vec3           centre;     /* a sphere round every vertex, in the mesh's own space (for culling) ... */
    float          radius;     /* ... its centre (the middle of the vertices' box) and radius */
} Depth3Mesh;

/* Where one copy of a mesh goes this frame, and how it is coloured (a
 * value, copied by depth3_mesh_draw). */
typedef struct Depth3Instance {
    Vec3  pos;        /* where the mesh's origin goes */
    Vec3  x, y, z;    /* where its axes go; their lengths are its scale along each */
    Color tint;       /* its albedo times r, g, b (1, 1, 1: as made; a is unused) */
    float glow;       /* its emissive times this (1: as made) */
} Depth3Instance;

/* More about how one copy looks (depth3_mesh_draw_look; a value, copied).
 * All zero: exactly depth3_mesh_draw. On purpose a struct of its own
 * rather than more fields in Depth3Instance: games fill that one with
 * positional initialisers, which would then warn (-Wmissing-field-initializers). */
typedef struct Depth3InstanceLook {
    Color glow_color;    /* 0, 0, 0: the glow is the tinted albedo's colour, as made. Else the glow (the mesh's
                          * emissive times the instance's 'glow') is THIS colour (HDR), the tint stays on the
                          * surface, and the copy casts its shadow whatever its glow; a is unused */
    float see_through;   /* 0 = solid .. 1 = gone: screen-door see-through over the mesh's own (as
                          * depth3_set_see_through); over a half, no shadow */
} Depth3InstanceLook;

/* Makes 'm' (out: zeroed first) from 'count' vertices (whole triangles: a
 * multiple of 3, at least 3, at most DEPTH3_MAX_VERTICES), COPIED: the
 * caller's array may go after the call. On a pass with a GPU it is uploaded
 * into a buffer of its own (the first mesh also makes the pass's mesh
 * pipeline and instance buffers); on a collecting pass or one with no GPU
 * it is the CPU copy only. 'd' is BORROWED for the call. Allocates (once:
 * call it at set-up, not every frame). False (logged, 'm' zeroed): bad
 * arguments, no memory, or the GPU refused. */
bool depth3_mesh_init(Depth3Mesh *m, Depth3 *d, const Depth3Vertex *vertices, Uint32 count);

/* Frees the mesh's buffer and CPU copy and zeroes 'm'; safe on a zeroed mesh, and twice. */
void depth3_mesh_release(Depth3Mesh *m);

/* An instance at 'pos' turned 'yaw' about y (0: the mesh's +z faces +z, a
 * quarter turn: +x, as frame3_yaw and the camera), 'scale' times its size,
 * white tint, glow 1. */
Depth3Instance depth3_instance(Vec3 pos, float yaw, float scale);

/* Vertex 'v' of a mesh as instance 'in' draws it: moved, its normal turned
 * (the inverse transpose, length 1), its albedo tinted, its glow scaled,
 * its see-through joined with the look's (1 - (1 - a)(1 - b)); the
 * pattern as it was. The same arithmetic as kit_depth3d_mesh.vert: a
 * collecting pass draws with it, tests check it. 'look' may be NULL (none);
 * on purpose a Depth3Vertex has no glow colour, so here the glow keeps the
 * albedo's colour. */
Depth3Vertex depth3_instance_vertex_look(const Depth3Instance *in, const Depth3InstanceLook *look, const Depth3Vertex *v);
/* depth3_instance_vertex_look with no look. */
Depth3Vertex depth3_instance_vertex(const Depth3Instance *in, const Depth3Vertex *v);

/* How far a copy is drawn (depth3_mesh_draw_reach; a value, copied). A
 * zero leaves that limit out. Both apply to the shadow maps too, so a copy
 * gone from the picture leaves no shadow behind. */
typedef struct Depth3Reach {
    float max_distance;   /* drawn while its sphere's centre is at most this far from the eye */
    float min_pixels;     /* drawn while its sphere's radius spans at least this many game pixels (depth3_projected_radius) */
} Depth3Reach;

/* The sphere round copy 'in' of 'm' in the world: its centre (out) and
 * radius (returned), as the culling places it. With
 * depth3_projected_radius, how a game picks a level of detail. */
float depth3_instance_bounds(const Depth3Mesh *m, const Depth3Instance *in, Vec3 *centre);

/* Adds one copy of 'm' this frame (between depth3_begin and depth3_end), as
 * 'in' places it ('m' must stay alive until depth3_end; 'in' is copied). A
 * copy added after depth3_end_casters casts no shadow. On a collecting pass
 * its vertices are written, moved, into the caller's array (all, or none
 * and counted in 'dropped'). Refused, counted in d->instances_dropped:
 * outside a frame, an empty mesh, a CPU-only mesh on a GPU pass, or the
 * frame's list is full. */
void depth3_mesh_draw(Depth3 *d, const Depth3Mesh *m, const Depth3Instance *in);

/* depth3_mesh_draw with a reach: the copy is left out of every pass when
 * it is farther than reach->max_distance or spans fewer than
 * reach->min_pixels ('reach' copied; NULL: no limit, as depth3_mesh_draw).
 * A collecting pass ignores the reach (it has no eye) and writes the copy. */
void depth3_mesh_draw_reach(Depth3 *d, const Depth3Mesh *m, const Depth3Instance *in, const Depth3Reach *reach);
/* The same, with a glow colour and a see-through of the copy's own ('look'
 * copied; NULL or all zero: depth3_mesh_draw). A lamp's bulb glowing in its
 * light's colour, a lit window, a ghost fading out, a hit flash. */
void depth3_mesh_draw_look(Depth3 *d, const Depth3Mesh *m, const Depth3Instance *in, const Depth3InstanceLook *look);
/* Both at once: a reach (NULL: none) and a look (NULL: none), each copied. A
 * lamp whose head glows and that is left out past a distance, a lit window
 * that goes when it is a few pixels across. The other three calls are this
 * one with NULLs. */
void depth3_mesh_draw_reach_look(Depth3 *d, const Depth3Mesh *m, const Depth3Instance *in, const Depth3Reach *reach,
                                 const Depth3InstanceLook *look);
