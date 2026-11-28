/* =============================================================================
 * game/world_boss_heart.c: the BLIGHT HEART, Duskheart's guardian
 * (DESIGN.md 4, "Bosses"; what the guardians share is in world_bosses.c)
 *
 * A pulsing heart in the upper middle of the field, closed. Around it lie
 * tune.heart_rings RINGS of the field (bands of cells at a growing distance
 * from it, on its level and below, where shots can reach). Every
 * heart_pulse_gap seconds it PULSES: blight (world_blight.c) breaks out in
 * the ring that is active, in crystals standing there or in new ones it
 * grows. The fight is to HEAL THE FIELD RING BY RING:
 *   - the active ring starts as the OUTERMOST. Cleanse heart_cleanse_need
 *     blighted crystals in it (a shot cleanses the one it hits and those
 *     touching it) and that ring is healed: the next one inwards is active;
 *   - heal the innermost and the heart OPENS for heart_open_time seconds:
 *     now shots at it count. Then it closes and the rings begin again.
 * The blight it leaves spreads and frenzies Coils as blight does, and it
 * calls ROOT Coils, which blight what they pass through, while it lives.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/tuning.h"

/* True if cell (col, row) is in ring 'ring' (0 = the outermost): its
 * distance from the heart's cell lies in that ring's band, and it is on the
 * heart's level or below. */
static bool in_ring(const World *w, int ring, int col, int row)
{
    int hc = 0, hr = 0;
    if (!grid_cell_at(w->boss.pos, &hc, &hr) || row < hr) return false;
    const int from_inside = tune.heart_rings - 1 - ring;   /* the innermost band is number 0 */
    const float inner = tune.heart_ring_first + (float)from_inside * tune.heart_ring_width;
    const float dc = (float)(col - hc), dr = (float)(row - hr);
    const float d = SDL_sqrtf(dc * dc + dr * dr);
    return d > inner && d <= inner + tune.heart_ring_width;
}

/* Blight breaks out in the active ring: up to heart_pulse_count crystals,
 * at random cells of it above the root zone. */
static void pulse(World *w)
{
    Boss *b = &w->boss;
    int hc = 0, hr = 0;
    if (!grid_cell_at(b->pos, &hc, &hr)) return;
    const int reach = (int)(tune.heart_ring_first + (float)tune.heart_rings * tune.heart_ring_width) + 1;
    int placed = 0;
    for (int tries = 0; tries < 60 && placed < tune.heart_pulse_count[b->phase]; tries++) {
        const int col = hc + rng_range(&w->rng, -reach, reach + 1);
        const int row = hr + rng_range(&w->rng, 0, reach + 1);
        if (!grid_in_bounds(col, row) || row >= grid_root_row() || !in_ring(w, b->ring, col, row)) continue;
        if (blight_seed(w, col, row)) placed++;
    }
    world_emit(w, EVT_GUARDIAN_ATTACK, BOSS_ATTACK_PULSE, b->pos.x);
}

static void begin(World *w)
{
    Boss *b = &w->boss;
    b->pos = b->weak = vec2((float)GAME_WIDTH * 0.5f, tune.heart_y);
    b->attack_timer = 0.0f;   /* its first pulse on its first tick: there is always something to heal */
}

static void update(World *w, float dt)
{
    Boss *b = &w->boss;
    if (b->open) {
        b->state_time -= dt;
        if (b->state_time > 0.0f) return;        /* open: it doesn't pulse */
        boss_set_open(w, false, 0.0f);           /* closed again: the rings start over, from the outside */
        b->ring = 0;
        b->ring_cleansed = 0;
        b->attack_timer = 0.0f;
    }
    b->attack_timer -= dt;
    if (b->attack_timer > 0.0f) return;
    b->attack_timer = tune.heart_pulse_gap[b->phase];
    pulse(w);
}

/* A blighted crystal at (col, row) was cleansed (world_blight.c tells us). */
static void cleansed(World *w, int col, int row)
{
    Boss *b = &w->boss;
    if (b->open || !in_ring(w, b->ring, col, row)) return;
    if (++b->ring_cleansed < tune.heart_cleanse_need[b->phase]) return;
    world_emit(w, EVT_RING_HEALED, b->ring, b->pos.x);
    b->ring_cleansed = 0;
    if (++b->ring < tune.heart_rings) return;    /* the next ring inwards */
    boss_set_open(w, true, tune.heart_open_time);
}

static bool shot(World *w, Vec2 p)
{
    Boss *b = &w->boss;
    if (!boss_point_in(p, b->pos, tune.heart_radius)) return false;
    if (b->open) boss_damage(w, 1, p);
    else boss_glance(w, p);
    return true;
}

static void lance(World *w, float x, float half)
{
    Boss *b = &w->boss;
    if (SDL_fabsf(b->pos.x - x) <= half + tune.heart_radius) boss_damage(w, tune.boss_lance_damage, b->pos);
}

static bool aim(const World *w, float *x)
{
    const Boss *b = &w->boss;
    *x = b->pos.x;
    if (b->open) return true;
    /* Closed: the lowest blighted crystal of the active ring (the easiest to reach). */
    for (int row = grid_root_row() - 1; row >= 0; row--) {
        for (int col = 0; col < GRID_COLS; col++) {
            if (!w->grid.blight[row][col] || !in_ring(w, b->ring, col, row)) continue;
            *x = grid_cell_center(col, row).x;
            return true;
        }
    }
    return false;
}

bool boss_heart_in_ring(const World *w, int col, int row)
{
    return w->boss.kind == GUARDIAN_HEART && w->boss.alive && !w->boss.open && in_ring(w, w->boss.ring, col, row);
}

const BossOps BOSS_HEART_OPS = {
    .name = "THE BLIGHT HEART", .hint = "CLEANSE THE BLIGHT RING BY RING TO OPEN IT",
    .coil_type = COIL_ROOT,
    .begin = begin, .update = update, .shot = shot, .lance = lance, .blast = NULL, .cleansed = cleansed, .aim = aim,
};
