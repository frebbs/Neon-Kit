/* =============================================================================
 * game/world_guardian.c: the Lattice Wyrm (Glasswood's guardian) and the
 * Harvest Run that follows it (DESIGN.md 4, "Bosses")
 *
 * THE WYRM is a long Coil (tune.wyrm_length segments) that moves by the
 * ordinary Coil rules, so everything in coil.c applies to it. What makes it a
 * guardian is in its segments' 'kind' (coil.h): it alternates armour PLATES,
 * which shots glance off, and CORES, its weak points. A core breaks with one
 * shot and cuts the Wyrm there, exactly as cutting a Coil does; each piece
 * cut off grows an armoured head of its own. A piece with no core left
 * crumbles into crystals. The lance (world.c) cuts through plates too.
 * As its cores go it MOULTS (sheds plates as crystals, speeds up), then goes
 * FRENZIED. When every piece is gone: a bonus, and the HARVEST RUN: the field
 * fills with lumens to shoot for tune.harvest_run_time seconds, with nothing
 * that can hurt the Pruner; then the field as it was before, and the next wave.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/tuning.h"

static const Color ARMOUR_SPARK = { 0.4f, 0.95f, 1.0f, 1.0f };
static const Color CORE_SPARK   = { 1.0f, 0.6f, 0.2f, 1.0f };

bool guardian_wave(int wave)
{
    return wave > 0 && wave % SDL_max(tune.wyrm_every, 1) == 0;
}

void guardian_spawn(World *w, int side)
{
    CoilField *f = &w->coils;
    const int first = f->seg_used;   /* coil_spawn hands out the next slots */
    if (!coil_spawn(f, tune.wyrm_length, tune.coil_entry_row, side)) return;
    int cores = 0;
    for (int i = 0; i < tune.wyrm_length; i++) {
        CoilSegment *s = &f->segs[first + i];
        s->kind = (i % 2 == 1) ? SEG_CORE : SEG_PLATE;   /* the head is a plate, then core, plate, core... */
        cores += s->kind == SEG_CORE;
    }
    f->segs[first].armour  = (Uint8)SDL_clamp(tune.wyrm_head_armour, 1, 255);
    f->segs[first].crowned = true;
    Coil *c = coil_of(f, first);
    if (c != NULL) c->speed = tune.wyrm_speed[0];
    w->wyrm_cores_total = w->wyrm_cores_alive = cores;
    w->wyrm_phase = 0;
    world_add_trauma(w, tune.trauma_head);
    world_emit(w, EVT_WYRM_ARRIVED, tune.wyrm_length, side > 0 ? 0.0f : (float)GAME_WIDTH);
}

bool guardian_shot(World *w, int seg)
{
    CoilField *f = &w->coils;
    CoilSegment *s = &f->segs[seg];
    const Coil *c = coil_of(f, seg);
    Vec2 at = coil_segment_pos(f, seg, c != NULL ? c->progress : 0.0f);
    bool head = coil_is_head(f, seg);
    if (head && s->armour > 1) {                 /* the head's armour takes the hit */
        s->armour--;
        particles_sparks(&w->particles, at, ARMOUR_SPARK, 6, 1.0f);
        world_emit(w, EVT_WYRM_GLANCE, s->armour, at.x);
        return true;
    }
    if (!head && s->kind == SEG_PLATE) {         /* a plate: the shot glances off */
        particles_sparks(&w->particles, at, ARMOUR_SPARK, 4, 1.0f);
        world_emit(w, EVT_WYRM_GLANCE, 0, at.x);
        return true;
    }
    /* A core, or a head on its last hit: it breaks, and the Wyrm is cut. */
    bool core = s->kind == SEG_CORE && !head;
    world_destroy_segment(w, seg, true);
    if (core) {
        particles_explosion(&w->particles, at, CORE_SPARK);
        world_add_score(w, tune.score_wyrm_core * w->combo, at.x);
        world_emit(w, EVT_WYRM_CORE_BROKEN, 0, at.x);
    }
    return true;
}

/* A piece with no core left: every segment becomes a crystal (where one
 * may grow) and the piece is gone. */
static void crumble(World *w, Coil *c)
{
    CoilField *f = &w->coils;
    for (int i = c->first; i < c->first + c->count; i++) {
        CoilSegment *s = &f->segs[i];
        particles_debris(&w->particles, coil_segment_pos(f, i, c->progress), ARMOUR_SPARK, 4);
        world_grow_crystal_at(w, s->col, s->row);
        s->alive = false;
    }
    world_emit(w, EVT_WYRM_CRUMBLED, c->count, grid_cell_center(f->segs[c->first].col, 0).x);
    c->active = false;
}

/* Moulting: each plate may shed a crystal into a free cell beside it. */
static void moult(World *w)
{
    static const int NEAR[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    CoilField *f = &w->coils;
    for (int k = 0; k < COIL_MAX; k++) {
        const Coil *c = &f->coils[k];
        if (!c->active) continue;
        for (int i = c->first + 1; i < c->first + c->count; i++) {
            const CoilSegment *s = &f->segs[i];
            if (s->kind != SEG_PLATE || rng_float01(&w->rng) >= tune.wyrm_moult_chance) continue;
            int d = rng_range(&w->rng, 0, 4);
            world_grow_crystal_at(w, s->col + NEAR[d][0], s->row + NEAR[d][1]);
        }
    }
}

void guardian_update(World *w)
{
    CoilField *f = &w->coils;
    int cores_alive = 0;
    for (int k = 0; k < COIL_MAX; k++) {
        Coil *c = &f->coils[k];
        if (!c->active || f->segs[c->first].kind == SEG_PLAIN) continue;
        int cores = 0;
        for (int i = c->first; i < c->first + c->count; i++) cores += f->segs[i].kind == SEG_CORE;
        if (cores == 0) {
            crumble(w, c);
            continue;
        }
        CoilSegment *head = &f->segs[c->first];
        if (!head->crowned) {                    /* a new head after a cut: armour, once */
            head->crowned = true;
            head->armour  = (Uint8)SDL_clamp(tune.wyrm_split_head_armour, 1, 255);
        }
        cores_alive += cores;
    }
    w->wyrm_cores_alive = cores_alive;
    float left = (float)cores_alive / (float)SDL_max(w->wyrm_cores_total, 1);
    int phase = left <= tune.wyrm_frenzy_at ? 2 : left <= tune.wyrm_moult_at ? 1 : 0;
    if (phase > w->wyrm_phase) {                 /* phases only ever go forwards */
        if (w->wyrm_phase == 0) moult(w);
        w->wyrm_phase = phase;
        world_add_trauma(w, tune.trauma_bloom);
        world_emit(w, EVT_WYRM_PHASE, phase, (float)GAME_WIDTH * 0.5f);
    }
    for (int k = 0; k < COIL_MAX; k++) {        /* every piece at the phase's pace */
        Coil *c = &f->coils[k];
        if (c->active && f->segs[c->first].kind != SEG_PLAIN) c->speed = tune.wyrm_speed[w->wyrm_phase];
    }
}

void guardian_defeated(World *w)
{
    const GuardianKind kind = (GuardianKind)w->boss.kind;   /* which one it was (world_bosses.c) */
    const bool wyrm = kind == GUARDIAN_WYRM || kind >= GUARDIAN_COUNT;
    w->guardian = false;
    world_add_trauma(w, tune.trauma_death);
    if (wyrm) world_emit(w, EVT_WYRM_DEFEATED, w->wave, (float)GAME_WIDTH * 0.5f);
    world_emit(w, EVT_GUARDIAN_DEFEATED, (int)kind, (float)GAME_WIDTH * 0.5f);   /* whichever guardian: what stats and unlocks should count */
    world_add_score(w, wyrm ? tune.score_wyrm_defeat : tune.boss_score_defeat[BOSS_COLUMN(kind)], (float)GAME_WIDTH * 0.5f);
    world_thicket_quiet(w);   /* Classic's last guardian: "THE THICKET IS QUIET", a bonus, and the list starts again (world_waves.c) */
    /* The Harvest Run: a field of one-hit lumens above the root zone. The
     * real field is kept aside and comes back after it. */
    w->run_saved = w->grid;   /* struct assignment: copies every array in the Grid */
    grid_clear(&w->grid);
    for (int row = tune.coil_entry_row + 1; row < grid_root_row(); row++) {
        for (int col = 0; col < GRID_COLS; col++) {
            if (rng_float01(&w->rng) >= tune.harvest_run_density) continue;
            grid_set(&w->grid, col, row, CELL_LUMEN);
            w->grid.hp[row][col] = 1;
        }
    }
    w->run_lumens = 0;
    world_set_phase(w, PHASE_HARVEST_RUN);
    creatures_harvest_run(w);          /* harmless moths among the lumens, for points */
    /* A guardian always leaves a SURGE capsule, the big prize: it sinks through the run's lumens. */
    rewards_drop_capsule(w, vec2((float)GAME_WIDTH * 0.5f, critter_band_top()), CAPSULE_SURGE);
    world_emit(w, EVT_HARVEST_RUN_STARTED, grid_count_kind(&w->grid, CELL_LUMEN), (float)GAME_WIDTH * 0.5f);
}

void harvest_run_crystal(World *w, CellKind kind, float x)
{
    if (w->phase != PHASE_HARVEST_RUN || kind != CELL_LUMEN) return;
    w->run_lumens++;
    world_add_score(w, world_run_lumen_score(w), x);
}

void harvest_run_update(World *w, const Input *in, float dt)
{
    world_update_player(w, in, dt);
    bool done = w->phase_time >= tune.harvest_run_time || grid_count_kind(&w->grid, CELL_LUMEN) == 0;
    if (!done) return;
    world_emit(w, EVT_HARVEST_RUN_ENDED, w->run_lumens, (float)GAME_WIDTH * 0.5f);
    w->grid = w->run_saved;            /* the field as it was: nothing of the run carries over */
    upgrades_after_guardian(w);        /* CHOOSE 1 OF 3, then the next wave (world_upgrades.c) */
}
