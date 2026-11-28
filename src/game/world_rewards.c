/* =============================================================================
 * game/world_rewards.c: capsules, the capsule WEAPONS and ELITES in a session
 * (DESIGN.md 4, "Scoring and rewards"; the data is game/rewards.h)
 *
 * CAPSULES. A creature that is shot may drop one (tune.capsule_chance, a
 * chance per kind of creature); an Elite and a guardian always do. A capsule
 * sinks straight down at capsule_fall_speed, through the crystals (it is
 * light, not a thing), to the row just above the bottom, which is always
 * free (pruner_lowest_shootable_row: nothing may grow under it). There it
 * lies for capsule_ground_time and then fades. The Pruner takes it by touch.
 *
 * WEAPONS. A weapon capsule switches its weapon on at level 1 for
 * tune.weapon_time seconds; the SAME capsule again raises the level (to 3)
 * and refills the clock; a DIFFERENT one replaces it at level 1. Losing a
 * life costs a level. The weapon never changes pruner.c: it changes the
 * NUMBERS the Pruner flies by (PrunerStats), together with the craft and
 * the upgrades, in rewards_apply_stats; and what the lance needs.
 *
 * ELITES. From tune.elite_first_wave a creature that arrives may be an
 * Elite (elite_chance): bigger, it takes elite_hits shots (the lance still
 * destroys it at once), is worth elite_score times the points and always
 * drops a capsule. It behaves exactly as its kind does.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/tuning.h"

static const Color CAPSULE_SPARK = { 1.0f, 0.9f, 0.5f, 1.0f };   /* warm gold (art direction: colours stay in code) */
static const Color ELITE_SPARK   = { 1.0f, 0.4f, 0.9f, 1.0f };   /* the Elites' magenta ring */

/* The level of the weapon that is on, as an index into the per-level
 * tuning rows (0..2), or -1 if 'type' isn't the weapon that is on. */
static int weapon_index(const World *w, WeaponType type)
{
    if (w->rewards.weapon != type || w->rewards.weapon_level < 1) return -1;
    return SDL_min((int)w->rewards.weapon_level, WEAPON_LEVEL_MAX) - 1;
}

void rewards_apply_stats(World *w)
{
    const ShipDef *ship = ship_def(w->ship);
    PrunerStats s = pruner_base_stats();
    s.speed         *= ship->speed * (1.0f + upgrades_bonus(w, UPGRADE_SPEED));
    s.dash_cooldown *= ship->dash_cooldown * SDL_max(0.1f, 1.0f - upgrades_bonus(w, UPGRADE_DASH));
    s.shot_speed    *= ship->shot_speed * (1.0f + upgrades_bonus(w, UPGRADE_SHOT_SPEED));
    s.shots         += ship->extra_shots + (int)(upgrades_bonus(w, UPGRADE_SHOT) + 0.5f);
    int level = weapon_index(w, WEAPON_RAPID);
    if (level >= 0) {
        s.shots      += tune.rapid_extra_shots[level];
        s.shot_speed *= tune.rapid_shot_speed[level];
    }
    level = weapon_index(w, WEAPON_SPREAD);
    if (level >= 0) {
        s.fan       = tune.spread_shots[level];
        s.fan_angle = tune.spread_angle[level] * SDL_PI_F / 180.0f;   /* the file is in degrees */
        s.shots    += tune.spread_extra_shots[level];
    }
    level = weapon_index(w, WEAPON_PIERCE);
    if (level >= 0) s.pierce += tune.pierce_count[level];
    if (w->rewards.surge == SURGE_OVERDRIVE) {   /* a short burst of everything */
        s.shots         += tune.overdrive_extra_shots;
        s.shot_speed    *= tune.overdrive_shot_speed;
        s.fire_cooldown *= tune.overdrive_cooldown;
        s.pierce        += tune.overdrive_pierce;
    }
    w->pruner.stats = s;
}

int world_lance_need(const World *w)
{
    float need = (float)tune.lance_crystals * SDL_max(0.1f, 1.0f - upgrades_bonus(w, UPGRADE_LANCE));
    int level = weapon_index(w, WEAPON_LANCE);
    if (level >= 0) need *= tune.lance_plus_charge[level];
    return SDL_max(1, (int)(need + 0.5f));
}

float world_lance_half_width(const World *w)
{
    int level = weapon_index(w, WEAPON_LANCE);
    return tune.lance_half_width * (level >= 0 ? tune.lance_plus_width[level] : 1.0f);
}

float world_pruner_hit_scale(const World *w)
{
    return ship_def(w->ship)->hit_radius;
}

float rewards_capsule_ground_time(const World *w)
{
    return tune.capsule_ground_time * (1.0f + upgrades_bonus(w, UPGRADE_CAPSULES));
}

/* --- capsules ------------------------------------------------------------- */

/* Where a capsule comes to rest: the middle of the row above the bottom
 * one. No crystal can ever stand there, so the Pruner can always reach it. */
static float rest_y(void)
{
    return (float)GAME_HEIGHT - GRID_CELL * 1.5f;
}

CapsuleKind rewards_roll_capsule(World *w, bool elite)
{
    if (rng_float01(&w->rng) < (elite ? tune.capsule_surge_elite : tune.capsule_surge_chance)) return CAPSULE_SURGE;   /* the rare one */
    if (rng_float01(&w->rng) < tune.capsule_special_chance) return CAPSULE_SPECIAL;
    return (CapsuleKind)rng_range(&w->rng, CAPSULE_RAPID, CAPSULE_SPECIAL);   /* one of the four weapons (the top end is excluded) */
}

bool rewards_drop_capsule(World *w, Vec2 at, CapsuleKind kind)
{
    for (int i = 0; i < CAPSULE_MAX; i++) {
        Capsule *c = &w->rewards.capsules[i];
        if (c->active) continue;
        *c = (Capsule){ .active = true, .kind = (Uint8)kind };
        /* Which special is inside is rolled NOW, so the capsule can show it (the top end of the range is excluded). */
        if (kind == CAPSULE_SPECIAL) c->special = (Uint8)rng_range(&w->rng, SPECIAL_PRUNE, SPECIAL_COUNT);
        if (kind == CAPSULE_SURGE)   c->special = (Uint8)rng_range(&w->rng, SURGE_OVERDRIVE, SURGE_COUNT);
        w->rewards.drought = 0.0f;   /* a drop ends the dry spell */
        c->pos.x = clampf(at.x, GRID_CELL, (float)GAME_WIDTH - GRID_CELL);   /* never half off a side */
        c->pos.y = SDL_min(at.y, rest_y());
        c->prev_pos = c->pos;
        world_emit(w, EVT_CAPSULE_DROPPED, (int)kind, c->pos.x);
        return true;
    }
    return false;
}

/* The capsule weapon 'type' is picked up: a level more of the same, or a
 * new one at level 1; either way a full clock. */
static void take_weapon(World *w, WeaponType type)
{
    Rewards *rw = &w->rewards;
    const bool lance_was_ready = w->lance_charge >= world_lance_need(w);
    rw->weapon_level = (rw->weapon == type) ? (Uint8)SDL_min(rw->weapon_level + 1, WEAPON_LEVEL_MAX) : 1;
    rw->weapon       = (Uint8)type;
    rw->weapon_time  = tune.weapon_time * (1.0f + upgrades_bonus(w, UPGRADE_CAPSULES));
    world_emit(w, EVT_WEAPON_CHANGED, rw->weapon_level, w->pruner.pos.x);
    /* LANCE+ lowers what the lance needs: the charge it has may now be enough. */
    if (!lance_was_ready && w->lance_charge >= world_lance_need(w)) world_emit(w, EVT_LANCE_READY, 0, w->pruner.pos.x);
}

void rewards_take(World *w, CapsuleKind kind, SpecialType special)
{
    const float x = w->pruner.pos.x;
    world_emit(w, EVT_CAPSULE_TAKEN, (int)kind, x);
    world_add_score(w, tune.score_capsule, x);
    particles_sparks(&w->particles, w->pruner.pos, CAPSULE_SPARK, 10, -1.0f);
    if (kind < CAPSULE_SPECIAL) {
        /* The weapons are in the capsules' order, one further on (WEAPON_NONE is 0). */
        take_weapon(w, (WeaponType)(WEAPON_RAPID + ((int)kind - CAPSULE_RAPID)));
        return;
    }
    if (kind == CAPSULE_SURGE) {
        surge_start(w, (SurgeType)special);   /* (for a surge capsule, 'special' holds the SurgeType) */
        return;
    }
    if (!specials_gain(w, special)) {   /* a full rack: the capsule scores instead */
        world_add_score(w, tune.score_capsule_spare, x);
        world_emit(w, EVT_SPECIAL_GAINED, SPECIAL_NONE, x);
    }
}

static void update_capsules(World *w, float dt)
{
    const Pruner *p = &w->pruner;
    const float reach = tune.capsule_pickup_radius * tune.capsule_pickup_radius;
    for (int i = 0; i < CAPSULE_MAX; i++) {
        Capsule *c = &w->rewards.capsules[i];
        if (!c->active) continue;
        c->prev_pos = c->pos;
        if (c->pos.y < rest_y()) {
            c->pos.y = SDL_min(c->pos.y + tune.capsule_fall_speed * dt, rest_y());
        } else {
            c->ground_time += dt;
            if (c->ground_time >= rewards_capsule_ground_time(w)) c->active = false;   /* faded: nobody came */
        }
        Vec2 d = vec2_sub(c->pos, p->pos);
        if (c->active && p->alive && d.x * d.x + d.y * d.y <= reach) {
            c->active = false;
            rewards_take(w, (CapsuleKind)c->kind, (SpecialType)c->special);
        }
    }
}

/* The weapon's clock only runs while a wave is being played: the breaths
 * between waves don't use it up. */
static void update_weapon(World *w, float dt)
{
    Rewards *rw = &w->rewards;
    if (rw->weapon == WEAPON_NONE || w->phase != PHASE_PLAYING) return;
    rw->weapon_time -= dt;
    if (rw->weapon_time > 0.0f) return;
    rw->weapon = WEAPON_NONE;
    rw->weapon_level = 0;
    rw->weapon_time = 0.0f;
    world_emit(w, EVT_WEAPON_CHANGED, 0, w->pruner.pos.x);
}

void rewards_update(World *w, const Input *in, float dt)
{
    if (w->phase == PHASE_PLAYING) w->rewards.drought += dt;
    update_capsules(w, dt);
    surges_update(w, dt);
    update_weapon(w, dt);
    if (w->phase == PHASE_PLAYING && w->pruner.alive && input_pressed(in, ACTION_USE)) specials_use(w);
    specials_update(w, dt);
}

void rewards_player_died(World *w)
{
    Rewards *rw = &w->rewards;
    if (rw->weapon == WEAPON_NONE || tune.weapon_death_levels <= 0) return;
    int level = (int)rw->weapon_level - tune.weapon_death_levels;
    rw->weapon_level = (Uint8)SDL_max(level, 0);
    if (level <= 0) {
        rw->weapon = WEAPON_NONE;
        rw->weapon_time = 0.0f;
    }
    world_emit(w, EVT_WEAPON_CHANGED, rw->weapon_level, w->pruner.pos.x);
}

/* --- creatures: drops and Elites ------------------------------------------ */

void rewards_creature_killed(World *w, CreatureKind kind, Vec2 pos, bool elite)
{
    if (elite) {
        particles_explosion(&w->particles, pos, ELITE_SPARK);
        world_add_trauma(w, tune.trauma_bloom);
        world_emit(w, EVT_ELITE_KILLED, (int)kind, pos.x);
    } else if (rng_float01(&w->rng) >= tune.capsule_chance[kind]) {
        return;   /* no drop this time */
    }
    rewards_drop_capsule(w, pos, rewards_roll_capsule(w, elite));
}

/* A Coil HEAD was destroyed: it may drop a capsule. The chance grows with the
 * time since the last drop (the "pity clock"), so a long dry spell always ends. */
void rewards_head_killed(World *w, Vec2 pos)
{
    const float chance = SDL_min(tune.capsule_head_chance + tune.capsule_pity_rate * w->rewards.drought, tune.capsule_pity_max);
    if (rng_float01(&w->rng) < chance) rewards_drop_capsule(w, pos, rewards_roll_capsule(w, false));
}

/* A wave was cleared: without a life lost it pays a capsule, falling from
 * somewhere along the top of the field. */
void rewards_wave_cleared(World *w)
{
    if (w->wave_life_lost || rng_float01(&w->rng) >= tune.capsule_clear_chance) return;
    const float x = GRID_CELL * 4.0f + rng_float01(&w->rng) * ((float)GAME_WIDTH - GRID_CELL * 8.0f);
    rewards_drop_capsule(w, vec2(x, critter_band_top()), rewards_roll_capsule(w, false));
}

void rewards_maybe_elite(World *w, bool *elite, Uint8 *hp, float x)
{
    const bool forced = w->rewards.force_elite;
    w->rewards.force_elite = false;
    /* The wave is asked FIRST, so before elite_first_wave no random number
     * is drawn (|| stops at the first true part: "short-circuit"). */
    if (!forced && (w->wave < tune.elite_first_wave || rng_float01(&w->rng) >= tune.elite_chance)) return;
    *elite = true;
    *hp = (Uint8)SDL_clamp(tune.elite_hits, 1, 255);
    world_emit(w, EVT_ELITE_ARRIVED, 0, x);
}

bool rewards_elite_absorbs(World *w, Uint8 *hp, Vec2 pos)
{
    if (*hp <= 1) return false;   /* its last hit (or not an Elite at all: hp 0) */
    (*hp)--;
    particles_sparks(&w->particles, pos, ELITE_SPARK, 6, 1.0f);
    world_emit(w, EVT_ELITE_HIT, *hp, pos.x);
    return true;
}

int rewards_creature_points(int base, bool elite)
{
    return elite ? (int)((float)base * tune.elite_score + 0.5f) : base;
}
