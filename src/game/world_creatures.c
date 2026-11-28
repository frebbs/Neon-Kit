/* =============================================================================
 * game/world_creatures.c: the creatures in a session: the Lantern Moth
 * (game/moth.h) here, and the hub that hands every tick, shot and lance on
 * to the Sower (world_sower.c), the Blight Wisp (world_blight.c) and the
 * Weaver (world_weaver.c)
 *
 * From tune.moth_first_wave on, a moth comes every moth_gap_min..max seconds
 * of PLAYING (never in a guardian wave), up to moth_max_alive at once. A
 * moth eats every crystal it flies over; a lumen makes it brighter and worth
 * more. At a wave's end the moths fly off. In the Harvest Run, harmless
 * moths flutter among the lumens for points.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "game/tuning.h"

static const Color MOTH_SPARK = { 1.0f, 0.8f, 0.5f, 1.0f };

void creatures_wave_start(World *w)
{
    moth_swarm_clear(&w->moths);
    w->moth_timer   = tune.moth_gap_min;
    w->sower_timer  = tune.sower_gap_min;
    w->wisp_timer   = tune.wisp_gap_min;
    w->weaver_timer = tune.weaver_every_min;
    /* Flying creatures left over from the last wave are gone; seeds,
     * blight and threads are part of the field, so they stay. */
    SDL_memset(w->critters.sowers, 0, sizeof w->critters.sowers);
    SDL_memset(w->critters.wisps, 0, sizeof w->critters.wisps);
    SDL_memset(w->critters.weavers, 0, sizeof w->critters.weavers);
}

bool creatures_due(World *w, CreatureKind kind, float *timer, float dt, int first_wave, float gap_min, float gap_max, int alive, int max_alive)
{
    if (w->guardian) return false;
    /* The wave's plan may say how often this kind comes (Classic's file:
     * creatures=moth,sower:2). Below 0 it says nothing: the usual rule,
     * from the kind's first wave on. A rate of 2 runs the clock twice as fast. */
    float rate = w->def.creatures[kind];
    if (rate < 0.0f) {
        if (w->wave < first_wave) return false;
        rate = 1.0f;
    }
    if (rate <= 0.0f) return false;
    *timer -= dt * rate;
    if (*timer > 0.0f) return false;
    *timer = gap_min + (gap_max - gap_min) * rng_float01(&w->rng);
    return alive < max_alive;
}

/* The height a hunting moth settles at: the middle of the root zone. */
static float root_zone_middle(void)
{
    return ((float)grid_root_row() + (float)GRID_ROWS) * 0.5f * GRID_CELL;
}

void creatures_spawn_moth(World *w)
{
    Moth *m = moth_spawn(&w->moths, &w->rng, root_zone_middle(), false);
    if (m == NULL) return;
    world_emit(w, EVT_MOTH_ARRIVED, 0, m->pos.x);
    rewards_maybe_elite(w, &m->elite, &m->hp, m->pos.x);   /* from elite_first_wave: perhaps an Elite */
}

static void spawn_moths(World *w, float dt)
{
    if (creatures_due(w, CREATURE_MOTH, &w->moth_timer, dt, tune.moth_first_wave, tune.moth_gap_min, tune.moth_gap_max,
                      moth_count(&w->moths), tune.moth_max_alive)) {
        creatures_spawn_moth(w);
    }
}

/* A hungry moth eats the crystal in the cell under it. */
static void eat(World *w, Moth *m)
{
    int col, row;
    if (m->harmless || !grid_cell_at(m->pos, &col, &row) || !grid_has_crystal(&w->grid, col, row)) return;
    if (w->grid.cells[row][col] == CELL_THORN) return;   /* armoured: too tough to eat */
    bool lumen = w->grid.cells[row][col] == CELL_LUMEN;
    w->grid.cells[row][col] = CELL_EMPTY;
    w->grid.hp[row][col] = 0;
    w->grid.dimmed[row][col] = false;
    w->grid.blight[row][col] = false;   /* the blight goes with the crystal, as in grid_damage (M14 review) */
    w->grid.regrow[row][col] = 0;
    if (lumen) m->lumens++;
    particles_sparks(&w->particles, grid_cell_center(col, row), MOTH_SPARK, lumen ? 8 : 4, -1.0f);
    world_emit(w, EVT_MOTH_ATE, lumen ? 1 : 0, m->pos.x);
}

void creatures_update(World *w, float dt)
{
    if (w->phase == PHASE_PLAYING) spawn_moths(w, dt);
    sowers_update(w, dt);
    blight_update(w, dt);
    weavers_update(w, dt);
    moth_update(&w->moths, w->pruner.pos.x, dt);
    for (int i = 0; i < MOTH_MAX; i++) {
        Moth *m = &w->moths.moths[i];
        if (!m->alive) continue;
        eat(w, m);
        if (w->phase != PHASE_PLAYING || m->harmless || !world_pruner_hittable(w)) continue;
        Vec2 d = vec2_sub(m->pos, w->pruner.pos);
        float touch = tune.moth_touch_radius * world_pruner_hit_scale(w);   /* (a broad craft is easier to touch) */
        if (d.x * d.x + d.y * d.y <= touch * touch) world_kill_pruner(w);
    }
}

/* Moth 'i' is shot (or caught in the lance): points, brighter = more. */
static void kill_moth(World *w, int i)
{
    Moth *m = &w->moths.moths[i];
    int points = rewards_creature_points(tune.score_moth + m->lumens * tune.score_moth_lumen, m->elite);
    particles_explosion(&w->particles, m->pos, MOTH_SPARK);
    world_combo_hit(w, m->pos.x);
    world_add_score(w, points, m->pos.x);
    world_emit(w, EVT_MOTH_SHOT, points, m->pos.x);
    m->alive = false;
    if (!m->harmless) rewards_creature_killed(w, CREATURE_MOTH, m->pos, m->elite);   /* perhaps a capsule (never in a Harvest Run) */
}

bool creatures_shot(World *w, Vec2 p)
{
    int i = moth_at(&w->moths, p, tune.moth_hit_radius);
    if (i >= 0) {
        Moth *m = &w->moths.moths[i];
        if (!rewards_elite_absorbs(w, &m->hp, m->pos)) kill_moth(w, i);   /* (an Elite takes several hits) */
        return true;
    }
    return sowers_shot(w, p) || wisps_shot(w, p) || weavers_shot(w, p);
}

void creatures_lance(World *w, float x, float half, float below_y)
{
    for (int i = 0; i < MOTH_MAX; i++) {
        const Moth *m = &w->moths.moths[i];
        if (m->alive && SDL_fabsf(m->pos.x - x) <= half + tune.moth_hit_radius && m->pos.y < below_y) kill_moth(w, i);
    }
    sowers_lance(w, x, half, below_y);
    wisps_lance(w, x, half, below_y);
    weavers_lance(w, x, half, below_y);
}

void creatures_harvest_run(World *w)
{
    moth_swarm_clear(&w->moths);
    /* The run's field is a different one: nothing else flies, and seeds
     * (which belong to the real field's cells) are dropped. Threads stay
     * listed; their cells come back with the real field after the run. */
    SDL_memset(w->critters.sowers, 0, sizeof w->critters.sowers);
    SDL_memset(w->critters.seeds, 0, sizeof w->critters.seeds);
    SDL_memset(w->critters.wisps, 0, sizeof w->critters.wisps);
    SDL_memset(w->critters.weavers, 0, sizeof w->critters.weavers);
    for (int i = 0; i < tune.harvest_run_moths; i++) {
        float y = (float)(tune.coil_entry_row + 3) * GRID_CELL + rng_float01(&w->rng) * (float)(grid_root_row() - tune.coil_entry_row - 6) * GRID_CELL;
        moth_spawn(&w->moths, &w->rng, y, true);
    }
}

void creatures_scatter(World *w)
{
    moth_scatter(&w->moths);
    critters_scatter(&w->critters);
}
