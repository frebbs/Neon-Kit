/* =============================================================================
 * game/world_weaver.c: the Weaver and its threads (DESIGN.md 4)
 *
 * From tune.weaver_first_wave, every weaver_every_min..max seconds of play
 * (while fewer than weaver_max_threads threads stand), a Weaver looks for a
 * GAP: two crystals on one row with weaver_span_min..max empty cells between
 * them, above the root zone. It flies there and SPINS for weaver_spin_time
 * (shoot it then and there's no thread), then a THREAD crosses the gap and
 * the Weaver flies off.
 *
 * A thread fills the cells between its anchors (Grid.thread): shots stop at
 * it and Coils turn at it as at a crystal (grid_blocked). It is CUT when
 * either anchor crystal is broken (score_thread_cut) or by the lance.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "game/tuning.h"

static const Color THREAD_SPARK = { 0.75f, 1.0f, 1.0f, 1.0f };   /* silver-teal, like the Weaver */

static int thread_count(const CritterSet *s)
{
    int n = 0;
    for (int i = 0; i < THREAD_MAX; i++) n += s->threads[i].active;
    return n;
}

/* True if cells col_a+1 .. col_b-1 on 'row' are free for a thread: empty,
 * no thread yet, and no other Weaver is heading for any of them. */
static bool gap_free(const World *w, int row, int col_a, int col_b)
{
    for (int c = col_a + 1; c < col_b; c++) {
        if (w->grid.cells[row][c] != CELL_EMPTY || w->grid.thread[row][c]) return false;
    }
    for (int i = 0; i < WEAVER_MAX; i++) {
        const Weaver *o = &w->critters.weavers[i];
        if (o->alive && o->row == row && o->col_a < col_b && o->col_b > col_a) return false;
    }
    return true;
}

/* Walks every GAP on the field in order: a crystal, then the next crystal
 * to its right on the same row weaver_span_min..max cells further on, in
 * the rows between the entry row and the root zone. Stops at gap number
 * 'stop' (writing it out) or at the end; returns how many it passed. */
static int walk_gaps(const World *w, int stop, int *row, int *col_a, int *col_b)
{
    int n = 0;
    for (int r = tune.coil_entry_row + 2; r <= grid_root_row() - 2; r++) {
        for (int a = 0; a < GRID_COLS; a++) {
            if (!grid_has_crystal(&w->grid, a, r)) continue;
            int b = a + 1;
            while (b < GRID_COLS && w->grid.cells[r][b] == CELL_EMPTY) b++;
            int span = b - a - 1;
            if (b >= GRID_COLS || span < tune.weaver_span_min || span > tune.weaver_span_max || !gap_free(w, r, a, b)) continue;
            if (n++ == stop) {
                *row = r;
                *col_a = a;
                *col_b = b;
                return n;
            }
        }
    }
    return n;
}

/* A gap picked at random from all of them (count them, then walk to the
 * n-th: a fair pick with no list to store). False if the field has none. */
static bool find_gap(World *w, int *row, int *col_a, int *col_b)
{
    int count = walk_gaps(w, -1, row, col_a, col_b);
    if (count == 0) return false;
    walk_gaps(w, rng_range(&w->rng, 0, count), row, col_a, col_b);
    return true;
}

bool weaver_spawn_now(World *w)
{
    int row, a, b;
    if (thread_count(&w->critters) >= tune.weaver_max_threads || !find_gap(w, &row, &a, &b)) return false;
    Weaver *o = weaver_spawn(&w->critters, &w->rng, row, a, b);
    if (o == NULL) return false;
    rewards_maybe_elite(w, &o->elite, &o->hp, o->pos.x);   /* from elite_first_wave: perhaps an Elite */
    return true;
}

/* Marks (or clears) a thread's cells in the grid. */
static void mark_thread(Grid *g, const Thread *t, bool on)
{
    for (int c = t->col_a + 1; c < t->col_b; c++) g->thread[t->row][c] = on;
}

static void cut_thread(World *w, Thread *t)
{
    mark_thread(&w->grid, t, false);
    t->active = false;
    Vec2 mid = vec2_scale(vec2_add(grid_cell_center(t->col_a, t->row), grid_cell_center(t->col_b, t->row)), 0.5f);
    for (int c = t->col_a + 1; c < t->col_b; c++) particles_sparks(&w->particles, grid_cell_center(c, t->row), THREAD_SPARK, 3, 1.0f);
    world_add_score(w, tune.score_thread_cut, mid.x);
    world_emit(w, EVT_THREAD_CUT, 0, mid.x);
}

/* Weaver 'o' has spun long enough: the thread, if its gap is still a gap. */
static void finish_spinning(World *w, Weaver *o)
{
    o->state = WEAVER_LEAVING;
    bool anchored = grid_has_crystal(&w->grid, o->col_a, o->row) && grid_has_crystal(&w->grid, o->col_b, o->row);
    if (!anchored) return;
    for (int c = o->col_a + 1; c < o->col_b; c++) {
        if (w->grid.cells[o->row][c] != CELL_EMPTY || w->grid.thread[o->row][c]) return;   /* filled meanwhile */
    }
    for (int i = 0; i < THREAD_MAX; i++) {
        Thread *t = &w->critters.threads[i];
        if (t->active) continue;
        *t = (Thread){ .active = true, .row = o->row, .col_a = o->col_a, .col_b = o->col_b };
        mark_thread(&w->grid, t, true);
        world_emit(w, EVT_THREAD_SPUN, 0, o->pos.x);
        return;
    }
}

void weavers_update(World *w, float dt)
{
    if (w->phase == PHASE_PLAYING && thread_count(&w->critters) < tune.weaver_max_threads &&
        creatures_due(w, CREATURE_WEAVER, &w->weaver_timer, dt, tune.weaver_first_wave, tune.weaver_every_min, tune.weaver_every_max,
                      weaver_count(&w->critters), tune.weaver_max_alive)) {
        weaver_spawn_now(w);
    }
    weavers_move(&w->critters, dt);
    for (int i = 0; i < WEAVER_MAX; i++) {
        Weaver *o = &w->critters.weavers[i];
        if (!o->alive || o->state != WEAVER_SPINNING) continue;
        if (!o->announced) world_emit(w, EVT_WEAVER_ARRIVED, 0, o->pos.x);
        o->announced = true;
        o->timer -= dt;
        if (o->timer <= 0.0f) finish_spinning(w, o);
    }
    if (w->phase == PHASE_HARVEST_RUN) return;   /* the run's field: the threads' anchors aren't there */
    for (int i = 0; i < THREAD_MAX; i++) {
        Thread *t = &w->critters.threads[i];
        bool anchored = grid_has_crystal(&w->grid, t->col_a, t->row) && grid_has_crystal(&w->grid, t->col_b, t->row);
        if (t->active && !anchored) cut_thread(w, t);
    }
}

static void kill_weaver(World *w, int i)
{
    Weaver *o = &w->critters.weavers[i];
    particles_explosion(&w->particles, o->pos, THREAD_SPARK);
    world_combo_hit(w, o->pos.x);
    int points = rewards_creature_points(tune.score_weaver, o->elite);
    world_add_score(w, points, o->pos.x);
    world_emit(w, EVT_WEAVER_SHOT, points, o->pos.x);
    o->alive = false;
    rewards_creature_killed(w, CREATURE_WEAVER, o->pos, o->elite);   /* perhaps a capsule */
}

bool weavers_shot(World *w, Vec2 p)
{
    int i = weaver_at(&w->critters, p, tune.weaver_hit_radius);
    if (i >= 0) {
        Weaver *o = &w->critters.weavers[i];
        if (!rewards_elite_absorbs(w, &o->hp, o->pos)) kill_weaver(w, i);   /* (an Elite takes several hits) */
        return true;
    }
    int col, row;
    if (!grid_cell_at(p, &col, &row) || !w->grid.thread[row][col]) return false;
    particles_sparks(&w->particles, vec2(p.x, grid_cell_center(col, row).y + GRID_CELL * 0.2f), THREAD_SPARK, 3, 1.0f);
    world_emit(w, EVT_THREAD_HIT, 0, p.x);
    return true;   /* stopped: the thread holds */
}

void weavers_lance(World *w, float x, float half, float below_y)
{
    for (int i = 0; i < WEAVER_MAX; i++) {
        const Weaver *o = &w->critters.weavers[i];
        if (o->alive && SDL_fabsf(o->pos.x - x) <= half + tune.weaver_hit_radius && o->pos.y < below_y) kill_weaver(w, i);
    }
    /* The beam cuts every thread it crosses. */
    for (int i = 0; i < THREAD_MAX; i++) {
        Thread *t = &w->critters.threads[i];
        if (!t->active || grid_cell_center(t->col_a, t->row).y >= below_y) continue;
        float x0 = grid_cell_center(t->col_a, t->row).x, x1 = grid_cell_center(t->col_b, t->row).x;
        if (x + half > x0 && x - half < x1) cut_thread(w, t);
    }
}
