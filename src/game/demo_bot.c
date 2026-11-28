/* =============================================================================
 * game/demo_bot.c: the scripted player (see demo_bot.h)
 * ============================================================================= */

#include "game/demo_bot.h"

#include "game/tuning.h"

/* A capsule lying in the root zone that is worth a detour, or NULL: the
 * first one that has landed. ('const Capsule *': a borrowed look into the
 * World, never changed and never freed.) */
static const Capsule *landed_capsule(const World *w)
{
    for (int i = 0; i < CAPSULE_MAX; i++) {
        const Capsule *c = &w->rewards.capsules[i];
        if (c->active && c->ground_time > 0.0f) return c;
    }
    return NULL;
}

/* True while a special fired earlier is still doing something. */
static bool special_at_work(const World *w)
{
    const Rewards *rw = &w->rewards;
    bool mine = false;
    for (int i = 0; i < MINE_MAX; i++) mine = mine || rw->mines[i].active;
    return mine || rw->stasis > 0.0f || rw->drone_time > 0.0f || rw->burst_flash > 0.0f || rw->prune_flash > 0.0f;
}

/* How much the bot wants each upgrade, best first (the order of UpgradeType's
 * values is not the order of use): a life now, then what keeps shots going,
 * then speed, then the rest. */
static const UpgradeType UPGRADE_WISH[UPGRADE_COUNT] = {
    UPGRADE_LIFE, UPGRADE_SHOT, UPGRADE_SHOT_SPEED, UPGRADE_SPEED, UPGRADE_LANCE,
    UPGRADE_DASH, UPGRADE_COMBO, UPGRADE_CAPSULES, UPGRADE_LUMENS,
};

/* The index on the CHOOSE 1 OF 3 screen of the offered upgrade the bot likes best. */
static int best_offer(const Rewards *rw)
{
    int best = 0, best_rank = UPGRADE_COUNT + 1;
    for (int i = 0; i < rw->offer_count; i++) {
        for (int r = 0; r < UPGRADE_COUNT; r++) {
            if ((int)UPGRADE_WISH[r] == (int)rw->offer[i] && r < best_rank) { best_rank = r; best = i; }
        }
    }
    return best;
}

void demo_bot_input(const World *w, Input *in, Uint64 tick)
{
    for (int a = 0; a < ACTION_COUNT; a++) in->was_down[a] = in->down[a];
    /* On the game-over screen it taps FIRE now and then (to play again),
     * and the same on CHOOSE 1 OF 3: it moves the cursor to the upgrade it
     * likes best (UPGRADE_WISH) and takes that. Otherwise it holds FIRE. */
    bool waiting = w->phase == PHASE_GAME_OVER || w->phase == PHASE_UPGRADE;
    const bool choosing = w->phase == PHASE_UPGRADE;
    const int  want_card = choosing ? best_offer(&w->rewards) : 0;
    in->down[ACTION_FIRE] = !waiting || ((tick % 30) == 0 && (!choosing || w->rewards.offer_pick == want_card));
    /* A charged lance: let go of FIRE for a tick, so the next is a fresh press. */
    if (!waiting && w->lance_charge >= world_lance_need(w) && in->was_down[ACTION_FIRE]) in->down[ACTION_FIRE] = false;
    /* A special in the rack is used when things get close (a Coil in the
     * root zone), one at a time: not while the last one is still at work. */
    in->down[ACTION_USE] = w->phase == PHASE_PLAYING && w->rewards.slots[0] != SPECIAL_NONE &&
                           coil_in_root_zone(&w->coils) && !special_at_work(w) && (tick % 20) == 0;
    for (int a = 0; a < ACTION_COUNT; a++) in->pressed[a] = in->down[a] && !in->was_down[a];

    float target = ((tick / 97) % 2 == 0) ? 1700.0f : 220.0f;   /* nothing to chase: sweep */
    int lowest = -1;
    for (int k = 0; k < COIL_MAX; k++) {
        const Coil *c = &w->coils.coils[k];
        if (!c->active) continue;
        for (int i = c->first; i < c->first + c->count; i++) {
            if (w->coils.segs[i].row > lowest) {
                lowest = w->coils.segs[i].row;
                target = coil_segment_pos(&w->coils, i, c->progress).x;
            }
        }
    }
    /* A guardian that isn't a Coil: stand under what can be hurt (its weak
     * point, a vine's root, blight to cleanse) while the Coils are still far off. */
    float aim = 0.0f;
    if (lowest < grid_root_row() - tune.demo_guardian_rows && world_guardian_aim(w, &aim)) target = aim;
    /* A capsule on the ground comes first while the Coils are still high up. */
    const Capsule *capsule = landed_capsule(w);
    if (capsule != NULL && lowest < grid_root_row() - tune.demo_capsule_rows) target = capsule->pos.x;
    float dx = target - w->pruner.pos.x;
    in->move_x = dx > 8.0f ? 1.0f : dx < -8.0f ? -1.0f : 0.0f;
    if (choosing) {
        /* There left / right move the cursor ONE card per push: push towards
         * the card it likes, one tick on and one off, until the cursor is there. */
        const int pick = w->rewards.offer_pick;
        in->move_x = (pick != want_card && (tick % 2) == 0) ? 1.0f : 0.0f;
    }
    /* Normally it hugs the bottom. If it wanted to move sideways last tick
     * and didn't (a crystal in the way), it climbs instead, and slides over
     * the top of the crystal. */
    bool stuck = in->move_x != 0.0f && w->pruner.pos.x == w->pruner.prev_pos.x && w->pruner.alive;
    in->move_y = stuck ? -1.0f : 1.0f;
}
