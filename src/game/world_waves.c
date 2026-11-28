/* =============================================================================
 * game/world_waves.c: where a wave comes from, by mode (M10): the Classic
 * list, the Endless / Daily generator, the grove modifiers
 *
 * world_wave_def answers "what is wave N of this game?" as a WaveDef
 * (game/waves.h). It is a PURE function of the mode, the seed and the wave
 * number: it uses random number generators of its own, seeded from the seed
 * and the wave, and never the World's (which the player's actions stir). So
 * the same seed always gives the same waves whatever happens in play, which
 * is what makes the DAILY run the same for everyone.
 *
 *   CLASSIC  the hand-made list (data/groves/classic.txt, baked in). After
 *            its last guardian "THE THICKET IS QUIET" (a bonus), and the
 *            list starts again a step harder each time round: a LOOP
 *            (tune.classic_loop_*). If the list can't be used (none, or
 *            wyrm_every was changed under it) Classic plays generated waves.
 *   ENDLESS  generated: the wave curve the game had before the list
 *            (world_wave_coils, world_wave_coil_length, the grove's Coil
 *            types), with each wave's length and speed varied a little, and
 *            one MODIFIER rolled for each grove.
 *   DAILY    the same generator; the seed is the date (waves_daily_seed).
 *
 * THE MODIFIERS (one per grove, from tune.endless_modifier_first_grove):
 *   DARK GROVE   drawing only: World.dark (world_draw_bosses.c draws the
 *                darkness the Abyss Lantern uses, lit round everything that glows)
 *   OVERGROWTH   crystals heal mod_overgrowth_regrow times as fast, and each
 *                Rootline turn sprouts mod_overgrowth_sprouts crystals
 *   SWARM        every Coil of a wave becomes mod_swarm_split shorter ones
 *   BRITTLE      no crystal has more than mod_brittle_hp hits (thorns keep theirs)
 *   FRENZY       every Coil comes in frenzied for mod_frenzy_time (world_coils.c)
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/grove.h"
#include "game/tuning.h"

/* A generator for one wave of one game: its own stream, so asking for wave
 * 7 never depends on having asked for waves 1..6. 'stream' keeps the
 * different questions (the Coils, the '?' sides, the modifier) apart. */
static Rng wave_rng(Uint64 seed, int number, Uint64 stream)
{
    Rng r;
    rng_seed(&r, seed ^ ((Uint64)number * 0x9E3779B97F4A7C15ull), stream);
    return r;
}

static int waves_per_grove(void)
{
    return SDL_max(tune.wyrm_every, 1);
}

/* True if the Classic list fits the game as tuned: whole groves, and a
 * guardian where the rules expect one. */
static bool classic_usable(const WaveSet *set)
{
    const int per = waves_per_grove();
    return set->count >= per && set->count % per == 0 && set->waves[per - 1].guardian >= 0 && set->waves[0].guardian < 0;
}

int world_wave_loop(GameMode mode, int wave)
{
    if (mode != MODE_CLASSIC) return 0;
    const WaveSet *set = waves_classic();
    const int cycle = classic_usable(set) ? set->count : waves_per_grove() * GROVE_COUNT;
    return (SDL_max(wave, 1) - 1) / cycle;
}

GroveModifier world_wave_modifier(GameMode mode, Uint64 seed, int wave)
{
    if (mode == MODE_CLASSIC) return MOD_NONE;
    const int grove_number = (SDL_max(wave, 1) - 1) / waves_per_grove() + 1;   /* 1 = the game's first grove */
    /* Walked from the first grove that can have one, because a grove never
     * repeats the modifier of the grove before it: each roll needs the last. */
    int last = MOD_NONE;
    for (int g = SDL_max(tune.endless_modifier_first_grove, 1); g <= grove_number; g++) {
        Rng r = wave_rng(seed, g, 11u);
        int rolled = MOD_NONE;
        if (rng_float01(&r) < tune.endless_modifier_chance) {
            rolled = rng_range(&r, MOD_NONE + 1, MOD_COUNT);
            if (rolled == last) rolled = rolled + 1 < MOD_COUNT ? rolled + 1 : MOD_NONE + 1;   /* the next one round */
        }
        last = rolled;
    }
    return grove_number >= tune.endless_modifier_first_grove ? (GroveModifier)last : MOD_NONE;
}

void world_wave_generate(WaveDef *out, Uint64 seed, int wave, bool vary)
{
    wave_def_clear(out);
    if (guardian_wave(wave)) {
        out->guardian = (int)guardian_kind_for_wave(wave);   /* the grove's own */
        return;
    }
    Rng r = wave_rng(seed, wave, 3u);
    int length = world_wave_coil_length(wave);
    if (vary) {
        const int j = SDL_max(tune.endless_length_jitter, 0);
        length += rng_range(&r, -j, j + 1);
        out->speed = 1.0f + rng_float_range(&r, -tune.endless_speed_jitter, tune.endless_speed_jitter);
    }
    length = SDL_clamp(length, 3, WAVE_LENGTH_MAX);
    const int grove = grove_for_wave(wave);
    const int side = rng_range(&r, 0, 2) == 0 ? 1 : -1;
    out->coil_count = world_wave_coils(wave);
    /* One long Coil at once, then shorter ones at intervals, from alternating sides. */
    for (int i = 0; i < out->coil_count; i++) {
        out->coils[i] = (WaveCoil){
            .delay  = (float)WAVE_AUTO,
            .length = i == 0 ? length : SDL_max(length / 2, 3),
            .side   = (i % 2 == 0) ? side : -side,
            .type   = (int)coils_type_for(&r, grove),   /* by the grove: Armoured, Phase, Root or plain */
        };
    }
}

/* What the file (or the generator) left open: a '?' side, a type, and the
 * times. A Coil with no time comes coil_spawn_gap after the one before it,
 * and none comes before the one before it (the schedule is read in order). */
static void resolve(WaveDef *d, Uint64 seed, int wave)
{
    Rng r = wave_rng(seed, wave, 5u);
    const int grove = grove_for_wave(wave);
    float last = 0.0f;
    for (int i = 0; i < d->coil_count; i++) {
        WaveCoil *c = &d->coils[i];
        if (c->side == 0) c->side = rng_range(&r, 0, 2) == 0 ? 1 : -1;
        if (c->type < 0 || c->type >= COIL_TYPE_COUNT) c->type = (int)coils_type_for(&r, grove);
        if (c->delay < 0.0f) c->delay = i == 0 ? 0.0f : last + tune.coil_spawn_gap;
        c->delay = SDL_max(c->delay, last);
        last = c->delay;
    }
}

/* SWARM: every Coil becomes mod_swarm_split Coils of 1/split the length,
 * from alternating sides, spread over the gap to the next one. */
static void apply_swarm(WaveDef *d)
{
    /* No more than the wave has room for: a wave of many Coils splits less, but never drops Coils. */
    const int split = SDL_max(1, SDL_min(tune.mod_swarm_split, WAVE_SPAWN_MAX / SDL_max(d->coil_count, 1)));
    const WaveDef before = *d;   /* a copy to read from while 'd' is rewritten */
    d->coil_count = 0;
    float last = 0.0f;
    for (int i = 0; i < before.coil_count; i++) {
        for (int j = 0; j < split && d->coil_count < WAVE_SPAWN_MAX; j++) {
            WaveCoil c = before.coils[i];
            c.length = SDL_max(c.length / split, SDL_min(tune.mod_swarm_min_length, c.length));
            c.delay  = SDL_max(c.delay + (float)j * tune.coil_spawn_gap / (float)split, last);
            if (j % 2 == 1) c.side = -c.side;
            last = c.delay;
            d->coils[d->coil_count++] = c;
        }
    }
}

/* The wave, with 'modifier' applied (the cheat can force one; world_wave_def
 * asks which the grove really has). */
static void build_def(WaveDef *out, GameMode mode, Uint64 seed, int wave, GroveModifier modifier)
{
    const WaveSet *set = waves_classic();
    wave = SDL_max(wave, 1);
    if (mode == MODE_CLASSIC && classic_usable(set)) {
        *out = set->waves[(wave - 1) % set->count];
        const int loop = world_wave_loop(mode, wave);
        out->speed *= 1.0f + (float)loop * tune.classic_loop_speed;
        for (int i = 0; i < out->coil_count && loop > 0; i++) {   /* longer each time round, up to the cap (a longer hand-made one stays) */
            int *len = &out->coils[i].length;
            *len = SDL_max(*len, SDL_min(*len + loop * tune.classic_loop_length, tune.coil_length_max));
        }
    } else {
        world_wave_generate(out, seed, wave, mode != MODE_CLASSIC);
    }
    resolve(out, seed, wave);
    if (modifier == MOD_SWARM) apply_swarm(out);
}

void world_wave_def(WaveDef *out, GameMode mode, Uint64 seed, int wave)
{
    build_def(out, mode, seed, wave, world_wave_modifier(mode, seed, wave));
}

void world_wave_prepare(World *w)
{
    if (!w->modifier_forced) w->modifier = (int)world_wave_modifier(w->mode, w->seed, w->wave);
    w->loop = world_wave_loop(w->mode, w->wave);
    build_def(&w->def, w->mode, w->seed, w->wave, (GroveModifier)w->modifier);
}

void world_plan_wave(World *w)
{
    const WaveDef *d = &w->def;
    float pressure = wave_pressure(w->wave, w->difficulty);
    float speed = tune.coil_speed * (1.0f + pressure * tune.coil_speed_gain) * tune.difficulty_coil_speed[w->difficulty] * d->speed;
    coil_field_clear(&w->coils, speed);
    w->spawn_count = 0;
    w->spawn_next  = 0;
    w->wave_time   = 0.0f;
    w->guardian    = d->guardian >= 0;
    if (w->guardian) {   /* a guardian wave: the guardian alone (world_bosses.c); the Wyrm enters from either side */
        guardians_plan(w, rng_range(&w->rng, 0, 2) == 0 ? 1 : -1);
        return;
    }
    for (int i = 0; i < d->coil_count && i < WAVE_SPAWN_MAX; i++) {
        const WaveCoil *c = &d->coils[i];
        w->spawns[i] = (WaveSpawn){ .delay = c->delay, .length = c->length, .side = c->side, .type = (Uint8)c->type };
    }
    w->spawn_count = SDL_min(d->coil_count, WAVE_SPAWN_MAX);
}

bool world_grove_first_wave(const World *w)
{
    return (SDL_max(w->wave, 1) - 1) % waves_per_grove() == 0;
}

void world_modifier_announce(World *w)
{
    if (w->modifier != MOD_NONE) world_emit(w, EVT_MODIFIER_STARTED, w->modifier, (float)GAME_WIDTH * 0.5f);
}

float modifiers_regrow_rate(const World *w)
{
    return w->modifier == MOD_OVERGROWTH ? tune.mod_overgrowth_regrow : 1.0f;
}

int modifiers_sprouts(const World *w)
{
    return w->modifier == MOD_OVERGROWTH ? tune.mod_overgrowth_sprouts : 1;
}

void modifiers_update(World *w, float dt)
{
    /* DARK GROVE: the dark comes on (and lifts) smoothly; never over the
     * Harvest Run or the upgrade choice, which are rewards. */
    const bool dark = w->modifier == MOD_DARK && w->phase != PHASE_HARVEST_RUN && w->phase != PHASE_UPGRADE;
    const float want = dark ? tune.mod_dark : 0.0f, step = tune.mod_dark_rate * dt;
    w->dark += SDL_clamp(want - w->dark, -step, step);
    w->quiet_time = SDL_max(0.0f, w->quiet_time - dt);

    if (w->modifier != MOD_BRITTLE || w->phase == PHASE_HARVEST_RUN) return;
    /* BRITTLE: every crystal is worn down to its last hit(s), whenever it
     * grew. Thorns are the armoured kind: they keep theirs. */
    const Uint8 hp = (Uint8)SDL_clamp(tune.mod_brittle_hp, 1, 255);
    for (int row = 0; row < GRID_ROWS; row++) {
        for (int col = 0; col < GRID_COLS; col++) {
            if (w->grid.cells[row][col] != CELL_EMPTY && w->grid.cells[row][col] != CELL_THORN && w->grid.hp[row][col] > hp) {
                w->grid.hp[row][col] = hp;
            }
        }
    }
}

void world_thicket_quiet(World *w)
{
    if (w->mode != MODE_CLASSIC) return;
    const WaveSet *set = waves_classic();
    const int cycle = classic_usable(set) ? set->count : waves_per_grove() * GROVE_COUNT;
    if (w->wave % cycle != 0) return;        /* not the list's last guardian */
    const int loops = w->wave / cycle;       /* times round so far: the bonus grows with each */
    const int before = w->score;
    world_add_score(w, tune.classic_victory_bonus * loops, (float)GAME_WIDTH * 0.5f);
    w->quiet_bonus = w->score - before;      /* what was really paid (the difficulty multiplies it), for the card */
    w->quiet_time  = tune.classic_victory_time;
    world_emit(w, EVT_THICKET_QUIET, loops, (float)GAME_WIDTH * 0.5f);
}
