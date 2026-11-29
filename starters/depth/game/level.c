/* =============================================================================
 * game/level.c: the level, built in code (see level.h)
 *
 * Seen from above (x east, z north; metres):
 *
 *        z 20  +-------- yard wall ---------+
 *              |  tree        [EXIT]        |
 *              |  barrels  walker    tree   |
 *              |  bush       rock     bush  |
 *        z  0  +------+==RED DOOR==+--------+
 *                     | walker barrels|
 *                     | crate         |
 *                     | health  key   |
 *        z -12        +-------------- +
 *              x -10  x -6        x 6     x 10
 *
 * The room is 4 m tall under a ceiling; the yard has walls 5 m tall and the
 * sky. Sizes and places are the level's design, so they stay in code.
 * YOUR GAME: its own level here (or a loader that fills a Level from a file).
 * ============================================================================= */
#include "game/level.h"

#include <SDL3/SDL.h>
#include "render3d/props3d.h"   /* props3_tree_trunk_radius: a trunk's solid matches its drawing */

static const float ROOM_H = 4.0f, YARD_H = 5.0f, WALL = 0.2f, DOOR_W = 1.25f, DOOR_H = 3.0f;

/* A box brush; NULL (and counted in 'dropped') when the array is full. */
static Brush3 *box(Level *l, Vec3 lo, Vec3 hi, Material m)
{
    if (l->brush_count >= LEVEL_MAX_BRUSHES) {
        l->dropped++;
        return NULL;
    }
    Brush3 *b = &l->brushes[l->brush_count++];   /* a pointer INTO the array: valid as long as the Level */
    brush3_box(b, lo, hi, (int)m);
    return b;
}

/* A wall along z at x = 'x' from z0 to z1, and one along x at z = 'z' from x0 to x1. */
static void wall_x(Level *l, float x, float z0, float z1, float h, Material m)
{
    (void)box(l, vec3(x - WALL, 0.0f, z0 - WALL), vec3(x + WALL, h, z1 + WALL), m);
}

static void wall_z(Level *l, float z, float x0, float x1, float h, Material m)
{
    (void)box(l, vec3(x0 - WALL, 0.0f, z - WALL), vec3(x1 + WALL, h, z + WALL), m);
}

/* A wall along x with a doorway from x = -DOOR_W to DOOR_W and a lintel over it. */
static void wall_z_door(Level *l, float z, float x0, float x1, float h, Material m)
{
    (void)box(l, vec3(x0 - WALL, 0.0f, z - WALL), vec3(-DOOR_W, h, z + WALL), m);
    (void)box(l, vec3(DOOR_W, 0.0f, z - WALL), vec3(x1 + WALL, h, z + WALL), m);
    (void)box(l, vec3(-DOOR_W, DOOR_H, z - WALL), vec3(DOOR_W, h, z + WALL), MAT_TRIM);
}

static void thing(Level *l, ThingType type, float x, float z, float size, int kind, Uint32 seed)
{
    if (l->thing_count >= LEVEL_MAX_THINGS) {
        l->dropped++;
        return;
    }
    l->things[l->thing_count++] = (LevelThing){ type, vec3(x, 0.0f, z), 0.0f, size, kind, seed };
}

/* A thing with an invisible square solid round its foot, 'half' wide, 'h' tall. */
static void solid_thing(Level *l, ThingType type, float x, float z, float size, Uint32 seed, float half, float h)
{
    thing(l, type, x, z, size, 0, seed);
    (void)box(l, vec3(x - half, 0.0f, z - half), vec3(x + half, h, z + half), MAT_CLIP);
}

/* A tree, and a six-sided clip prism round its trunk. */
static void tree(Level *l, float x, float z, Props3TreeKind kind, float height, Uint32 seed)
{
    Props3Tree t = props3_tree_default(kind);
    t.height = height;
    thing(l, THING_TREE, x, z, height, (int)kind, seed);
    if (l->brush_count >= LEVEL_MAX_BRUSHES) {
        l->dropped++;
        return;
    }
    brush3_prism(&l->brushes[l->brush_count++], vec3(x, 0.0f, z), props3_tree_trunk_radius(&t) + 0.05f, 3.0f, 6, MAT_CLIP);
}

static void light(Level *l, Vec3 pos, float radius, Color c)
{
    if (l->light_count >= LEVEL_MAX_LIGHTS) {
        l->dropped++;
        return;
    }
    l->lights[l->light_count++] = (LevelLight){ pos, radius, c };
}

/* The shell: the floors, the room's walls and ceiling, the yard's walls, the red door. */
static void build_shell(Level *l, Doors3 *doors)
{
    (void)box(l, vec3(-11, -1, -13), vec3(11, 0, 0), MAT_FLOOR);
    (void)box(l, vec3(-11, -1, 0), vec3(11, 0, 21), MAT_GROUND);
    wall_z(l, -12.0f, -6.0f, 6.0f, ROOM_H, MAT_WALL);
    wall_x(l, -6.0f, -12.0f, 0.0f, ROOM_H, MAT_WALL);
    wall_x(l, 6.0f, -12.0f, 0.0f, ROOM_H, MAT_WALL);
    (void)box(l, vec3(-6.2f, ROOM_H, -12.2f), vec3(6.2f, ROOM_H + 0.4f, 0.0f), MAT_CEILING);
    wall_z_door(l, 0.0f, -10.0f, 10.0f, YARD_H, MAT_STONE);
    wall_x(l, -10.0f, 0.0f, 20.0f, YARD_H, MAT_STONE);
    wall_x(l, 10.0f, 0.0f, 20.0f, YARD_H, MAT_STONE);
    wall_z(l, 20.0f, -10.0f, 10.0f, YARD_H, MAT_STONE);
    /* The door: a slab filling the doorway, thinner than the wall, sliding east into it. */
    (void)doors3_add(doors, vec3(-DOOR_W, 0.0f, -0.1f), vec3(DOOR_W, DOOR_H, 0.1f), vec3(DOOR_W * 2.0f - 0.1f, 0, 0),
                     LEVEL_RED_KEY, MAT_DOOR);
}

/* What stands in the room and the yard. */
static void build_things(Level *l)
{
    light(l, vec3(0, 3.5f, -9), 11.0f, (Color){ 1.3f, 1.1f, 0.85f, 1 });
    light(l, vec3(0, 3.5f, -3), 10.0f, (Color){ 0.55f, 1.15f, 1.2f, 1 });
    thing(l, THING_KEY, 4.5f, -10.0f, 0, LEVEL_RED_KEY, 0);
    thing(l, THING_HEALTH, -4.5f, -10.5f, 0, 0, 0);
    solid_thing(l, THING_CRATE, -4.0f, -4.5f, 1.0f, 0, 0.6f, 1.0f);
    thing(l, THING_BARREL, 4.3f, -2.0f, 0, 1, 0);
    thing(l, THING_BARREL, 4.9f, -1.1f, 0, 1, 0);
    thing(l, THING_WALKER, 2.5f, -2.5f, 0, 0, 11);
    tree(l, -6.5f, 8.0f, PROPS3_TREE_BROADLEAF, 8.0f, 101);
    tree(l, 6.5f, 14.0f, PROPS3_TREE_PINE, 9.5f, 102);
    thing(l, THING_BUSH, -7.5f, 13.5f, 0, 0, 201);
    thing(l, THING_BUSH, 7.5f, 4.0f, 0, 0, 202);
    solid_thing(l, THING_ROCK, 5.0f, 8.5f, 1.3f, 501, 0.55f, 0.9f);
    thing(l, THING_BARREL, -6.0f, 16.5f, 0, 1, 0);
    thing(l, THING_BARREL, -5.1f, 17.0f, 0, 1, 0);
    thing(l, THING_HEALTH, 7.5f, 17.5f, 0, 0, 0);
    thing(l, THING_WALKER, -3.0f, 12.0f, 0, 0, 21);
}

void level_build(Level *l, Doors3 *doors)
{
    SDL_memset(l, 0, sizeof *l);   /* sizeof *l: the whole Level, not the pointer */
    doors3_init(doors, NULL);
    build_shell(l, doors);
    build_things(l);
    l->spawn = vec3(0.0f, 0.0f, -10.0f);
    l->spawn_yaw = 0.0f;   /* north, at the door */
    l->exit_lo = vec3(-1.5f, -0.5f, 15.0f);
    l->exit_hi = vec3(1.5f, 1.0f, 17.5f);
    static const float ROUTE[][2] = { { 2.0f, -9.5f }, { 4.5f, -10.0f }, { 1.0f, -6.0f }, { 0, -1.5f },
                                      { 0, 3.0f }, { 0, 10.0f }, { 0, 16.3f } };
    l->route_count = (int)SDL_arraysize(ROUTE);   /* the array's element count, known at compile time */
    l->route_key = 1;
    for (int i = 0; i < l->route_count; i++) l->route[i] = vec3(ROUTE[i][0], 0.0f, ROUTE[i][1]);
}

void level_trace_brushes(const Level *l, Vec3 start, Vec3 end, Vec3 half, Trace3 *t)
{
    for (int i = 0; i < l->brush_count && !t->all_solid; i++) {
        if (brush3_trace_may_touch(&l->brushes[i], start, end, half)) brush3_trace_clip(t, &l->brushes[i], i, start, end, half);
    }
}

int level_floors(const Level *l, float x, float z, float min_normal_y, float *tops, int max)
{
    (void)min_normal_y;   /* every top here is flat */
    int n = 0;
    for (int i = 0; i < l->brush_count && n < max; i++) {
        const Brush3 *b = &l->brushes[i];
        if (x >= b->mins.x && x <= b->maxs.x && z >= b->mins.z && z <= b->maxs.z) tops[n++] = b->maxs.y;
    }
    return n;
}

Color level_key_color(int key)
{
    static const Color COLORS[2] = { { 0.30f, 0.90f, 0.95f, 1 }, { 1.00f, 0.08f, 0.05f, 1 } };   /* none: teal; red */
    return COLORS[SDL_clamp(key, 0, 1)];
}
