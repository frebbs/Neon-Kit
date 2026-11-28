/* =============================================================================
 * game/world_shots.c: the Pruner's shots in flight, and the MIRROR crystals
 * that turn them (DESIGN.md 4, "The thicket")
 *
 * Every tick each shot moves along its own direction (pruner.c) and this
 * file looks along the path it just flew for the first thing it meets:
 *   a creature, a seed or a thread   -> hit, the shot is spent;
 *   a grove guardian (world_bosses.c) -> hurt if its weak point is open,
 *                                        else the shot glances off;
 *   a Coil segment                    -> destroyed (a GHOST segment of a Phase
 *                                        Coil lets the shot through; an
 *                                        Armoured head's plate takes it);
 *   a blighted crystal                -> cleansed;
 *   a crystal                         -> chipped, or broken on its last hit;
 *   a MIRROR crystal                  -> the shot is REFLECTED and flies on.
 *
 * THE MIRROR RULE (one rule, so it can be learnt): a mirror sends the shot
 * UP AND AWAY FROM ITS MIDDLE. Hit its left half and the shot leaves
 * up-left; hit its right half and it leaves up-right, at 45 degrees and the
 * same speed. So where you stand under a mirror picks the way. A shot that
 * is already flying diagonally follows the same rule. It always keeps going
 * UP, so it can't bounce for ever: it hits something or leaves the field at
 * the top or a side. A reflected shot does everything a straight one does.
 * A shot never chips a mirror: only a bloom's burst or the lance breaks one.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/tuning.h"

static const Color PHASE_SPARK  = { 0.4f, 0.85f, 1.0f, 1.0f };    /* a shot slipping through a ghost: the Phase Coil's own ice blue */
static const Color MIRROR_SPARK = { 0.85f, 0.95f, 1.0f, 1.0f };   /* silver-white (art direction: colours stay in code) */

/* 1 / sqrt(2): both parts of a 45-degree direction of length 1. Geometry,
 * not a tuning value. */
#define DIAGONAL 0.70710678f

/* What became of a shot at one point of its path. */
typedef enum ShotResult {
    SHOT_FLIES,       /* nothing there: it goes on */
    SHOT_SPENT,       /* it hit something and is used up */
    SHOT_REFLECTED,   /* a mirror turned it: it goes on from here, a new way */
} ShotResult;

/* The shot 's', now at 'p', is inside mirror crystal (col, row). */
static ShotResult reflect(World *w, Shot *s, Vec2 p, int col, int row)
{
    /* The mirror that has just turned it: it is still flying out of that
     * cell, and must not be turned by it a second time. */
    if (s->bounced && s->mirror_col == col && s->mirror_row == row) return SHOT_FLIES;
    const Vec2 at = grid_cell_center(col, row);
    const bool left = p.x < at.x;
    s->dir = vec2(left ? -DIAGONAL : DIAGONAL, -DIAGONAL);
    s->pos = p;                 /* it turns HERE: the rest of this tick's move is dropped */
    s->bounced = true;
    s->mirror_col = col;
    s->mirror_row = row;
    w->grid.flash[row][col] = (Uint8)SDL_clamp(tune.crystal_flash_ticks, 0, 255);
    particles_sparks(&w->particles, p, MIRROR_SPARK, 4, -1.0f);
    world_emit(w, EVT_SHOT_REFLECTED, left ? 0 : 1, at.x);
    return SHOT_REFLECTED;
}

/* The shot reached the (not blighted, not mirror) crystal in (col, row): one hit. */
static void chip_crystal(World *w, Vec2 p, int col, int row)
{
    Vec2 at = grid_cell_center(col, row);
    CellKind kind = (CellKind)w->grid.cells[row][col];
    bool bloom = kind == CELL_BLOOM;
    if (grid_damage(&w->grid, col, row)) {
        particles_debris(&w->particles, at, bloom ? WORLD_BLOOM_SPARK : WORLD_CRYSTAL_SPARK, 6);
        world_crystal_broken(w, at.x);
        world_add_score(w, tune.score_crystal, at.x);
        harvest_run_crystal(w, kind, at.x);   /* the Harvest Run's points (only during one) */
        if (bloom) world_bloom_burst(w, col, row);
    } else {
        particles_sparks(&w->particles, vec2(p.x, at.y + GRID_CELL * 0.4f), bloom ? WORLD_BLOOM_SPARK : WORLD_CRYSTAL_SPARK, 4, 1.0f);
        world_emit(w, EVT_CRYSTAL_HIT, 0, at.x);
    }
}

/* What shot 's' meets at point 'p' of its path, if anything: creatures
 * first (they fly in front), then a Coil segment, then a crystal. */
static ShotResult shot_hits(World *w, Shot *s, Vec2 p)
{
    if (creatures_shot(w, p)) return SHOT_SPENT;   /* seeds and threads too */
    if (bosses_shot(w, p)) return SHOT_SPENT;      /* a guardian (not the Wyrm: that is a Coil): hurt, or the shot glanced off */
    /* '_solid': a Phase Coil's ghost segments aren't there for a shot. */
    int seg = coil_segment_at_solid(&w->coils, p, tune.coil_hit_radius);
    /* Over a GHOST the shot is not stopped, but it ripples: a few ice-blue
     * sparks, so a player can see WHY it did nothing (effects only). */
    if (seg < 0 && coil_segment_at(&w->coils, p, tune.coil_hit_radius) >= 0) particles_sparks(&w->particles, p, PHASE_SPARK, 2, 1.0f);
    if (seg >= 0 && w->coils.segs[seg].kind != SEG_PLAIN) return guardian_shot(w, seg) ? SHOT_SPENT : SHOT_FLIES;
    if (seg >= 0) {
        if (!coils_plate_shot(w, seg)) {   /* (an Armoured head's plate takes the shot instead) */
            world_destroy_segment(w, seg, true);
            surge_chain_blast(w, p);       /* CHAIN REACTION: it takes the Coils round it too */
            if (s->pierce > 0) {           /* PIERCE / OVERDRIVE: this shot goes on through */
                s->pierce--;
                return SHOT_FLIES;
            }
        }
        return SHOT_SPENT;
    }
    int col, row;
    if (!grid_cell_at(p, &col, &row) || !grid_has_crystal(&w->grid, col, row)) return SHOT_FLIES;
    if (w->grid.cells[row][col] == CELL_MIRROR) return reflect(w, s, p, col, row);
    if (blight_shot(w, col, row)) return SHOT_SPENT;   /* blighted: the shot cleanses it instead of chipping it */
    chip_crystal(w, p, col, row);
    return SHOT_SPENT;
}

void world_update_shots(World *w, float dt)
{
    pruner_update_shots(&w->pruner, dt);
    for (int i = 0; i < PRUNER_SHOT_MAX; i++) {
        Shot *s = &w->pruner.shots[i];
        if (!s->active) continue;
        /* A fast shot moves more than a cell a tick. It looks for a hit
         * every SHOT_STEP px along its path, so it can never skip over a
         * segment or a crystal, however fast it is tuned. The two ends are
         * COPIED first: a mirror moves s->pos in the middle of the loop. */
        enum { SHOT_STEP = 16 };
        const Vec2 from = s->prev_pos, to = s->pos;
        float dist = vec2_length(vec2_sub(to, from));
        int steps = SDL_max(1, (int)SDL_ceilf(dist / (float)SHOT_STEP));
        for (int k = 1; k <= steps; k++) {
            ShotResult result = shot_hits(w, s, vec2_lerp(from, to, (float)k / (float)steps));
            if (result == SHOT_SPENT) s->active = false;
            if (result != SHOT_FLIES) break;
        }
        /* Off the field (the top, or a side after a mirror). Only a shot no
         * mirror touched counts as a MISS: a trick shot that finds nothing
         * shouldn't cost the wave's "perfect". */
        if (s->active && pruner_shot_outside(s)) {
            s->active = false;
            if (s->bounced || s->side) continue;   /* (nor a SPREAD fan's side shot: it is meant to fly wide) */
            w->wave_misses++;
            world_emit(w, EVT_SHOT_MISSED, 0, w->pruner.pos.x);
        }
    }
}
