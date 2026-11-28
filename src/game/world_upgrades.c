/* =============================================================================
 * game/world_upgrades.c: CHOOSE 1 OF 3 after every guardian (DESIGN.md 4,
 * "Scoring and rewards"; the data is game/rewards.h)
 *
 * When a guardian's Harvest Run ends, the game waits in PHASE_UPGRADE on
 * three upgrades picked at random from those not yet at their highest
 * level. Left / right moves the cursor, FIRE takes the one under it; after
 * tune.upgrade_choice_time seconds the one under the cursor is taken anyway,
 * so a game never hangs here. Then the next grove's first wave starts.
 *
 * An upgrade lasts the RUN (Rewards.upgrades counts the levels taken;
 * world_start zeroes it). What a level is worth is one row of the tuning
 * file with a column per upgrade (upgrade_step), and how many levels there
 * are another (upgrade_max). The rules never ask "which upgrades do I
 * have?": they ask the helpers at the bottom of this file and in
 * world_rewards.c (world_combo_window, world_lance_need,
 * rewards_apply_stats...), which fold the upgrades in.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/tuning.h"

float upgrades_bonus(const World *w, UpgradeType type)
{
    return (float)w->rewards.upgrades[type] * tune.upgrade_step[type];
}

/* True if 'type' may be offered now: not at its highest level, and (an
 * extra life) only while there is room for one. */
static bool can_offer(const World *w, UpgradeType type)
{
    if (w->rewards.upgrades[type] >= tune.upgrade_max[type]) return false;
    return type != UPGRADE_LIFE || w->lives < tune.lives_max;
}

void upgrades_after_guardian(World *w)
{
    Rewards *rw = &w->rewards;
    Uint8 pool[UPGRADE_COUNT];
    int count = 0;
    for (int t = 0; t < UPGRADE_COUNT; t++) {
        if (can_offer(w, (UpgradeType)t)) pool[count++] = (Uint8)t;
    }
    if (count == 0) {                       /* everything is at its highest: straight on */
        world_start_wave(w, w->wave + 1);
        return;
    }
    /* Three DIFFERENT ones: shuffle the first three places of the pool
     * (each place swaps with a random one at or after it), then take them. */
    rw->offer_count = SDL_min(count, UPGRADE_OFFER);
    for (int i = 0; i < rw->offer_count; i++) {
        int j = rng_range(&w->rng, i, count);
        Uint8 swap = pool[i];
        pool[i] = pool[j];
        pool[j] = swap;
        rw->offer[i] = pool[i];
    }
    rw->offer_pick = rw->offer_count / 2;   /* the cursor starts on the middle card */
    rw->offer_move = 0;
    /* Nothing moves while the choice is open, so nothing may be drawn
     * between two different places: the Harvest Run's moths and the shots
     * in flight go, and what stays is told "you were already here". */
    moth_swarm_clear(&w->moths);
    for (int i = 0; i < PRUNER_SHOT_MAX; i++) w->pruner.shots[i].active = false;
    w->pruner.prev_pos = w->pruner.pos;
    for (int i = 0; i < CAPSULE_MAX; i++) rw->capsules[i].prev_pos = rw->capsules[i].pos;
    rw->drone_prev = rw->drone_pos;
    world_set_phase(w, PHASE_UPGRADE);
    world_emit(w, EVT_UPGRADE_OFFERED, rw->offer_count, (float)GAME_WIDTH * 0.5f);
}

void upgrades_take(World *w, UpgradeType type)
{
    if (w->rewards.upgrades[type] < 255) w->rewards.upgrades[type]++;
    if (type == UPGRADE_LIFE && w->lives < tune.lives_max) {   /* the one upgrade that acts at once */
        w->lives += (int)(tune.upgrade_step[UPGRADE_LIFE] + 0.5f);
        w->lives = SDL_min(w->lives, tune.lives_max);
        world_emit(w, EVT_EXTRA_LIFE, 0, (float)GAME_WIDTH * 0.5f);
    }
    world_emit(w, EVT_UPGRADE_CHOSEN, (int)type, (float)GAME_WIDTH * 0.5f);
}

void upgrades_update(World *w, const Input *in, float dt)
{
    (void)dt;   /* (the phase's own clock, w->phase_time, is all the timing this needs) */
    Rewards *rw = &w->rewards;
    /* One push of the stick or key moves the cursor ONE card: only the tick
     * the push starts counts (offer_move remembers last tick's). */
    int push = in->move_x > 0.5f ? 1 : in->move_x < -0.5f ? -1 : 0;
    if (push != 0 && push != rw->offer_move && rw->offer_count > 1) {
        rw->offer_pick = (rw->offer_pick + push + rw->offer_count) % rw->offer_count;   /* wraps round */
        world_emit(w, EVT_UPGRADE_MOVED, rw->offer_pick, (float)GAME_WIDTH * 0.5f);
    }
    rw->offer_move = push;
    /* FIRE takes it, but not in the first moments: FIRE was probably still
     * held from the Harvest Run, and a fresh press could be a reflex. */
    bool chosen    = w->phase_time >= tune.upgrade_input_delay && input_pressed(in, ACTION_FIRE);
    bool timed_out = tune.upgrade_choice_time > 0.0f && w->phase_time >= tune.upgrade_choice_time;
    if (!chosen && !timed_out) return;
    upgrades_take(w, (UpgradeType)rw->offer[rw->offer_pick]);
    world_start_wave(w, w->wave + 1);
}

/* --- what the upgrades change (asked by the rules, the HUD and the bot) ---- */

float world_combo_window(const World *w)
{
    return tune.combo_window + upgrades_bonus(w, UPGRADE_COMBO);
}

int world_lumen_score(const World *w)
{
    return (int)((float)tune.score_lumen * (1.0f + upgrades_bonus(w, UPGRADE_LUMENS)) + 0.5f);
}

int world_run_lumen_score(const World *w)
{
    return (int)((float)tune.harvest_run_score * (1.0f + upgrades_bonus(w, UPGRADE_LUMENS)) + 0.5f);
}
