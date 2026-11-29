/* =============================================================================
 * game/world.c: the rules of Neon Orbit (see world.h)
 *
 * Every tick runs the same steps in the same order, so a seed and the
 * inputs always replay the same game:
 *   the fighter flies (flight.c) -> its weapons and the lock (arms.c) ->
 *   shots and bolts fly and hit -> foes fly and fire (foes.c) -> rocks
 *   tumble (rocks.c) -> cells and crates are picked up, the dock (loot.c) ->
 *   the ring turns and the swarm spreads (station.c) -> the camera follows.
 * The rules never play a sound or draw: they EMIT events (core/events.h)
 * and spawn effects (World.fx, which nothing in the rules reads).
 * ============================================================================= */

#include "game/world.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "systems/save.h"   /* GAME_SETTING_*: the game's own settings */
#include "game/arms.h"
#include "game/flight.h"
#include "game/foes.h"
#include "game/loot.h"
#include "game/rocks.h"
#include "game/shapes.h"
#include "game/station.h"

static const Color WRECK = { 0.4f, 0.9f, 1.0f, 1.0f };

void world_emit(World *w, EventType type, int value, Vec3 at)
{
    /* The engine's events carry an x in screen units for stereo panning;
     * here the world's x is squeezed into the screen's width. */
    const float x = (float)GAME_WIDTH * 0.5f + clampf(at.x / tune.patrol_radius, -1.0f, 1.0f) * (float)GAME_WIDTH * 0.5f;
    GameEvent e = {
        .type = type, .value = value, .x = x,
        .wave = w->wave, .lives = w->lives, .score = w->score,
        .difficulty = (int)w->difficulty, .mode = (int)w->mode,
        .flawless = !w->wave_life_lost, .perfect = w->wave_misses == 0,
        .cheated = w->cheated || w->demo,
    };
    events_push(&w->events, &e);
}

static void set_phase(World *w, WorldPhase phase)
{
    w->phase = phase;
    w->phase_time = 0.0f;
}

void world_add_trauma(World *w, float amount)
{
    w->trauma = SDL_min(1.0f, w->trauma + amount);
}

void world_combo_hit(World *w, Vec3 at)
{
    const int before = SDL_max(w->combo, 1);
    w->combo = (w->combo_time > 0.0f) ? SDL_min(before + 1, tune.combo_max) : 1;
    w->combo_time = tune.combo_window;
    if (w->combo != before) world_emit(w, EVT_COMBO_CHANGED, w->combo, at);
}

static void combo_break(World *w)
{
    if (w->combo > 1) world_emit(w, EVT_COMBO_CHANGED, 1, w->fighter.pos);
    w->combo = 1;
    w->combo_time = 0.0f;
}

void world_add_score(World *w, int points, Vec3 at)
{
    const int gained = (int)((float)points * difficulty_profile(w->difficulty)->score_multiplier + 0.5f);
    if (gained <= 0) return;
    w->score += gained;
    world_emit(w, EVT_SCORE_CHANGED, gained, at);
    while (tune.extra_life_every > 0 && w->score >= w->next_extra_life) {
        w->next_extra_life += tune.extra_life_every;
        if (w->lives < tune.lives_max) {
            w->lives++;
            world_emit(w, EVT_EXTRA_LIFE, 0, at);
        }
    }
}

int world_foes_alive_of(const World *w, FoeKind kind)
{
    int n = 0;
    for (int i = 0; i < FOE_MAX; i++) n += (w->foes[i].active && w->foes[i].kind == kind) ? 1 : 0;
    return n;
}

int world_foes_alive(const World *w)
{
    int n = 0;
    for (int i = 0; i < FOE_MAX; i++) n += w->foes[i].active ? 1 : 0;
    return n;
}

int world_wave_foes(int wave, Difficulty d, FoeKind kind)
{
    const float p = wave_pressure(wave, d);
    const int n = SDL_max(wave, 1) - 1;
    switch (kind) {
    case FOE_BOMBER: return wave < tune.bomber_first_wave ? 0 : SDL_min(tune.bomber_base + (int)((float)n * tune.bomber_per_wave * (0.5f + p)), FOE_MAX / 4);
    case FOE_MINE:   return wave < tune.mine_first_wave ? 0 : SDL_min(tune.mine_base + n * tune.mine_per_wave, FOE_MAX / 4);
    case FOE_RAIDER:
    case FOE_KIND_COUNT:
    default:         return SDL_min(tune.raider_base + (int)((float)n * tune.raider_per_wave * (0.5f + p)), FOE_MAX / 2);
    }
}

float world_swarm_share(const World *w)
{
    return station_swarm_share(&w->station);
}

static void start_wave(World *w, int wave)
{
    w->wave = wave;
    w->wave_life_lost = false;
    w->wave_misses = 0;
    /* CLASSIC plays the same waves every game: its randomness restarts from
     * the wave's number. The other modes carry on from the game's seed. */
    if (w->mode == MODE_CLASSIC) rng_seed(&w->rng, 2000u + (Uint64)wave, 1u);
    for (int k = 0; k < FOE_KIND_COUNT; k++) w->to_spawn[k] = world_wave_foes(wave, w->difficulty, (FoeKind)k);
    w->spawn_timer = 0.0f;
    set_phase(w, PHASE_WAVE_INTRO);
    world_emit(w, EVT_WAVE_STARTED, 0, vec3(0.0f, 0.0f, 0.0f));
    if (w->to_spawn[FOE_BOMBER] > 0) speech_say(&w->radio, "SPINDLE: BOMBERS INBOUND. KEEP THEM OFF THE RING", tune.radio_time);
    else speech_say(&w->radio, "SPINDLE: RAIDERS ON THE SCOPE. GOOD HUNTING", tune.radio_time);
}

void world_start(World *w, const GameSetup *setup)
{
    /* Copy the setup FIRST: 'setup' may point at w->setup itself ("play
     * again"), which the memset below would wipe. */
    const GameSetup s = *setup;
    SDL_memset(w, 0, sizeof *w);
    w->setup      = s;
    w->mode       = s.mode;
    w->difficulty = s.difficulty;
    w->seed       = s.seed;
    w->demo       = s.demo;
    w->speed_percent = s.speed_percent > 0 ? s.speed_percent : 100;
    w->cheat_infinite_lives = s.infinite_lives;
    w->cheated    = s.infinite_lives || s.cheat_ship;
    w->ship       = (s.ship >= 0 && s.ship < SHIP_COUNT) ? s.ship : SHIP_BALANCED;
    w->lives      = difficulty_profile(w->difficulty)->lives;
    w->next_extra_life = tune.extra_life_every;
    w->combo = 1;
    w->shake_strength = 1.0f;
    w->mouse_speed = 1.0f;
    w->aim_help = true;
    rng_seed(&w->rng, s.seed, 1u);
    particles3_init(&w->fx, s.seed ^ 0x5EEDull);   /* effects have their own randomness */
    station_init(&w->station);
    inventory_clear(&w->cargo);
    arms_init(w);
    flight_spawn(w, 0.0f);
    if (w->mode == MODE_CLASSIC) rng_seed(&w->rng, 1999u, 1u);   /* the same rocks every CLASSIC game */
    rocks_fill(w);
    world_emit(w, EVT_GAME_STARTED, 0, vec3(0.0f, 0.0f, 0.0f));
    start_wave(w, 1);
}

void world_hurt_fighter(World *w, float damage, int what)
{
    Fighter *f = &w->fighter;
    if (!f->alive || f->invuln > 0.0f || w->cheat_immortal || damage <= 0.0f) return;
    f->hit_flash = 0.25f;
    f->shield_wait = tune.shield_delay;
    world_add_trauma(w, tune.trauma_hit);
    if (f->shield > 0.0f) {
        f->shield = SDL_max(0.0f, f->shield - damage);
        world_emit(w, EVT_SHIELD_HIT, (int)(100.0f * f->shield / SDL_max(1.0f, ship_def(w->ship)->shield)), f->pos);
        return;
    }
    /* No shield left: the fighter is lost, and what it carried with it. */
    f->alive = false;
    f->dead_time = 0.0f;
    w->wave_life_lost = true;
    combo_break(w);
    inventory_clear(&w->cargo);
    aim3_lock_clear(&w->lock);
    if (!w->cheat_infinite_lives) w->lives--;
    particles3_explosion(&w->fx, f->pos, WRECK, tune.fighter_size * 2.0f, 60);
    world_add_trauma(w, tune.trauma_death);
    world_emit(w, EVT_PLAYER_HIT, what, f->pos);
}

static void game_over(World *w)
{
    set_phase(w, PHASE_GAME_OVER);
    world_emit(w, EVT_GAME_OVER, 0, vec3(0.0f, 0.0f, 0.0f));
}

/* After the explosion: the next fighter, or game over on the last life. */
static void update_dead_fighter(World *w)
{
    if (w->fighter.alive || w->fighter.dead_time < tune.fighter_dead_time) return;
    if (w->lives <= 0) {
        game_over(w);
        return;
    }
    flight_spawn(w, difficulty_profile(w->difficulty)->respawn_invuln);
    arms_init(w);
}

/* This wave's foes arrive one by one, the raiders first. */
static void spawn_foes(World *w, float dt)
{
    w->spawn_timer -= dt;
    if (w->spawn_timer > 0.0f) return;
    for (int k = 0; k < FOE_KIND_COUNT; k++) {
        if (w->to_spawn[k] <= 0) continue;
        if (foes_spawn(w, (FoeKind)k)) w->to_spawn[k]--;
        w->spawn_timer = tune.foe_spawn_gap;
        return;
    }
}

/* Everything that moves, in the order the rules need. */
static void step(World *w, const Input *in, float dt, bool foes_on)
{
    flight_update(w, in, dt);
    arms_update(w, in, dt);
    arms_shots_update(w, dt);
    if (foes_on) foes_update(w, dt);
    rocks_update(w, dt);
    loot_update(w, dt);
    const float chance = tune.swarm_chance * (1.0f + tune.swarm_gain * wave_pressure(w->wave, w->difficulty));
    station_update(w, dt, w->phase == PHASE_PLAYING ? chance : 0.0f);
    update_dead_fighter(w);
    flight_camera(w, dt);
}

static void update_playing(World *w, const Input *in, float dt)
{
    spawn_foes(w, dt);
    step(w, in, dt, true);
    if (w->phase != PHASE_PLAYING) return;   /* game over */
    if (world_swarm_share(w) >= tune.swarm_lose_share) {
        speech_say(&w->radio, "SPINDLE: THE RING IS LOST", tune.radio_time * 2.0f);
        world_emit(w, EVT_STATION_LOST, 0, vec3(0.0f, 0.0f, 0.0f));
        game_over(w);
        return;
    }
    int left = 0;
    for (int k = 0; k < FOE_KIND_COUNT; k++) left += w->to_spawn[k];
    if (w->fighter.alive && left == 0 && world_foes_alive(w) == 0) {
        world_emit(w, EVT_WAVE_CLEARED, 0, vec3(0.0f, 0.0f, 0.0f));
        world_add_score(w, tune.wave_clear_bonus * w->wave, vec3(0.0f, 0.0f, 0.0f));
        speech_say(&w->radio, "SPINDLE: SKY IS CLEAR. STAND BY", tune.radio_time);
        set_phase(w, PHASE_WAVE_CLEAR);
    }
}

/* FIRE plays again (after a moment, so a held FIRE can't skip the screen):
 * the same setup with the next seed (the Daily run keeps its seed). */
static void update_game_over(World *w, const Input *in, float dt)
{
    step(w, in, dt, true);
    if (w->phase_time < tune.game_over_input_delay || !input_pressed(in, ACTION_FIRE)) return;
    GameSetup again = w->setup;
    const int hi = w->hi_score;
    const float shake = w->shake_strength, mouse = w->mouse_speed;
    const bool invert = w->invert_pitch, cockpit = w->cockpit, help = w->aim_help;
    if (w->mode != MODE_DAILY) again.seed = w->seed * 6364136223846793005ull + 1442695040888963407ull;
    world_start(w, &again);
    w->hi_score = hi;
    w->shake_strength = shake;
    w->mouse_speed = mouse;
    w->invert_pitch = invert;
    w->cockpit = cockpit;
    w->aim_help = help;
}

void world_update(World *w, const Input *in, float dt)
{
    events_clear(&w->events);
    w->time       += dt;
    w->phase_time += dt;
    w->trauma = SDL_max(0.0f, w->trauma - tune.trauma_decay * dt);
    if (w->combo_time > 0.0f) {
        w->combo_time -= dt;
        if (w->combo_time <= 0.0f) combo_break(w);
    }
    speech_update(&w->radio, dt);
    particles3_update(&w->fx, dt, NULL, NULL);   /* space has no ground to stop them */

    switch (w->phase) {
    case PHASE_WAVE_INTRO:
        step(w, in, dt, true);
        if (w->phase == PHASE_WAVE_INTRO && w->phase_time >= tune.wave_intro_time) set_phase(w, PHASE_PLAYING);
        break;
    case PHASE_PLAYING:
        update_playing(w, in, dt);
        break;
    case PHASE_WAVE_CLEAR:
        step(w, in, dt, true);
        if (w->phase == PHASE_WAVE_CLEAR && w->phase_time >= tune.wave_clear_time) start_wave(w, w->wave + 1);
        break;
    case PHASE_GAME_OVER:
        update_game_over(w, in, dt);
        break;
    }
}

void orbit_apply_settings(World *w, const int *values)
{
    /* MOUSE SPEED's bar of 9 steps: 0.4x .. 2.0x, step 4 (the default) is 1x. */
    w->mouse_speed = 0.4f + 0.15f * (float)values[GAME_SETTING_MOUSE_SPEED];
    w->invert_pitch = values[GAME_SETTING_INVERT] == 1;
    w->cockpit = values[GAME_SETTING_VIEW] == 1;
    w->aim_help = values[GAME_SETTING_AIM_HELP] == 0;
}

bool world_hiscore_counts(const World *w)
{
    return !w->cheated && !w->demo && w->speed_percent >= 100;
}

void world_set_speed(World *w, int percent)
{
    w->speed_percent = SDL_min(w->speed_percent, percent);   /* once slowed, the run stays marked */
}

float world_music_intensity(const World *w)
{
    if (w->phase != PHASE_PLAYING) return 0.3f;
    if (w->lives <= 1 || world_swarm_share(w) > tune.swarm_lose_share * 0.6f) return 1.0f;
    return SDL_min(1.0f, 0.5f + 0.5f * wave_pressure(w->wave, w->difficulty));
}

void world_apply_autofire(const World *w, Input *in)
{
    if (w->phase == PHASE_GAME_OVER) return;   /* there FIRE means "play again": never pressed for you */
    in->down[ACTION_FIRE] = true;
    in->pressed[ACTION_FIRE] = !in->was_down[ACTION_FIRE];
}

/* ---- Dev cheats ----------------------------------------------------------- */

void world_cheat_set_infinite_lives(World *w, bool on)
{
    w->cheat_infinite_lives = on;
    if (on) w->cheated = true;
}

void world_cheat_set_immortal(World *w, bool on)
{
    w->cheat_immortal = on;
    if (on) w->cheated = true;
}

void world_cheat_clear_wave(World *w)
{
    if (w->phase != PHASE_PLAYING) return;
    w->cheated = true;
    for (int i = 0; i < FOE_MAX; i++) {
        if (w->foes[i].active) particles3_explosion(&w->fx, w->foes[i].pos, shapes_foe_color(w->foes[i].kind), tune.raider_size, 20);
        w->foes[i].active = false;
    }
    for (int k = 0; k < FOE_KIND_COUNT; k++) w->to_spawn[k] = 0;
}

void world_cheat_skip_wave(World *w)
{
    if (w->phase == PHASE_GAME_OVER) return;
    w->cheated = true;
    for (int i = 0; i < FOE_MAX; i++) w->foes[i].active = false;
    start_wave(w, w->wave + 1);
}
