/* =============================================================================
 * game/world_bosses.c: what the grove guardians share, and the one place
 * that knows there are five of them (DESIGN.md 4, "Bosses")
 *
 * Every tune.wyrm_every-th wave is a GUARDIAN wave, and the grove decides
 * which guardian: Glasswood's is the Lattice Wyrm (a long Coil, in
 * world_guardian.c), the other four are a Boss (game/boss.h), each in its
 * own world_boss_<name>.c. The rest of the World never asks "which
 * guardian is this?": world.c, the shots, the lance and the specials call
 * the guardians_* / bosses_* functions here, and this file hands the call
 * on.
 *
 * HOW IT HANDS THE CALL ON: a table of FUNCTION POINTERS. A function's name
 * without the brackets is its address, and a variable can hold that address
 * and be called like the function itself. BossOps (world_internal.h) is a
 * struct of such variables: "this guardian's update function", "its shot
 * function"... Each boss file fills one in, and OPS[] below lists them by
 * GuardianKind. So "update whichever guardian is alive" is one line,
 *     OPS[kind]->update(w, dt);
 * with no switch to keep in step in five places. (core/events.h uses the
 * same idea for its listeners.)
 *
 * WHAT THEY SHARE (so it is written once):
 *   - HEALTH in hits and three PHASES by the health left (tune.boss_phase_at);
 *   - a WEAK POINT that is open or closed: a hit on it while open costs one
 *     point of health; closed, the shot glances off;
 *   - the LANCE hurts it open or closed (tune.boss_lance_damage), as it
 *     pierces the Wyrm's plates;
 *   - it calls Coils of its grove's type every tune.boss_coil_gap seconds
 *     while fewer than tune.boss_coil_cap segments are about;
 *   - STASIS freezes it; a LUMEN BURST or the drone that reaches the weak
 *     point counts as a shot;
 *   - it hangs OVER the field and changes none of it by being there: the
 *     crystals under its body stay (a shot meets the guardian first);
 *   - a death during the fight changes nothing about it;
 *   - when its health is gone its Coils shatter with it, and the wave ends
 *     as the Wyrm's does: guardian_defeated (the capsule, the Harvest Run,
 *     then CHOOSE 1 OF 3).
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/grove.h"
#include "game/tuning.h"

/* The guardians are listed in grove order, one each: this stops the build
 * if a grove is ever added without one. */
_Static_assert((int)GUARDIAN_COUNT == (int)GROVE_COUNT, "one guardian per grove");

static const Color HURT_SPARK   = { 1.0f, 0.95f, 0.8f, 1.0f };   /* white-gold (art direction: colours stay in code) */
static const Color GLANCE_SPARK = { 0.6f, 0.9f, 1.0f, 1.0f };

/* The table: OPS[kind] points at that guardian's functions. The Wyrm has
 * none (NULL): it is a Coil. 'const BossOps *const': the pointers can't be
 * changed, and neither can what they point at. */
static const BossOps *const OPS[GUARDIAN_COUNT] = {
    [GUARDIAN_MATRIARCH]  = &BOSS_MATRIARCH_OPS,
    [GUARDIAN_LANTERN]    = &BOSS_LANTERN_OPS,
    [GUARDIAN_TANGLEWOOD] = &BOSS_TANGLEWOOD_OPS,
    [GUARDIAN_HEART]      = &BOSS_HEART_OPS,
};

/* The living boss's functions, or NULL (no guardian wave, the Wyrm, or it
 * has been beaten). */
static const BossOps *ops_alive(const World *w)
{
    if (!w->guardian || !w->boss.alive || w->boss.kind >= GUARDIAN_COUNT) return NULL;
    return OPS[w->boss.kind];
}

GuardianKind guardian_kind_for_wave(int wave)
{
    return (GuardianKind)grove_for_wave(wave);
}

void guardians_plan(World *w, int side)
{
    Boss *b = &w->boss;
    SDL_memset(b, 0, sizeof *b);   /* nothing of the last guardian is left */
    /* Which one: the wave's plan says (Classic's file names it; a generated wave takes the grove's own). */
    const int planned = w->def.guardian;
    b->kind = (Uint8)(planned >= 0 && planned < GUARDIAN_COUNT ? (GuardianKind)planned : guardian_kind_for_wave(w->wave));
    if (b->kind == GUARDIAN_WYRM) {   /* the Wyrm comes in like a Coil, from the wave's schedule */
        w->spawn_count = 1;
        w->spawns[0] = (WaveSpawn){ .delay = 0.0f, .length = tune.wyrm_length, .side = side, .wyrm = true };
        return;
    }
    w->spawn_count = 0;               /* the others are simply there, and call their own Coils */
    b->alive = true;
    b->hp = b->hp_max = tune.boss_hp[BOSS_COLUMN(b->kind)];
    b->coil_timer = tune.boss_coil_gap[0] * tune.boss_first_coil;
    OPS[b->kind]->begin(w);
    b->prev_pos  = b->pos;
    b->weak_prev = b->weak;
}

bool guardians_alive(const World *w)
{
    return ops_alive(w) != NULL;
}

/* Every Coil segment on the field shatters (no crystals left behind): the
 * guardian that called them is gone. They are collected first: destroying
 * one can split its Coil, which changes the list being walked. */
static void shatter_coils(World *w)
{
    int segs[COIL_SEG_MAX], count = 0;
    for (int k = 0; k < COIL_MAX; k++) {
        const Coil *c = &w->coils.coils[k];
        if (!c->active) continue;
        for (int s = c->first; s < c->first + c->count && count < COIL_SEG_MAX; s++) {
            if (w->coils.segs[s].alive) segs[count++] = s;
        }
    }
    for (int i = 0; i < count; i++) world_destroy_segment(w, segs[i], false);
}

/* The guardian's Coils: one of its grove's type every boss_coil_gap seconds,
 * unless enough segments are still about. The segment array is handed out
 * once per wave (coil.h); a long fight could use it up, so when the field
 * is empty it is cleared first. */
static void call_coil(World *w, const BossOps *ops, float dt)
{
    Boss *b = &w->boss;
    b->coil_timer -= dt;
    if (b->coil_timer > 0.0f) return;
    b->coil_timer = tune.boss_coil_gap[b->phase];
    const int alive = coil_segments_alive(&w->coils), length = tune.boss_coil_length[b->phase];
    if (alive >= tune.boss_coil_cap) return;
    if (alive == 0 && w->coils.seg_used + length > COIL_SEG_MAX) coil_field_clear(&w->coils, w->coils.steps_per_second);
    coils_spawn(w, length, rng_range(&w->rng, 0, 2) == 0 ? 1 : -1, ops->coil_type);
}

void guardians_update(World *w, float dt, bool frozen)
{
    if (w->boss.kind == GUARDIAN_WYRM) {
        guardian_update(w);   /* armour for new heads, crumbling, phases (world_guardian.c) */
        return;
    }
    const BossOps *ops = ops_alive(w);
    Boss *b = &w->boss;
    if (ops == NULL) return;
    b->flash = SDL_max(0.0f, b->flash - dt);
    b->prev_pos  = b->pos;
    b->weak_prev = b->weak;
    if (frozen) return;                       /* STASIS: it hangs where it is, open or closed */
    if (b->time <= 0.0f) {                    /* its first tick of play */
        world_add_trauma(w, tune.trauma_head);
        world_emit(w, EVT_GUARDIAN_ARRIVED, b->kind, b->pos.x);
    }
    b->time += dt;
    ops->update(w, dt);
    if (b->alive) call_coil(w, ops, dt);
}

void boss_set_open(World *w, bool open, float seconds)
{
    Boss *b = &w->boss;
    b->state_time = seconds;
    if (b->open == open) return;
    b->open = open;
    world_emit(w, open ? EVT_GUARDIAN_OPENED : EVT_GUARDIAN_CLOSED, b->kind, b->weak.x);
}

void boss_glance(World *w, Vec2 at)
{
    particles_sparks(&w->particles, at, GLANCE_SPARK, 4, 1.0f);
    world_emit(w, EVT_GUARDIAN_GLANCE, w->boss.kind, at.x);
}

void boss_damage(World *w, int hits, Vec2 at)
{
    Boss *b = &w->boss;
    if (!b->alive || hits <= 0) return;
    b->hp = SDL_max(0, b->hp - hits);
    b->flash = tune.boss_flash_time;
    particles_sparks(&w->particles, at, HURT_SPARK, 8, -1.0f);
    world_add_trauma(w, tune.trauma_segment);
    world_add_score(w, tune.boss_score_hit * hits, at.x);
    world_emit(w, EVT_GUARDIAN_HIT, b->hp, at.x);
    const float left = (float)b->hp / (float)SDL_max(b->hp_max, 1);
    const int phase = left <= tune.boss_phase_at[1] ? 2 : left <= tune.boss_phase_at[0] ? 1 : 0;
    if (phase > b->phase && b->hp > 0) {      /* phases only ever go forwards */
        b->phase = phase;
        world_add_trauma(w, tune.trauma_bloom);
        world_emit(w, EVT_GUARDIAN_PHASE, phase, b->pos.x);
    }
    if (b->hp > 0) return;
    /* Beaten. world.c sees "no guardian, no Coils" on its next look and
     * calls guardian_defeated: the bonus, the capsule, the Harvest Run. */
    b->alive = false;
    b->dark  = 0.0f;
    particles_explosion(&w->particles, b->pos, HURT_SPARK);
    particles_explosion(&w->particles, b->weak, HURT_SPARK);
    world_add_trauma(w, tune.trauma_death);
    shatter_coils(w);
}

bool bosses_shot(World *w, Vec2 p)
{
    const BossOps *ops = ops_alive(w);
    if (ops == NULL || w->phase != PHASE_PLAYING) return false;   /* (on the intro card it isn't in play yet) */
    return ops->shot(w, p);
}

void bosses_lance(World *w, float x, float half)
{
    const BossOps *ops = ops_alive(w);
    if (ops != NULL && w->phase == PHASE_PLAYING) ops->lance(w, x, half);
}

void bosses_blast(World *w, Vec2 centre, float radius)
{
    const BossOps *ops = ops_alive(w);
    if (ops == NULL || w->phase != PHASE_PLAYING) return;
    if (ops->blast != NULL) ops->blast(w, centre, radius);   /* its seeds, its vines... */
    Vec2 d = vec2_sub(w->boss.weak, centre);
    if (w->boss.alive && d.x * d.x + d.y * d.y <= radius * radius) ops->shot(w, w->boss.weak);
}

void bosses_cleansed(World *w, int col, int row)
{
    const BossOps *ops = ops_alive(w);
    if (ops != NULL && ops->cleansed != NULL) ops->cleansed(w, col, row);
}

bool boss_point_in(Vec2 p, Vec2 centre, float radius)
{
    Vec2 d = vec2_sub(p, centre);
    return d.x * d.x + d.y * d.y <= radius * radius;
}

/* --- what the HUD and the demo bot ask (world.h) ---------------------------- */

const char *world_guardian_name(const World *w)
{
    const GuardianKind kind = w->guardian ? (GuardianKind)w->boss.kind : guardian_kind_for_wave(w->wave);
    return (kind == GUARDIAN_WYRM || kind >= GUARDIAN_COUNT) ? "THE LATTICE WYRM" : OPS[kind]->name;
}

const char *world_guardian_hint(const World *w)
{
    const GuardianKind kind = w->guardian ? (GuardianKind)w->boss.kind : guardian_kind_for_wave(w->wave);
    return (kind == GUARDIAN_WYRM || kind >= GUARDIAN_COUNT) ? "BREAK ITS CORES" : OPS[kind]->hint;
}

float world_guardian_health(const World *w, int *phase)
{
    if (!w->guardian) return -1.0f;
    if (w->boss.kind == GUARDIAN_WYRM) {
        if (phase != NULL) *phase = w->wyrm_phase;
        return w->wyrm_cores_total > 0 ? (float)w->wyrm_cores_alive / (float)w->wyrm_cores_total : -1.0f;
    }
    if (phase != NULL) *phase = w->boss.phase;
    return (float)w->boss.hp / (float)SDL_max(w->boss.hp_max, 1);
}

bool world_guardian_aim(const World *w, float *x)
{
    const BossOps *ops = ops_alive(w);
    return ops != NULL && w->phase == PHASE_PLAYING && ops->aim(w, x);
}
