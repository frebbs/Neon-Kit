/* =============================================================================
 * game/world_coils.c: the Coil TYPES (DESIGN.md 4, "Coils"; M7)
 *
 * coil.c moves every Coil; this file is what the three special types do in
 * the World, and which type a wave's Coils are.
 *
 *   ARMOURED (from Ember Hollow): its head wears a PLATE that takes
 *     tune.armoured_plate_hits shots before the head itself can be shot.
 *     The same field the Lattice Wyrm's head uses (CoilSegment.armour: hits
 *     it can still take, the last one destroys it), so a plate of 2 hits is
 *     armour 3. Take the head and the segment behind is a BARE head; cut the
 *     Coil in the middle and the piece behind grows a (thinner) plate. So
 *     heads first is the quick way through. The lance and a bloom's burst
 *     ignore plates.
 *   PHASE (from Tidelight Reef): a wave of light runs down it, and the
 *     segments under the wave are GHOSTS that shots pass through
 *     (coil_segment_ghost in coil.c; world_shots.c asks for solid segments
 *     only). A ghost still kills the Pruner, and the lance still cuts it.
 *   ROOT (from Circuit Orchard): passes THROUGH crystals and threads and
 *     turns only at the field's edges (coil.c), and BLIGHTS each plain or
 *     lumen crystal its head passes through (up to tune.blight_max). The
 *     blight it leaves frenzies it like any Coil, so it starts slow
 *     (tune.root_coil_speed) and runs hot once it finds crystals.
 *
 * WHICH TYPE: Classic's wave file names each Coil's type; a GENERATED wave
 * (Endless, Daily: world_waves.c) rolls each Coil once against its grove's
 * three chances (tune.coil_*_chance, a column per grove). Glasswood's are 0, so
 * the first grove only ever has plain Coils. Both pieces of a cut Coil keep
 * its type, and after a death the survivors come back as their types
 * (regroup_coils in world.c).
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/tuning.h"

static const Color PLATE_SPARK = { 1.0f, 0.75f, 0.35f, 1.0f };   /* hot metal (art direction: colours stay in code) */

/* The 'armour' value of a head whose plate takes 'plate_hits' shots: one
 * more, because the last point of armour is the head itself. */
static Uint8 armour_for(int plate_hits)
{
    return (Uint8)SDL_clamp(plate_hits + 1, 1, 255);
}

CoilType coils_roll_type(World *w)
{
    return coils_type_for(&w->rng, w->grove);
}

CoilType coils_type_for(Rng *rng, int grove)
{
    const int g = SDL_clamp(grove, 0, GROVE_COUNT - 1);
    /* One roll against three slices laid end to end; what is left is plain. */
    const float armoured = tune.coil_armoured_chance[g];
    const float phase    = armoured + tune.coil_phase_chance[g];
    const float root     = phase + tune.coil_root_chance[g];
    const float roll = rng_float01(rng);
    return roll < armoured ? COIL_ARMOURED : roll < phase ? COIL_PHASE : roll < root ? COIL_ROOT : COIL_PLAIN;
}

bool coils_spawn(World *w, int length, int side, CoilType type)
{
    CoilField *f = &w->coils;
    const int first = f->seg_used;   /* coil_spawn_type hands out the next slots: this will be its head */
    if (!coil_spawn_type(f, length, tune.coil_entry_row, side, type)) return false;
    if (type == COIL_ARMOURED) f->segs[first].armour = armour_for(tune.armoured_plate_hits);
    Coil *c = coil_of(f, first);     /* a pointer INTO the field's array: valid until the field is cleared */
    if (c != NULL && type == COIL_ROOT) c->speed = tune.root_coil_speed;
    if (c != NULL && w->modifier == MOD_FRENZY) {   /* a FRENZY grove: every Coil comes in frenzied (world_waves.c) */
        c->frenzy = tune.mod_frenzy_time;
        world_emit(w, EVT_COIL_FRENZIED, 0, side > 0 ? 0.0f : (float)GAME_WIDTH);
    }
    world_emit(w, EVT_COIL_ENTERED, length, side > 0 ? 0.0f : (float)GAME_WIDTH);
    return true;
}

bool coils_plate_shot(World *w, int seg)
{
    CoilField *f = &w->coils;
    CoilSegment *s = &f->segs[seg];
    if (s->armour <= 1 || !coil_is_head(f, seg)) return false;   /* no plate (left): the shot reaches the segment */
    s->armour--;
    const Coil *c = coil_of(f, seg);
    Vec2 at = coil_segment_pos(f, seg, c != NULL ? c->progress : 0.0f);
    particles_sparks(&w->particles, at, PLATE_SPARK, 6, 1.0f);
    world_emit(w, EVT_COIL_PLATE_HIT, s->armour - 1, at.x);
    return true;
}

void coils_after_cut(World *w, const CoilHit *hit)
{
    /* Only a cut in the MIDDLE grows a plate: behind a destroyed head the
     * next segment is a bare head (or every segment would need its own). */
    if (hit->behind < 0 || hit->head || hit->type != COIL_ARMOURED) return;
    w->coils.segs[hit->behind].armour = armour_for(tune.armoured_split_plate_hits);
}

void coils_update(World *w)
{
    for (int k = 0; k < COIL_MAX; k++) {
        const Coil *c = &w->coils.coils[k];
        if (!c->active || c->type != COIL_ROOT) continue;
        const CoilSegment *h = &w->coils.segs[c->first];
        blight_infect(w, h->col, h->row);   /* does nothing on an empty cell, a bloom, a mirror, a thorn, or at blight_max */
    }
}
