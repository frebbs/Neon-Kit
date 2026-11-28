/* =============================================================================
 * game/world_surges.c: SURGES, the SHIELD and CHAIN REACTION (power-ups, second
 * round, 2026-11-28; the data is game/rewards.h)
 *
 * A SURGE is a rare capsule whose effect lasts only seconds (tune.surge_time)
 * and changes how the game plays. One at a time: a new one replaces the old.
 * Its clock runs only while a wave is being played, like a weapon's.
 *
 *   OVERDRIVE  more shots, fast, piercing, double score: rewards_apply_stats
 *              (world_rewards.c) and world_add_score (world.c) read it.
 *   CHAIN      each segment a shot destroys blows up the Coils round it
 *              (surge_chain_blast, called from world_shots.c).
 *   BEAM       the lance fires by itself every tune.beam_gap seconds.
 *   GHOST      nothing can hurt the Pruner (it is kept "invulnerable").
 *
 * The SHIELD is not a surge but a special (SPECIAL_SHIELD): it absorbs the next
 * hit that would destroy the Pruner, and then the Pruner is safe for a moment.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "game/tuning.h"

static const Color CHAIN_SPARK  = { 1.0f, 0.6f, 0.2f, 1.0f };
static const Color SHIELD_SPARK = { 0.5f, 0.9f, 1.0f, 1.0f };

void surge_start(World *w, SurgeType type)
{
    if (type <= SURGE_NONE || type >= SURGE_COUNT) return;
    Rewards *rw = &w->rewards;
    rw->surge = (Uint8)type;
    rw->surge_time = tune.surge_time[(int)type - 1] * (1.0f + upgrades_bonus(w, UPGRADE_CAPSULES));   /* LASTING LIGHT stretches it too */
    rw->surge_beam_cool = 0.3f;   /* the first beam comes a moment after the capsule */
    world_add_trauma(w, tune.trauma_bloom);
    particles_explosion(&w->particles, w->pruner.pos, CHAIN_SPARK);
    world_emit(w, EVT_SURGE_STARTED, (int)type, w->pruner.pos.x);
}

static void surge_end(World *w)
{
    Rewards *rw = &w->rewards;
    const int type = rw->surge;
    rw->surge = SURGE_NONE;
    rw->surge_time = 0.0f;
    world_emit(w, EVT_SURGE_ENDED, type, w->pruner.pos.x);
}

void surges_update(World *w, float dt)
{
    Rewards *rw = &w->rewards;
    if (w->phase != PHASE_PLAYING) return;   /* the breaths between waves use nothing up */
    rw->shield_time = SDL_max(0.0f, rw->shield_time - dt);
    if (rw->surge == SURGE_NONE) return;
    rw->surge_time -= dt;
    if (rw->surge == SURGE_GHOST && w->pruner.alive) w->pruner.invuln = SDL_max(w->pruner.invuln, 0.25f);
    if (rw->surge == SURGE_BEAM && w->pruner.alive) {
        rw->surge_beam_cool -= dt;
        if (rw->surge_beam_cool <= 0.0f) {
            world_fire_lance(w);
            rw->surge_beam_cool = tune.beam_gap;
        }
    }
    if (rw->surge_time <= 0.0f) surge_end(w);
}

void surge_chain_blast(World *w, Vec2 at)
{
    if (w->rewards.surge != SURGE_CHAIN) return;
    int hit[COIL_SEG_MAX], count = 0;
    const float r2 = tune.chain_radius * tune.chain_radius;
    for (int k = 0; k < COIL_MAX; k++) {
        const Coil *c = &w->coils.coils[k];
        if (!c->active) continue;
        for (int s = c->first; s < c->first + c->count && count < COIL_SEG_MAX; s++) {
            if (w->coils.segs[s].kind != SEG_PLAIN) continue;   /* a guardian's armour is not blown off by this */
            const Vec2 d = vec2_sub(coil_segment_pos(&w->coils, s, c->progress), at);
            if (d.x * d.x + d.y * d.y <= r2) hit[count++] = s;
        }
    }
    /* Collected first, destroyed after: destroying one can split its Coil. */
    for (int i = 0; i < count; i++) world_destroy_segment(w, hit[i], false);
    particles_explosion(&w->particles, at, CHAIN_SPARK);
    world_add_trauma(w, tune.trauma_bloom);
    world_emit(w, EVT_CHAIN_BLAST, count, at.x);
}

void shield_raise(World *w)
{
    w->rewards.shield_time = tune.shield_time;
}

bool shield_absorb(World *w)
{
    Rewards *rw = &w->rewards;
    if (rw->shield_time <= 0.0f) return false;
    rw->shield_time = 0.0f;
    w->pruner.invuln = SDL_max(w->pruner.invuln, tune.shield_invuln);   /* a moment to get clear */
    particles_explosion(&w->particles, w->pruner.pos, SHIELD_SPARK);
    world_add_trauma(w, tune.trauma_bloom);
    world_emit(w, EVT_SHIELD_ABSORBED, 0, w->pruner.pos.x);
    return true;
}
