/* =============================================================================
 * game/world_sower.c: the Sower and its seeds in a session (DESIGN.md 4)
 *
 * From tune.sower_first_wave a Sower drifts in every sower_gap_min..max
 * seconds of play. Every sower_drop_gap seconds it drops a SEED into the
 * empty cell under it (never in the root zone, never on a thread). A seed
 * sprouts into a plain crystal after seed_sprout_time unless it is shot
 * first (seeds are small targets worth score_seed): left alone, a Sower
 * thickens the thicket. Shooting the Sower itself stops it.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "game/tuning.h"

static const Color SEED_SPARK = { 0.7f, 1.0f, 0.4f, 1.0f };   /* lime, like the seed */

bool sower_spawn_now(World *w)
{
    Sower *o = sower_spawn(&w->critters, &w->rng);
    if (o == NULL) return false;
    world_emit(w, EVT_SOWER_ARRIVED, 0, o->pos.x);
    rewards_maybe_elite(w, &o->elite, &o->hp, o->pos.x);   /* from elite_first_wave: perhaps an Elite */
    return true;
}

static bool seed_in(const CritterSet *s, int col, int row)
{
    for (int i = 0; i < SEED_MAX; i++) {
        if (s->seeds[i].active && s->seeds[i].col == col && s->seeds[i].row == row) return true;
    }
    return false;
}

/* Sower 'o' drops a seed in the cell under it, if it may. */
static void drop_seed(World *w, const Sower *o)
{
    int col, row;
    if (!grid_cell_at(o->pos, &col, &row) || grid_in_root_zone(row) || row <= tune.coil_entry_row) return;
    if (w->grid.cells[row][col] != CELL_EMPTY || w->grid.thread[row][col] || seed_in(&w->critters, col, row)) return;
    for (int i = 0; i < SEED_MAX; i++) {
        Seed *s = &w->critters.seeds[i];
        if (s->active) continue;
        *s = (Seed){ .active = true, .col = col, .row = row, .timer = tune.seed_sprout_time };
        world_emit(w, EVT_SEED_DROPPED, 0, o->pos.x);
        return;
    }
}

static void update_seeds(World *w, float dt)
{
    for (int i = 0; i < SEED_MAX; i++) {
        Seed *s = &w->critters.seeds[i];
        if (!s->active) continue;
        s->timer -= dt;
        if (s->timer > 0.0f) continue;
        s->active = false;
        if (w->grid.cells[s->row][s->col] != CELL_EMPTY) continue;   /* something grew there first */
        world_grow_crystal_at(w, s->col, s->row);
        if (grid_has_crystal(&w->grid, s->col, s->row)) world_emit(w, EVT_SEED_SPROUTED, 0, grid_cell_center(s->col, s->row).x);
    }
}

void sowers_update(World *w, float dt)
{
    if (w->phase == PHASE_PLAYING &&
        creatures_due(w, CREATURE_SOWER, &w->sower_timer, dt, tune.sower_first_wave, tune.sower_gap_min, tune.sower_gap_max,
                      sower_count(&w->critters), tune.sower_max_alive)) {
        sower_spawn_now(w);
    }
    sowers_move(&w->critters, dt);
    for (int i = 0; i < SOWER_MAX; i++) {
        Sower *o = &w->critters.sowers[i];
        if (!o->alive || o->life <= 0.0f) continue;   /* a leaving Sower sows no more */
        o->drop_timer -= dt;
        if (o->drop_timer > 0.0f) continue;
        o->drop_timer = tune.sower_drop_gap;
        drop_seed(w, o);
    }
    if (w->phase != PHASE_GAME_OVER) update_seeds(w, dt);
}

static void kill_sower(World *w, int i)
{
    Sower *o = &w->critters.sowers[i];
    particles_explosion(&w->particles, o->pos, SEED_SPARK);
    world_combo_hit(w, o->pos.x);
    int points = rewards_creature_points(tune.score_sower, o->elite);
    world_add_score(w, points, o->pos.x);
    world_emit(w, EVT_SOWER_SHOT, points, o->pos.x);
    o->alive = false;
    rewards_creature_killed(w, CREATURE_SOWER, o->pos, o->elite);   /* perhaps a capsule */
}

static void kill_seed(World *w, int i)
{
    Seed *s = &w->critters.seeds[i];
    Vec2 at = grid_cell_center(s->col, s->row);
    particles_sparks(&w->particles, at, SEED_SPARK, 6, -1.0f);
    world_add_score(w, tune.score_seed, at.x);
    world_emit(w, EVT_SEED_SHOT, tune.score_seed, at.x);
    s->active = false;
}

bool sowers_shot(World *w, Vec2 p)
{
    int i = sower_at(&w->critters, p, tune.sower_hit_radius);
    if (i >= 0) {
        Sower *o = &w->critters.sowers[i];
        if (!rewards_elite_absorbs(w, &o->hp, o->pos)) kill_sower(w, i);   /* (an Elite takes several hits) */
        return true;
    }
    int col, row;
    if (!grid_cell_at(p, &col, &row)) return false;
    for (int k = 0; k < SEED_MAX; k++) {
        const Seed *s = &w->critters.seeds[k];
        if (s->active && s->col == col && s->row == row) {
            kill_seed(w, k);
            return true;
        }
    }
    return false;
}

void sowers_lance(World *w, float x, float half, float below_y)
{
    for (int i = 0; i < SOWER_MAX; i++) {
        const Sower *o = &w->critters.sowers[i];
        if (o->alive && SDL_fabsf(o->pos.x - x) <= half + tune.sower_hit_radius && o->pos.y < below_y) kill_sower(w, i);
    }
    for (int k = 0; k < SEED_MAX; k++) {
        const Seed *s = &w->critters.seeds[k];
        Vec2 at = s->active ? grid_cell_center(s->col, s->row) : vec2(0.0f, 0.0f);
        if (s->active && SDL_fabsf(at.x - x) <= half + GRID_CELL * 0.5f && at.y < below_y) kill_seed(w, k);
    }
}
