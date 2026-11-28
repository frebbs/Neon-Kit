/* =============================================================================
 * game/world_boss_matriarch.c: the BLOOM MATRIARCH, Ember Hollow's guardian
 * (DESIGN.md 4, "Bosses"; what the guardians share is in world_bosses.c)
 *
 * A huge crystal flower at the top of the field, swaying slowly from side
 * to side. Its PETALS are its shield, and they open and close on a cycle:
 *   CLOSED  every shot that reaches the flower glances off a petal;
 *   OPEN    the petals spread and the HEART in the middle can be hit (a
 *           shot that passes between the spread petals flies on).
 * Each time the petals CLOSE it throws a VOLLEY of seeds across the field.
 * A seed flies to a cell and sprouts there into a BLOOM crystal, unless it
 * is shot on the way (tune.score_seed, like the Sower's). Blooms burst, so
 * a field full of them is dangerous and useful at once. It calls ARMOURED
 * Coils while it lives (world_bosses.c). As its health goes the cycle gets
 * quicker and the volleys bigger (the per-phase rows in tuning.cfg).
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/tuning.h"

static const Color PETAL_SPARK = { 1.0f, 0.35f, 0.45f, 1.0f };   /* ember rose (art direction: colours stay in code) */
static const Color SEED_SPARK  = { 1.0f, 0.6f, 0.25f, 1.0f };

static void begin(World *w)
{
    Boss *b = &w->boss;
    b->pos = b->weak = vec2((float)GAME_WIDTH * 0.5f, tune.matriarch_y);
    b->open = false;
    b->state_time = tune.matriarch_closed_time[0];
}

/* One seed towards a random cell between the flower and the root zone. */
static void throw_seed(World *w)
{
    Boss *b = &w->boss;
    for (int i = 0; i < BOSS_SEED_MAX; i++) {
        BossSeed *s = &b->seeds[i];
        if (s->active) continue;
        const int col = rng_range(&w->rng, 1, GRID_COLS - 1);
        const int row = rng_range(&w->rng, tune.coil_entry_row + 5, grid_root_row());
        *s = (BossSeed){ .active = true, .pos = b->pos, .prev_pos = b->pos, .target = grid_cell_center(col, row),
                         .col = col, .row = row };
        return;
    }
}

/* A seed has landed: a bloom grows there if the cell is free. */
static void sprout(World *w, BossSeed *s)
{
    s->active = false;
    if (w->grid.cells[s->row][s->col] != CELL_EMPTY || w->grid.thread[s->row][s->col]) return;
    grid_set(&w->grid, s->col, s->row, CELL_BLOOM);   /* (does nothing on a barren square) */
    if (!grid_has_crystal(&w->grid, s->col, s->row)) return;
    particles_sparks(&w->particles, s->target, SEED_SPARK, 5, -1.0f);
    world_emit(w, EVT_SEED_SPROUTED, 1, s->target.x);
}

static void move_seeds(World *w, float dt)
{
    for (int i = 0; i < BOSS_SEED_MAX; i++) {
        BossSeed *s = &w->boss.seeds[i];
        if (!s->active) continue;
        s->prev_pos = s->pos;
        Vec2 to = vec2_sub(s->target, s->pos);
        float left = vec2_length(to), step = tune.matriarch_seed_speed * dt;
        if (left <= step) {
            s->pos = s->target;
            sprout(w, s);
        } else {
            s->pos = vec2_add(s->pos, vec2_scale(to, step / left));   /* 'step' units along the way there */
        }
    }
}

static void update(World *w, float dt)
{
    Boss *b = &w->boss;
    b->pos.x = (float)GAME_WIDTH * 0.5f + tune.matriarch_sway * SDL_sinf(b->time * tune.matriarch_sway_speed);
    b->weak  = b->pos;
    b->state_time -= dt;
    if (b->state_time <= 0.0f && b->open) {
        /* The petals close, and it throws its seeds as they do. */
        boss_set_open(w, false, tune.matriarch_closed_time[b->phase]);
        for (int i = 0; i < tune.matriarch_volley[b->phase]; i++) throw_seed(w);
        world_emit(w, EVT_GUARDIAN_ATTACK, BOSS_ATTACK_VOLLEY, b->pos.x);
    } else if (b->state_time <= 0.0f) {
        boss_set_open(w, true, tune.matriarch_open_time[b->phase]);
    }
    move_seeds(w, dt);
}

static void kill_seed(World *w, BossSeed *s)
{
    s->active = false;
    particles_sparks(&w->particles, s->pos, SEED_SPARK, 6, -1.0f);
    world_add_score(w, tune.score_seed, s->pos.x);
    world_emit(w, EVT_SEED_SHOT, tune.score_seed, s->pos.x);
}

static bool shot(World *w, Vec2 p)
{
    Boss *b = &w->boss;
    for (int i = 0; i < BOSS_SEED_MAX; i++) {
        BossSeed *s = &b->seeds[i];
        if (s->active && boss_point_in(p, s->pos, tune.matriarch_seed_radius)) {
            kill_seed(w, s);
            return true;
        }
    }
    if (!b->open) {                              /* closed: the petals are a shield */
        if (!boss_point_in(p, b->pos, tune.matriarch_shield_radius)) return false;
        particles_sparks(&w->particles, p, PETAL_SPARK, 3, 1.0f);
        boss_glance(w, p);
        return true;
    }
    if (!boss_point_in(p, b->pos, tune.matriarch_core_radius)) return false;   /* between the spread petals */
    boss_damage(w, 1, p);
    return true;
}

static void lance(World *w, float x, float half)
{
    Boss *b = &w->boss;
    for (int i = 0; i < BOSS_SEED_MAX; i++) {
        BossSeed *s = &b->seeds[i];
        if (s->active && SDL_fabsf(s->pos.x - x) <= half + tune.matriarch_seed_radius) kill_seed(w, s);
    }
    /* The beam goes through the petals, open or closed. */
    if (SDL_fabsf(b->pos.x - x) <= half + tune.matriarch_core_radius) boss_damage(w, tune.boss_lance_damage, b->pos);
}

/* A LUMEN BURST takes the seeds in its reach. */
static void blast(World *w, Vec2 centre, float radius)
{
    for (int i = 0; i < BOSS_SEED_MAX; i++) {
        BossSeed *s = &w->boss.seeds[i];
        if (s->active && boss_point_in(s->pos, centre, radius)) kill_seed(w, s);
    }
}

static bool aim(const World *w, float *x)
{
    *x = w->boss.pos.x;   /* under the flower, open or not: it is ready when the petals part */
    return true;
}

/* This guardian's row of the table in world_bosses.c: the name of each
 * function here is its address ('.update = update' stores a pointer to the
 * function above). */
const BossOps BOSS_MATRIARCH_OPS = {
    .name = "THE BLOOM MATRIARCH", .hint = "HIT THE HEART WHILE THE PETALS ARE OPEN",
    .coil_type = COIL_ARMOURED,
    .begin = begin, .update = update, .shot = shot, .lance = lance, .blast = blast, .aim = aim,
};
