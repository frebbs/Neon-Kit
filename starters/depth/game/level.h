/* =============================================================================
 * game/level.h: the level, made of brushes, and what stands in it
 *
 * One fixed level, built in code (level_build): a ROOM under a ceiling and
 * a YARD under the sky behind a door locked with the red key, which lies in
 * the room. Walls, floors and the ceiling are convex BRUSHES
 * (physics/brush3d.h); what stands in the level (the key, a health box,
 * barrels, walkers, trees, a bush, a rock, a crate) is a list of THINGS the
 * World and the drawing read. A thing that blocks bodies (a trunk, a crate,
 * a rock) also gets an invisible CLIP brush, so the player, the walkers and
 * the walking map (systems/nav3d.h) all go round it.
 *
 * The level is part of the rules: the same build every time, no randomness
 * (a prop's shape comes from its seed, written here). Ownership: plain fixed
 * arrays inside the World; nothing to free.
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>
#include "physics/brush3d.h"
#include "render/renderer.h"   /* Color */
#include "render3d/math3d.h"
#include "systems/doors3d.h"

enum { LEVEL_MAX_BRUSHES = 48, LEVEL_MAX_THINGS = 32, LEVEL_MAX_LIGHTS = 4, LEVEL_MAX_ROUTE = 12 };

/* What a brush is made of: how it is drawn (game/scene_draw.c). */
typedef enum Material {
    MAT_FLOOR,     /* the room's floor: plates with a grating */
    MAT_WALL,      /* the room's walls: panels */
    MAT_CEILING,
    MAT_GROUND,    /* the yard's sand */
    MAT_STONE,     /* the yard's walls */
    MAT_TRIM,      /* the lintel over the door */
    MAT_CLIP,      /* invisible: the solid round a prop */
    MAT_DOOR,      /* a door's slab (drawn as props3_door) */
    MAT_COUNT
} Material;

/* YOUR GAME: its own kinds of thing (an ammo box, a lamp, a second walker kind). */
typedef enum ThingType {
    THING_KEY,      /* kind: the key's colour (LEVEL_RED_KEY) */
    THING_HEALTH,
    THING_BARREL,   /* kind 0 plain, 1 hazard-striped */
    THING_WALKER,   /* kind 0, the only one: a shambler (a humanoid rig) */
    THING_TREE,     /* kind: a Props3TreeKind */
    THING_BUSH,
    THING_ROCK,
    THING_CRATE,
} ThingType;

typedef struct LevelThing {
    ThingType type;
    Vec3      pos;    /* its foot */
    float     yaw;    /* the way it faces */
    float     size;   /* metres (a tree's height, a rock's or a crate's size) */
    int       kind;   /* see ThingType */
    Uint32    seed;   /* its shape */
} LevelThing;

typedef struct LevelLight {
    Vec3  pos;
    float radius;
    Color color;
} LevelLight;

typedef struct Level {
    Brush3     brushes[LEVEL_MAX_BRUSHES];
    int        brush_count;
    LevelThing things[LEVEL_MAX_THINGS];
    int        thing_count;
    LevelLight lights[LEVEL_MAX_LIGHTS];
    int        light_count;
    Vec3       spawn;
    float      spawn_yaw;
    Vec3       exit_lo, exit_hi;         /* the exit pad: standing on it clears the level */
    Vec3       route[LEVEL_MAX_ROUTE];   /* the demo bot's way through (feet) ... */
    int        route_count;
    int        route_key;                /* ... and which of its points is the key's */
    int        dropped;                  /* brushes, things or lights refused (full): should stay 0 */
} Level;

/* The locked door's key colour (systems/doors3d.h: a key is a number 1..). */
enum { LEVEL_RED_KEY = 1 };

/* Builds the level into 'l' and its door into 'doors' (both emptied first). */
void level_build(Level *l, Doors3 *doors);

/* Sweeps a box (centre start..end, half size) through the level's brushes only. */
void level_trace_brushes(const Level *l, Vec3 start, Vec3 end, Vec3 half, Trace3 *t);

/* The heights of the walkable tops under (x, z): the walking map's question. */
int level_floors(const Level *l, float x, float z, float min_normal_y, float *tops, int max);

/* The colour of a key, for its door, its card and the HUD. */
Color level_key_color(int key);
