/* =============================================================================
 * game/depth_demo.c: the proving ground for the lit pass's GPU geometry
 * (see depth_demo.h)
 *
 * The rocks stand on a grid of cells round the origin, one in each cell at
 * a place, size and turn from a hash of the cell, so both ways draw exactly
 * the same rocks. The STREAMED way calls props3_rock for each, every frame
 * (as a game without meshes must). The GPU way draws four rock shapes once
 * into a collecting pass, makes a mesh of each (depth3_mesh_init), and each
 * frame only adds an instance per rock (depth3_mesh_draw): 64 bytes instead
 * of a hundred-odd vertices.
 * ============================================================================= */
#include "game/depth_demo.h"

#include <SDL3/SDL.h>
#include "core/hash.h"
#include "render3d/depth3d_mesh.h"
#include "render3d/props3d.h"

enum {
    ROCK_GRID = 27,          /* 27 x 27 cells ... */
    ROCK_COUNT = 700,        /* ... of which the first 700 have a rock */
    ROCK_SHAPES = 4,         /* meshes the GPU way instances */
    SHAPE_VERTICES = 4096,   /* room for one rock's vertices */
};
static const float ROCK_CELL = 4.0f;   /* metres a cell */

typedef enum DemoWay { DEMO_OFF, DEMO_STREAM, DEMO_GPU } DemoWay;

static DemoWay    g_way;
static bool       g_read;
static bool       g_made;
static Depth3Mesh g_rocks[ROCK_SHAPES];

static DemoWay demo_way(void)
{
    if (!g_read) {
        g_read = true;
        const char *v = SDL_getenv("NEON_HALLS_DEPTH_DEMO");   /* borrowed: the environment's */
        g_way = v == NULL ? DEMO_OFF : SDL_strcmp(v, "gpu") == 0 ? DEMO_GPU : SDL_strcmp(v, "stream") == 0 ? DEMO_STREAM : DEMO_OFF;
    }
    return g_way;
}

bool depth_demo_on(void)
{
    return demo_way() != DEMO_OFF;
}

/* A number 0..1 from a cell and a salt. */
static float cell_hash(int x, int z, Uint32 salt)
{
    return hash_lattice01(0x5eedu, (int)salt, x, z);
}

typedef struct DemoRock {
    Vec3   base;
    float  scale;
    Uint32 shape;
} DemoRock;

static DemoRock demo_rock(int i)
{
    const int cx = i % ROCK_GRID - ROCK_GRID / 2, cz = i / ROCK_GRID - ROCK_GRID / 2;
    const float x = ((float)cx + cell_hash(cx, cz, 1u)) * ROCK_CELL, z = ((float)cz + cell_hash(cx, cz, 2u)) * ROCK_CELL;
    return (DemoRock){ vec3(x, 0.0f, z), 0.6f + 1.2f * cell_hash(cx, cz, 4u),
                       (Uint32)(cell_hash(cx, cz, 5u) * (float)ROCK_SHAPES) % ROCK_SHAPES };
}

static Props3View demo_view(void)
{
    Props3View v;
    SDL_memset(&v, 0, sizeof v);
    return v;
}

/* The four rock shapes, drawn once round the origin into a collecting
 * pass, made into meshes on 'd''s GPU. */
static void make_rocks(Depth3 *d)
{
    static Depth3Vertex shape[SHAPE_VERTICES];   /* static: 192 KB is too much for the stack */
    const Props3Rock look = props3_rock_default();
    const Props3View v = demo_view();
    for (Uint32 s = 0; s < ROCK_SHAPES; s++) {
        Depth3 collect;
        depth3_begin_collect(&collect, shape, SHAPE_VERTICES);
        (void)depth3_begin(&collect, NULL);
        props3_rock(&collect, &v, vec3(0.0f, 0.0f, 0.0f), &look, 11u + s * 7u);
        depth3_end(&collect, NULL, NULL);
        (void)depth3_mesh_init(&g_rocks[s], d, shape, collect.count);   /* logged if it fails: that shape is not drawn */
    }
}

static void draw_rocks(Depth3 *d, DemoWay way)
{
    const Props3Rock base_look = props3_rock_default();
    const Props3View v = demo_view();
    for (int i = 0; i < ROCK_COUNT; i++) {
        const DemoRock r = demo_rock(i);
        if (way == DEMO_GPU) {
            const Depth3Instance at = depth3_instance(r.base, 0.0f, r.scale);   /* unturned, as props3_rock draws it */
            depth3_mesh_draw(d, &g_rocks[r.shape], &at);
        } else {
            /* The same rock built on the CPU: its shape's seed, its size (the turn is the seed's own). */
            Props3Rock look = base_look;
            look.size *= r.scale;
            props3_rock(d, &v, r.base, &look, 11u + r.shape * 7u);
        }
    }
}

void depth_demo_draw(Depth3 *d, Vec3 eye)
{
    const DemoWay way = demo_way();
    if (way == DEMO_OFF) return;
    if (!g_made) {
        g_made = true;
        make_rocks(d);
    }
    (void)eye;
    /* The plain: one big flat square under it all. */
    const float s = 200.0f;
    const Vec3 ground[4] = { vec3(-s, 0, -s), vec3(-s, 0, s), vec3(s, 0, s), vec3(s, 0, -s) };
    depth3_polygon(d, ground, 4, vec3(0, 1, 0), (Color){ 0.45f, 0.43f, 0.40f, 1 }, 0.0f, DEPTH3_PATTERN_SAND);
    draw_rocks(d, way);
}

void depth_demo_shutdown(void)
{
    for (int s = 0; s < ROCK_SHAPES; s++) depth3_mesh_release(&g_rocks[s]);
    g_made = false;
}
