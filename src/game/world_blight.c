/* =============================================================================
 * game/world_blight.c: the Blight Wisp, blight and frenzy (DESIGN.md 4)
 *
 * From tune.wisp_first_wave a Wisp crosses the field every wisp_gap_min..max
 * seconds on a sine path, and each crystal it passes over (plain or lumen;
 * never a bloom) may become BLIGHTED (wisp_infect_chance). Blight:
 *   - SPREADS: every blight_spread_time seconds one blighted crystal (picked
 *     at random) infects one of its four neighbours, up to blight_max;
 *   - never regrows (grid.c), and a blighted lumen pays no harvest;
 *   - FRENZIES Coils: a head next to a blighted crystal makes its Coil
 *     faster (frenzy_speed) for frenzy_time seconds;
 *   - is SHOT CLEAN: a shot that reaches a blighted crystal doesn't chip
 *     it, it cleanses it, and every blighted crystal touching it too
 *     (score_cleanse each). Breaking a blighted crystal ends its blight too.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/tuning.h"

static const Color BLIGHT_SPARK  = { 0.55f, 1.0f, 0.3f, 1.0f };   /* toxic green */
static const Color CLEANSE_SPARK = { 0.8f, 1.0f, 1.0f, 1.0f };    /* clean white-cyan */

static const int NEAR4[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };

bool wisp_spawn_now(World *w)
{
    Wisp *o = wisp_spawn(&w->critters, &w->rng);
    if (o == NULL) return false;
    const float x = o->dir > 0.0f ? 0.0f : (float)GAME_WIDTH;
    world_emit(w, EVT_WISP_ARRIVED, 0, x);
    rewards_maybe_elite(w, &o->elite, &o->hp, x);   /* from elite_first_wave: perhaps an Elite */
    return true;
}

static int blight_count(const Grid *g)
{
    int n = 0;
    for (int row = 0; row < GRID_ROWS; row++) {
        for (int col = 0; col < GRID_COLS; col++) n += g->blight[row][col];
    }
    return n;
}

/* True if the crystal in (col, row) can be blighted: plain or lumen, not yet. */
static bool can_blight(const Grid *g, int col, int row)
{
    if (!grid_in_bounds(col, row) || g->blight[row][col]) return false;
    return g->cells[row][col] == CELL_CRYSTAL || g->cells[row][col] == CELL_LUMEN;
}

static void infect(World *w, int col, int row, bool by_wisp)
{
    w->grid.blight[row][col] = true;
    Vec2 at = grid_cell_center(col, row);
    particles_sparks(&w->particles, at, BLIGHT_SPARK, 4, -1.0f);
    world_emit(w, EVT_BLIGHT_SPREAD, by_wisp ? 1 : 0, at.x);
}

bool blight_infect(World *w, int col, int row)
{
    if (!can_blight(&w->grid, col, row) || blight_count(&w->grid) >= tune.blight_max) return false;
    infect(w, col, row, false);
    return true;
}

static void wisps_infect(World *w)
{
    for (int i = 0; i < WISP_MAX; i++) {
        const Wisp *o = &w->critters.wisps[i];
        int col, row, pcol, prow;
        if (!o->alive || !grid_cell_at(o->pos, &col, &row)) continue;
        /* Only on ENTERING a cell, so each crystal gets one roll per pass. */
        if (grid_cell_at(o->prev_pos, &pcol, &prow) && pcol == col && prow == row) continue;
        if (!can_blight(&w->grid, col, row) || blight_count(&w->grid) >= tune.blight_max) continue;
        if (rng_float01(&w->rng) < tune.wisp_infect_chance) infect(w, col, row, true);
    }
}

/* One blighted crystal, picked at random, infects one neighbour. Counting
 * then picking the n-th keeps it a fair pick with no list to store. */
static void spread(World *w)
{
    int total = blight_count(&w->grid);
    if (total == 0 || total >= tune.blight_max) return;
    int pick = rng_range(&w->rng, 0, total);
    for (int row = 0; row < GRID_ROWS; row++) {
        for (int col = 0; col < GRID_COLS; col++) {
            if (!w->grid.blight[row][col] || pick-- > 0) continue;
            int first = rng_range(&w->rng, 0, 4);   /* try the neighbours from a random one */
            for (int k = 0; k < 4; k++) {
                int c = col + NEAR4[(first + k) % 4][0], r = row + NEAR4[(first + k) % 4][1];
                if (can_blight(&w->grid, c, r)) {
                    infect(w, c, r, false);
                    return;
                }
            }
            return;   /* hemmed in: no spread this time */
        }
    }
}

/* A Coil head next to blight goes frenzied. */
static void frenzy_coils(World *w)
{
    for (int k = 0; k < COIL_MAX; k++) {
        Coil *c = &w->coils.coils[k];
        if (!c->active) continue;
        const CoilSegment *h = &w->coils.segs[c->first];
        for (int i = 0; i < 4; i++) {
            int col = h->col + NEAR4[i][0], row = h->row + NEAR4[i][1];
            if (!grid_in_bounds(col, row) || !w->grid.blight[row][col]) continue;
            if (c->frenzy <= 0.0f) world_emit(w, EVT_COIL_FRENZIED, 0, grid_cell_center(h->col, h->row).x);
            c->frenzy = tune.frenzy_time;
            break;
        }
    }
}

void blight_update(World *w, float dt)
{
    if (w->phase == PHASE_PLAYING &&
        creatures_due(w, CREATURE_WISP, &w->wisp_timer, dt, tune.wisp_first_wave, tune.wisp_gap_min, tune.wisp_gap_max,
                      wisp_count(&w->critters), tune.wisp_max_alive)) {
        wisp_spawn_now(w);
    }
    wisps_move(&w->critters, dt);
    if (w->phase == PHASE_HARVEST_RUN || w->phase == PHASE_GAME_OVER) return;   /* the run's field has no blight */
    wisps_infect(w);
    if (w->phase != PHASE_PLAYING) return;
    w->blight_timer -= dt;
    if (w->blight_timer <= 0.0f) {
        w->blight_timer = tune.blight_spread_time;
        spread(w);
    }
    frenzy_coils(w);
}

static void kill_wisp(World *w, int i)
{
    Wisp *o = &w->critters.wisps[i];
    particles_explosion(&w->particles, o->pos, BLIGHT_SPARK);
    world_combo_hit(w, o->pos.x);
    int points = rewards_creature_points(tune.score_wisp, o->elite);
    world_add_score(w, points, o->pos.x);
    world_emit(w, EVT_WISP_SHOT, points, o->pos.x);
    o->alive = false;
    rewards_creature_killed(w, CREATURE_WISP, o->pos, o->elite);   /* perhaps a capsule */
}

bool wisps_shot(World *w, Vec2 p)
{
    int i = wisp_at(&w->critters, p, tune.wisp_hit_radius);
    if (i < 0) return false;
    Wisp *o = &w->critters.wisps[i];
    if (!rewards_elite_absorbs(w, &o->hp, o->pos)) kill_wisp(w, i);   /* (an Elite takes several hits) */
    return true;
}

void wisps_lance(World *w, float x, float half, float below_y)
{
    for (int i = 0; i < WISP_MAX; i++) {
        const Wisp *o = &w->critters.wisps[i];
        if (o->alive && SDL_fabsf(o->pos.x - x) <= half + tune.wisp_hit_radius && o->pos.y < below_y) kill_wisp(w, i);
    }
}

bool blight_seed(World *w, int col, int row)
{
    if (!grid_in_bounds(col, row) || w->grid.blight[row][col]) return false;
    if (w->grid.cells[row][col] == CELL_EMPTY) {
        if (w->grid.thread[row][col]) return false;
        grid_set(&w->grid, col, row, CELL_CRYSTAL);    /* a plain crystal for the blight to live in (not on barren ground) */
    }
    if (!can_blight(&w->grid, col, row)) return false;
    infect(w, col, row, false);
    return true;
}

bool blight_shot(World *w, int col, int row)
{
    if (!grid_in_bounds(col, row) || !w->grid.blight[row][col]) return false;
    int cleansed = 0;
    /* The crystal hit and every blighted crystal around it (8 neighbours). */
    for (int r = row - 1; r <= row + 1; r++) {
        for (int c = col - 1; c <= col + 1; c++) {
            if (!grid_in_bounds(c, r) || !w->grid.blight[r][c]) continue;
            w->grid.blight[r][c] = false;
            particles_sparks(&w->particles, grid_cell_center(c, r), CLEANSE_SPARK, 6, -1.0f);
            cleansed++;
            bosses_cleansed(w, c, r);   /* the Blight Heart counts the ones in its ring */
        }
    }
    Vec2 at = grid_cell_center(col, row);
    world_add_score(w, tune.score_cleanse * cleansed, at.x);
    world_emit(w, EVT_BLIGHT_CLEANSED, cleansed, at.x);
    return true;
}
