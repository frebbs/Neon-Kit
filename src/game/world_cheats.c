/* =============================================================================
 * game/world_cheats.c: the dev cheats (Debug builds bind keys to them in
 * states/play.c; the tests call them directly)
 *
 * Every one marks the run CHEATED: it never enters the tables or counts for
 * achievements, and every event it emits says so. They are always compiled
 * (so the tests can use them); only the KEYS are Debug-only.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "game/tuning.h"

void world_cheat_set_infinite_lives(World *w, bool on)
{
    w->cheat_infinite_lives = on;
    if (on) w->cheated = true;   /* a cheat marks the whole run, even if switched off again */
}

void world_cheat_skip_wave(World *w)
{
    if (w->phase == PHASE_GAME_OVER || w->phase == PHASE_UPGRADE) return;   /* not out of a game over or CHOOSE 1 OF 3 */
    w->cheated = true;
    world_start_wave(w, w->wave + 1);
}

void world_cheat_set_immortal(World *w, bool on)
{
    w->cheat_immortal = on;
    if (on) w->cheated = true;
}

void world_cheat_to_guardian(World *w)
{
    if (w->phase == PHASE_GAME_OVER || w->phase == PHASE_UPGRADE) return;
    w->cheated = true;
    int wave = w->wave + 1;
    while (!guardian_wave(wave)) wave++;
    world_start_wave(w, wave);
}

void world_cheat_clear_wave(World *w)
{
    if (w->phase == PHASE_HARVEST_RUN) {   /* in a Harvest Run it ends the run: on to CHOOSE 1 OF 3 */
        w->cheated = true;
        w->phase_time = tune.harvest_run_time;
        return;
    }
    if (w->phase != PHASE_PLAYING && w->phase != PHASE_WAVE_INTRO) return;
    w->cheated = true;
    for (int k = 0; k < COIL_MAX; k++) w->coils.coils[k].active = false;   /* every Coil (or Wyrm piece) gone */
    w->boss.alive = false;                                                  /* and a guardian that isn't a Coil */
    w->boss.dark  = 0.0f;
    w->spawn_next = w->spawn_count;                                         /* and none still to come */
    if (w->phase == PHASE_WAVE_INTRO) world_set_phase(w, PHASE_PLAYING);    /* the clear happens next tick */
}

void world_cheat_charge_lance(World *w)
{
    w->cheated = true;
    w->lance_charge = world_lance_need(w);
}

void world_cheat_spawn_creature(World *w)
{
    w->cheated = true;
    int kind = w->cheat_creature;
    w->cheat_creature = (kind + 1) % 11;
    if (kind >= 7) {                        /* 7..10: an ELITE moth, Sower, Wisp, Weaver */
        w->rewards.force_elite = true;      /* (the next creature to arrive takes it) */
        kind -= 7;
    }
    if (kind == 0) creatures_spawn_moth(w);
    else if (kind == 1) sower_spawn_now(w);
    else if (kind == 2) wisp_spawn_now(w);
    else if (kind == 3) weaver_spawn_now(w);
    else if (w->phase == PHASE_PLAYING) {   /* 4, 5, 6: an Armoured, a Phase, a Root Coil (types 1..3) */
        coils_spawn(w, world_wave_coil_length(w->wave), kind % 2 == 0 ? 1 : -1, (CoilType)(kind - 3));
    }
}

void world_cheat_next_modifier(World *w)
{
    w->cheated = true;
    w->modifier_forced = true;                        /* it stays: the groves' own rolls are ignored from now on */
    w->modifier = (w->modifier + 1) % MOD_COUNT;      /* none -> DARK GROVE -> OVERGROWTH -> SWARM -> BRITTLE -> FRENZY -> none */
    world_modifier_announce(w);
}

void world_cheat_spawn_moth(World *w)
{
    w->cheated = true;
    creatures_spawn_moth(w);
}

/* The next gift in turn, to try the rewards without waiting for a drop:
 * first a capsule of each weapon and a special capsule fall just above the
 * Pruner (so the capsule itself is seen), then each of the five specials
 * goes straight into the rack. */
void world_cheat_capsule(World *w)
{
    w->cheated = true;
    int n = w->rewards.cheat_next;
    const int gifts = (int)CAPSULE_KIND_COUNT + (int)SPECIAL_COUNT - 1;   /* four capsules, five specials (SPECIAL_NONE isn't one) */
    w->rewards.cheat_next = (n + 1) % gifts;
    if (n < CAPSULE_KIND_COUNT) {
        rewards_drop_capsule(w, vec2(w->pruner.pos.x, critter_band_bottom() - GRID_CELL * 4.0f), (CapsuleKind)n);
    } else {
        specials_gain(w, (SpecialType)((int)SPECIAL_PRUNE + n - (int)CAPSULE_KIND_COUNT));
    }
}
