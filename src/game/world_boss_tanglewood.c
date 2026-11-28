/* =============================================================================
 * game/world_boss_tanglewood.c: TANGLEWOOD, Circuit Orchard's guardian
 * (DESIGN.md 4, "Bosses"; what the guardians share is in world_bosses.c)
 *
 * A knot of living circuitry at the top of the field. It can't be hurt
 * while it is wound tight. It sends VINES down chosen lanes (columns): a
 * vine starts as a ROOT node at the top of its lane and grows one cell
 * every tune.tangle_grow_time seconds, eating any crystal in its way.
 *   - Shots pass through a vine's stem; what takes hits is its ROOT
 *     (tangle_root_hits; the lance cuts every root in its beam at once).
 *   - A CUT vine withers: some of its cells turn into crystals, the core
 *     RECOILS (it is open, and can be hurt, for tangle_open_time seconds)
 *     and SINKS a row lower, so each cut brings it nearer the Pruner.
 *   - A vine that reaches the root zone TAKES ROOT there: a hedge of THORN
 *     crystals (8 hits each, and the square is barren afterwards) across
 *     the top of the root zone in its lane. That costs no life, only room
 *     and firing lanes: the fairer of the two punishments DESIGN.md offers.
 * From its second phase a vine may bring a Weaver with it. It calls ROOT
 * Coils while it lives. A Seed Mine a vine grows onto cuts that vine.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/tuning.h"

static const Color VINE_SPARK = { 0.5f, 1.0f, 0.35f, 1.0f };   /* circuit green (art direction: colours stay in code) */

/* The row every root node sits in: just under the Coils' entry row. */
static int root_node_row(void)
{
    return tune.coil_entry_row + 1;
}

static Vec2 root_node_pos(const BossVine *v)
{
    return grid_cell_center(v->col, root_node_row());
}

static Vec2 vine_tip(const BossVine *v)
{
    return grid_cell_center(v->col, root_node_row() + v->length);
}

static void begin(World *w)
{
    Boss *b = &w->boss;
    b->pos = b->weak = vec2((float)GAME_WIDTH * 0.5f, tune.tangle_y);
    b->attack_timer = tune.tangle_vine_gap[0] * 0.3f;   /* the first vine soon after it arrives */
}

/* A new vine in a free lane: not beside another vine, not under the core. */
static void start_vine(World *w)
{
    Boss *b = &w->boss;
    BossVine *slot = NULL;
    int active = 0;
    for (int i = 0; i < BOSS_VINE_MAX; i++) {
        if (b->vines[i].active) active++;
        else if (slot == NULL) slot = &b->vines[i];
    }
    if (slot == NULL || active >= tune.tangle_vines[b->phase]) return;
    for (int tries = 0; tries < 16; tries++) {
        const int col = rng_range(&w->rng, 2, GRID_COLS - 2);
        bool taken = SDL_abs(col - GRID_COLS / 2) < 4;
        for (int i = 0; i < BOSS_VINE_MAX; i++) taken = taken || (b->vines[i].active && SDL_abs(b->vines[i].col - col) < 3);
        if (taken) continue;
        *slot = (BossVine){ .active = true, .col = col, .hits = tune.tangle_root_hits[b->phase], .grow = tune.tangle_grow_time[b->phase] };
        world_emit(w, EVT_GUARDIAN_ATTACK, BOSS_ATTACK_VINE, root_node_pos(slot).x);
        if (b->phase >= 1 && rng_float01(&w->rng) < tune.tangle_weaver_chance) weaver_spawn_now(w);   /* threads may come with it */
        return;
    }
}

/* The root of vine 'v' is cut: it withers (some cells into crystals), and
 * the core recoils: open for a while, and a row lower. */
static void cut_vine(World *w, BossVine *v)
{
    Boss *b = &w->boss;
    for (int i = 1; i <= v->length; i++) {
        const int row = root_node_row() + i;
        particles_debris(&w->particles, grid_cell_center(v->col, row), VINE_SPARK, 3);
        if (rng_float01(&w->rng) < tune.tangle_wither_chance) world_grow_crystal_at(w, v->col, row);
    }
    particles_explosion(&w->particles, root_node_pos(v), VINE_SPARK);
    v->active = false;
    b->vines_cut++;
    world_add_score(w, tune.score_vine, root_node_pos(v).x);
    world_emit(w, EVT_VINE_CUT, b->vines_cut, root_node_pos(v).x);
    boss_set_open(w, true, tune.tangle_open_time);
}

/* Vine 'v' has reached the root zone: a hedge of thorns across the zone's
 * top row, centred on its lane (never on the Pruner), and the vine is gone. */
static void take_root(World *w, BossVine *v)
{
    const int row = grid_root_row();
    for (int i = 0; i < tune.tangle_thorns; i++) {
        const int col = v->col - tune.tangle_thorns / 2 + i;
        if (!grid_in_bounds(col, row) || w->grid.cells[row][col] != CELL_EMPTY) continue;
        if (w->pruner.alive && pruner_touches_cell(&w->pruner, col, row)) continue;
        grid_set(&w->grid, col, row, CELL_THORN);
        particles_sparks(&w->particles, grid_cell_center(col, row), VINE_SPARK, 5, -1.0f);
    }
    v->active = false;
    world_add_trauma(w, tune.trauma_bloom);
    world_emit(w, EVT_GUARDIAN_ATTACK, BOSS_ATTACK_VINE_ROOTED, grid_cell_center(v->col, row).x);
}

/* One more cell: it eats the crystal there. */
static void grow_vine(World *w, BossVine *v)
{
    v->length++;
    const int row = root_node_row() + v->length;
    if (row >= grid_root_row()) {
        take_root(w, v);
        return;
    }
    if (!grid_has_crystal(&w->grid, v->col, row)) return;
    w->grid.cells[row][v->col]  = CELL_EMPTY;
    w->grid.hp[row][v->col]     = 0;
    w->grid.blight[row][v->col] = false;
    w->grid.dimmed[row][v->col] = false;
    particles_debris(&w->particles, grid_cell_center(v->col, row), VINE_SPARK, 4);
}

/* A Seed Mine under a vine's tip goes off and cuts that vine. */
static bool tip_on_mine(World *w, const BossVine *v)
{
    for (int i = 0; i < MINE_MAX; i++) {
        SeedMine *m = &w->rewards.mines[i];
        if (!m->active || !boss_point_in(vine_tip(v), m->pos, tune.mine_radius)) continue;
        m->active = false;
        particles_explosion(&w->particles, m->pos, VINE_SPARK);
        world_emit(w, EVT_MINE_TRIPPED, 0, m->pos.x);
        return true;
    }
    return false;
}

static void update(World *w, float dt)
{
    Boss *b = &w->boss;
    /* The core eases down to its row: one lower for every vine cut. */
    const float want_y = tune.tangle_y + (float)SDL_min(b->vines_cut, tune.tangle_sink_max) * GRID_CELL;
    b->pos.y += (want_y - b->pos.y) * SDL_min(1.0f, tune.tangle_sink_rate * dt);
    b->weak = b->pos;
    if (b->open) {
        b->state_time -= dt;
        if (b->state_time <= 0.0f) boss_set_open(w, false, 0.0f);   /* wound tight again */
    }
    b->attack_timer -= dt;
    if (b->attack_timer <= 0.0f) {
        b->attack_timer = tune.tangle_vine_gap[b->phase];
        start_vine(w);
    }
    for (int i = 0; i < BOSS_VINE_MAX; i++) {
        BossVine *v = &b->vines[i];
        if (!v->active) continue;
        v->grow -= dt;
        if (v->grow <= 0.0f) {
            v->grow = tune.tangle_grow_time[b->phase];
            grow_vine(w, v);
        }
        if (v->active && tip_on_mine(w, v)) cut_vine(w, v);
    }
}

static bool shot(World *w, Vec2 p)
{
    Boss *b = &w->boss;
    for (int i = 0; i < BOSS_VINE_MAX; i++) {
        BossVine *v = &b->vines[i];
        if (!v->active || !boss_point_in(p, root_node_pos(v), tune.tangle_root_radius)) continue;
        if (--v->hits <= 0) cut_vine(w, v);
        else boss_glance(w, p);            /* a chip off the root: not through yet */
        return true;
    }
    if (!boss_point_in(p, b->pos, tune.tangle_core_radius)) return false;
    if (b->open) boss_damage(w, 1, p);
    else boss_glance(w, p);
    return true;
}

static void lance(World *w, float x, float half)
{
    Boss *b = &w->boss;
    for (int i = 0; i < BOSS_VINE_MAX; i++) {
        BossVine *v = &b->vines[i];
        if (v->active && SDL_fabsf(root_node_pos(v).x - x) <= half + GRID_CELL * 0.5f) cut_vine(w, v);
    }
    if (SDL_fabsf(b->pos.x - x) <= half + tune.tangle_core_radius) boss_damage(w, tune.boss_lance_damage, b->pos);
}

/* A LUMEN BURST cuts the vines whose tips it reaches. */
static void blast(World *w, Vec2 centre, float radius)
{
    for (int i = 0; i < BOSS_VINE_MAX; i++) {
        BossVine *v = &w->boss.vines[i];
        if (v->active && boss_point_in(vine_tip(v), centre, radius)) cut_vine(w, v);
    }
}

static bool aim(const World *w, float *x)
{
    const Boss *b = &w->boss;
    *x = b->pos.x;
    if (b->open) return true;                       /* the core, while it can be hurt */
    int longest = -1;
    for (int i = 0; i < BOSS_VINE_MAX; i++) {       /* else the vine nearest the root zone */
        const BossVine *v = &b->vines[i];
        if (!v->active || v->length <= longest) continue;
        longest = v->length;
        *x = root_node_pos(v).x;
    }
    return longest >= 0;
}

const BossOps BOSS_TANGLEWOOD_OPS = {
    .name = "TANGLEWOOD", .hint = "CUT A VINE AT ITS ROOT AND THE CORE OPENS",
    .coil_type = COIL_ROOT,
    .begin = begin, .update = update, .shot = shot, .lance = lance, .blast = blast, .aim = aim,
};
