/* =============================================================================
 * game/world_boss_lantern.c: the ABYSS LANTERN, Tidelight Reef's guardian
 * (DESIGN.md 4, "Bosses"; what the guardians share is in world_bosses.c)
 *
 * A deep-sea creature of light that drifts to and fro across the upper
 * field with a glowing LURE hanging under it. While it lives the field goes
 * DARK: only what is near a light can be seen (the lure, the Pruner, shots,
 * lumens, Coils: world_draw_bosses.c draws the darkness; the rules
 * only keep how dark it is, in Boss.dark).
 *   LIT     the lure glows and is its weak point: every shot on it hurts.
 *   HIDDEN  after tune.lantern_hide_hits hits (or lantern_lit_time seconds)
 *           it puts the lure out: nothing can hurt it, the field is at its
 *           darkest, and it PULLS THE FIELD AROUND: lantern_pull_rows rows
 *           of crystals light up as a warning for lantern_pull_warn
 *           seconds, then slide sideways by lantern_pull_cells cells
 *           (crystals pushed off the edge are gone). Lanes the player had
 *           opened are lanes no more.
 * Then the lure lights again. It calls plain Coils while it lives (in the
 * dark, a Coil is only seen by its head's glow).
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/tuning.h"

static const Color PULL_SPARK = { 0.3f, 0.95f, 0.9f, 1.0f };   /* reef teal (art direction: colours stay in code) */

/* Where the body and the lure are at time 't' of the fight: a slow sine
 * across the field, a little bob, and the lure swinging under it. */
static void place(Boss *b)
{
    const float t = b->time;
    b->pos  = vec2((float)GAME_WIDTH * 0.5f + tune.lantern_drift * SDL_sinf(t * tune.lantern_drift_speed),
                   tune.lantern_y + tune.lantern_bob * SDL_sinf(t * 1.3f));
    b->weak = vec2(b->pos.x + tune.lantern_lure_swing * SDL_sinf(t * 2.1f), b->pos.y + tune.lantern_lure_drop);
}

static void begin(World *w)
{
    Boss *b = &w->boss;
    place(b);
    b->open = true;                         /* it arrives with its lure lit */
    b->state_time = tune.lantern_lit_time;
}

/* Slides row 'row' of the field sideways by 'by' cells (negative: left).
 * Every array that describes a CRYSTAL moves with it; what describes the
 * SQUARE (barren ground) stays. The row is copied out first and written
 * back shifted, so no cell is read after it was overwritten. */
static void shift_row(World *w, int row, int by)
{
    Grid *g = &w->grid;
    Uint8 cells[GRID_COLS], hp[GRID_COLS];
    Uint16 regrow[GRID_COLS];
    bool dimmed[GRID_COLS], blight[GRID_COLS];
    for (int col = 0; col < GRID_COLS; col++) {
        if (g->thread[row][col]) return;   /* a Weaver's thread holds this row where it is */
    }
    SDL_memcpy(cells, g->cells[row], sizeof cells);
    SDL_memcpy(hp, g->hp[row], sizeof hp);
    SDL_memcpy(regrow, g->regrow[row], sizeof regrow);
    SDL_memcpy(dimmed, g->dimmed[row], sizeof dimmed);
    SDL_memcpy(blight, g->blight[row], sizeof blight);
    for (int col = 0; col < GRID_COLS; col++) {
        const int from = col - by;           /* the cell that slides INTO 'col' */
        const bool comes = from >= 0 && from < GRID_COLS && cells[from] != CELL_EMPTY && !g->barren[row][col];
        g->cells[row][col]  = comes ? cells[from] : (Uint8)CELL_EMPTY;
        g->hp[row][col]     = comes ? hp[from] : 0;
        g->regrow[row][col] = comes ? regrow[from] : 0;
        g->dimmed[row][col] = comes && dimmed[from];
        g->blight[row][col] = comes && blight[from];
        if (comes) g->flash[row][col] = (Uint8)SDL_clamp(tune.crystal_flash_ticks, 0, 255);
    }
}

static void pull_field(World *w)
{
    Boss *b = &w->boss;
    for (int i = 0; i < tune.lantern_pull_rows; i++) {
        const int row = b->pull_row + i;
        if (row <= tune.coil_entry_row || row >= grid_root_row()) continue;   /* never the root zone: the Pruner is there */
        shift_row(w, row, b->pull_dir * tune.lantern_pull_cells[b->phase]);
        particles_sparks(&w->particles, vec2(b->pull_dir > 0 ? (float)GAME_WIDTH : 0.0f, grid_cell_center(0, row).y), PULL_SPARK, 6, -1.0f);
    }
    world_add_trauma(w, tune.trauma_bloom);
    world_emit(w, EVT_GUARDIAN_ATTACK, BOSS_ATTACK_PULL, b->pos.x);
}

/* The lure goes out: hidden for a while, and the pull is announced. */
static void hide(World *w)
{
    Boss *b = &w->boss;
    boss_set_open(w, false, tune.lantern_hide_time[b->phase]);
    const int rows = SDL_max(tune.lantern_pull_rows, 1);
    const int first = tune.coil_entry_row + 2, last = grid_root_row() - rows;
    b->pull_row  = rng_range(&w->rng, first, SDL_max(last, first) + 1);
    b->pull_dir  = rng_range(&w->rng, 0, 2) == 0 ? -1 : 1;
    b->pull_warn = tune.lantern_pull_warn;
    world_emit(w, EVT_GUARDIAN_ATTACK, BOSS_ATTACK_PULL_WARN, b->pos.x);
}

static void update(World *w, float dt)
{
    Boss *b = &w->boss;
    place(b);
    /* The dark comes on smoothly, deeper while the lure is out. */
    const float want = b->open ? tune.lantern_dark[b->phase] : SDL_min(1.0f, tune.lantern_dark[b->phase] + tune.lantern_dark_hidden);
    b->dark += SDL_clamp(want - b->dark, -tune.lantern_dark_rate * dt, tune.lantern_dark_rate * dt);
    b->state_time -= dt;
    if (b->open && (b->state_time <= 0.0f || b->lure_hits >= tune.lantern_hide_hits[b->phase])) {
        hide(w);
    } else if (!b->open && b->state_time <= 0.0f) {
        b->lure_hits = 0;
        boss_set_open(w, true, tune.lantern_lit_time);
    }
    if (b->pull_warn > 0.0f) {
        b->pull_warn -= dt;
        if (b->pull_warn <= 0.0f) pull_field(w);
    }
}

static bool shot(World *w, Vec2 p)
{
    Boss *b = &w->boss;
    /* Only the lit lure stops a shot: the body is light and water, and a
     * dark lure isn't there to be hit. */
    if (!b->open || !boss_point_in(p, b->weak, tune.lantern_lure_radius)) return false;
    b->lure_hits++;
    boss_damage(w, 1, p);
    return true;
}

static void lance(World *w, float x, float half)
{
    Boss *b = &w->boss;
    if (SDL_fabsf(b->weak.x - x) <= half + tune.lantern_lure_radius) boss_damage(w, tune.boss_lance_damage, b->weak);   /* lit or not */
}

static bool aim(const World *w, float *x)
{
    *x = w->boss.weak.x;
    return w->boss.open;   /* hidden: nothing to aim at */
}

const BossOps BOSS_LANTERN_OPS = {
    .name = "THE ABYSS LANTERN", .hint = "SHOOT ITS LURE WHILE IT GLOWS",
    .coil_type = COIL_PLAIN,   /* plain ones: in the dark they are hard enough to see without fading too */
    .begin = begin, .update = update, .shot = shot, .lance = lance, .blast = NULL, .aim = aim,
};
