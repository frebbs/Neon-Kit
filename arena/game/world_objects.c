/* =============================================================================
 * game/world_objects.c: the arena's crates, platforms and trees
 *
 * OBJECTS are made of the engine's solid blocks (physics/blocks.h): a crate
 * is one block standing on the land, a platform one flat block floating
 * above it. Like the land itself (physics/landgen.h), what stands in a
 * chunk is a PURE FUNCTION of the world's seed and the chunk's number, so
 * the objects are simply put in again whenever the land's window moves,
 * and are the same every time. The one thing that is remembered is which
 * crates were broken.
 *
 * Trees are only looks: they are worked out the same way when drawing and
 * nothing collides with them.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

static const Color CRATE_SPARK = { 1.0f, 0.75f, 0.35f, 1.0f };   /* effect colour (art direction: colours stay in code) */

/* The chunk's own random numbers for its objects: seeded from the world's
 * seed and the chunk's number (and a stream of their own, so they are not
 * the land's). */
static Rng chunk_rng(const World *w, long chunk, Uint64 stream)
{
    Rng rng;
    rng_seed(&rng, w->land.seed ^ ((Uint64)chunk * 0x9E3779B97F4A7C15ull), stream);
    return rng;   /* returned BY VALUE: a small struct, copied to the caller */
}

void world_crate_broken(World *w, long chunk)
{
    /* A ring: 'broken_next' walks round the array, so once it is full each
     * new entry lands on the OLDEST one (that crate will be back, far
     * behind by then). '%' brings the index back to 0 after the last slot. */
    w->broken[w->broken_next] = chunk;
    w->broken_next = (w->broken_next + 1) % BROKEN_MAX;
    if (w->broken_count < BROKEN_MAX) w->broken_count++;
}

bool world_crate_is_broken(const World *w, long chunk)
{
    for (int i = 0; i < w->broken_count; i++) {
        if (w->broken[i] == chunk) return true;
    }
    return false;
}

/* What chunk 'chunk' holds besides its land: on flat chunks sometimes a
 * crate, sometimes a platform; on a plain pool (no bridge) sometimes a
 * platform over the water. */
static void place_chunk(World *w, long chunk)
{
    if (chunk <= 0) return;                       /* the start of the world is left clear */
    const Ground *g = &w->ground;
    const float chunk_w = g->spacing * (float)LAND_CHUNK, x0 = (float)chunk * chunk_w;
    Rng rng = chunk_rng(w, chunk, 9u);
    const float roll = rng_float01(&rng);
    const float x = x0 + chunk_w * rng_float_range(&rng, 0.3f, 0.7f);
    const LandFeature feature = land_chunk_feature(&w->land, chunk);
    if (feature == LAND_FLAT && roll < tune.crate_chance) {
        if (world_crate_is_broken(w, chunk)) return;
        const float half = tune.crate_size * 0.5f;
        blocks_add(&w->objects, vec2(x, ground_y_at(g, x) - half), vec2(half, half), OBJECT_CRATE, chunk);
    } else if ((feature == LAND_FLAT && roll > 1.0f - tune.platform_chance) || (feature == LAND_POOL && roll < tune.platform_chance)) {
        const float mid = x0 + chunk_w * 0.5f;
        blocks_add(&w->objects, vec2(feature == LAND_POOL ? mid : x, w->land.base_y - tune.platform_height),
                   vec2(tune.platform_width * 0.5f, tune.platform_thickness * 0.5f), OBJECT_PLATFORM, chunk);
    }
}

void world_place_objects(World *w)
{
    blocks_clear(&w->objects);
    const long first = land_chunk_at(&w->ground, ground_min_x(&w->ground) + w->ground.spacing * 0.5f);
    for (long c = first; c < first + LAND_WINDOW_CHUNKS; c++) place_chunk(w, c);
}

int world_chunk_trees(const World *w, long chunk, float *xs, int max)
{
    if (chunk <= 0 || max <= 0) return 0;
    const LandFeature feature = land_chunk_feature(&w->land, chunk);
    if (feature == LAND_POOL || feature == LAND_BRIDGED_POOL) return 0;   /* no trees in the water */
    Rng rng = chunk_rng(w, chunk, 11u);
    const float chunk_w = w->ground.spacing * (float)LAND_CHUNK;
    const int count = SDL_min(rng_range(&rng, 0, 3), max);
    /* 'xs' is the caller's array: writing xs[i] fills it in for them. */
    for (int i = 0; i < count; i++) xs[i] = ((float)chunk + rng_float_range(&rng, 0.05f, 0.95f)) * chunk_w;
    return count;
}

bool object_shot(World *w, int index)
{
    Block *k = &w->objects.items[index];
    if (!k->active || k->kind != OBJECT_CRATE) return false;   /* a platform only stops the shot */
    world_crate_broken(w, k->tag);
    particles_debris(&w->particles, k->pos, CRATE_SPARK, 10);
    world_add_trauma(w, tune.trauma_enemy);
    world_emit(w, EVT_CRATE_BROKEN, 0, k->pos.x);
    world_add_score(w, tune.score_crate, k->pos.x);
    if (rng_float01(&w->rng) < tune.crate_pickup_chance) {
        world_drop_pickup(w, (PickupKind)rng_range(&w->rng, 0, PICKUP_KIND_COUNT), k->pos);
    }
    blocks_remove(&w->objects, index);
    return true;
}
