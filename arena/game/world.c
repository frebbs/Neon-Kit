/* =============================================================================
 * game/world.c: the rules of the arena game (see world.h)
 *
 * Every tick runs the same steps in the same order, so a seed and the
 * inputs always replay the same game:
 *   the figure walks and turns its gun -> FIRE sends a shot the way the gun
 *   points -> shots fly and retire when they leave the screen.
 * The rules never play a sound or draw: they EMIT events (core/events.h) and
 * spawn particles; the engine's listeners and world_draw.c do the rest.
 * ============================================================================= */

#include "game/world.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"

static const Color SHOT_SPARK = { 0.3f, 0.9f, 1.0f, 1.0f };   /* effect colour (art direction: colours stay in code) */

/* Adds an event to this tick's queue, with the snapshot every event carries
 * (wave, lives, score...), so a listener never has to look back into the World. */
static void emit(World *w, EventType type, int value, float x)
{
    GameEvent e = {
        .type = type, .value = value, .x = x,
        .wave = w->wave, .lives = w->lives, .score = w->score,
        .difficulty = (int)w->difficulty, .mode = (int)w->mode,
        .flawless = true, .perfect = true,   /* (nothing can be lost or missed yet) */
        .cheated = w->cheated || w->demo,
    };
    events_push(&w->events, &e);
}

static void set_phase(World *w, WorldPhase phase)
{
    w->phase = phase;
    w->phase_time = 0.0f;
}

float world_player_height(const World *w)
{
    return tune.player_size * ship_def(w->ship)->draw_scale;
}

int world_shot_limit(const World *w)
{
    return SDL_clamp(tune.player_shots + ship_def(w->ship)->extra_shots, 1, SHOT_MAX);
}

int world_shots_active(const World *w)
{
    int n = 0;
    for (int i = 0; i < SHOT_MAX; i++) n += w->shots[i].active;   /* a bool counts as 0 or 1 */
    return n;
}

static void start_wave(World *w, int wave)
{
    w->wave = wave;
    set_phase(w, PHASE_WAVE_INTRO);
    emit(w, EVT_WAVE_STARTED, 0, (float)GAME_WIDTH * 0.5f);
}

void world_start(World *w, const GameSetup *setup)
{
    /* Copy the setup FIRST: 'setup' may point at w->setup itself ("play
     * again"), which the memset below would wipe. */
    GameSetup s = *setup;
    SDL_memset(w, 0, sizeof *w);   /* 'sizeof *w': the size of the World it points at, not of the pointer */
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
    w->shake_strength = 1.0f;
    rng_seed(&w->rng, s.seed, 1u);
    particles_init(&w->particles, s.seed ^ 0x5EEDull);   /* effects have their own randomness (render/particle.h) */

    /* The figure: in the middle of the screen, gun to the right. */
    Player *p = &w->player;
    p->pos = p->prev_pos = vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f);
    p->aim = vec2(1.0f, 0.0f);
    p->alive = true;

    emit(w, EVT_GAME_STARTED, 0, (float)GAME_WIDTH * 0.5f);
    start_wave(w, 1);
}

/* FIRE held: a shot leaves the gun whenever one is allowed to. True if one did. */
static bool try_fire(World *w, const Input *in)
{
    Player *p = &w->player;
    if (!input_down(in, ACTION_FIRE) || p->fire_cooldown > 0.0f) return false;
    if (world_shots_active(w) >= world_shot_limit(w)) return false;
    for (int i = 0; i < SHOT_MAX; i++) {
        Shot *s = &w->shots[i];
        if (s->active) continue;
        /* A compound literal assigns the WHOLE struct, so nothing of the
         * shot that used this slot before is left over. */
        *s = (Shot){ .active = true, .dir = p->aim };
        s->pos = s->prev_pos = stickman_muzzle(p->pos, world_player_height(w), p->aim);
        p->fire_cooldown = tune.player_fire_cooldown;
        return true;
    }
    return false;
}

static void update_player(World *w, const Input *in, float dt)
{
    Player *p = &w->player;
    p->prev_pos = p->pos;
    if (!p->alive) return;
    if (p->invuln > 0.0f) p->invuln -= dt;
    if (p->fire_cooldown > 0.0f) p->fire_cooldown -= dt;

    /* The push from the keys or the stick. Diagonals aren't faster: a
     * (1, 1) push is scaled back to length 1. */
    Vec2 move = vec2(in->move_x, in->move_y);
    float len = vec2_length(move);
    if (len > 1.0f) {
        move = vec2_scale(move, 1.0f / len);
        len = 1.0f;
    }
    p->moving = len > 0.1f;
    if (p->moving) p->aim = vec2_scale(move, 1.0f / len);   /* the gun points the way he walks; standing still keeps it */

    /* Anywhere on the screen, but never under the HUD strip or off an edge. */
    const float speed = tune.player_speed * ship_def(w->ship)->speed;
    const float edge  = SDL_max(tune.player_edge_margin, world_player_height(w) * 0.5f);
    const Vec2 before = p->pos;
    p->pos.x = clampf(p->pos.x + move.x * speed * dt, edge, (float)GAME_WIDTH - edge);
    p->pos.y = clampf(p->pos.y + move.y * speed * dt, tune.hud_strip_height + edge, (float)GAME_HEIGHT - edge);
    p->stride += vec2_length(vec2_sub(p->pos, before)) * tune.player_stride;   /* legs swing by the distance really covered */

    if (try_fire(w, in)) {
        particles_sparks(&w->particles, stickman_muzzle(p->pos, world_player_height(w), p->aim), SHOT_SPARK, 4, 0.0f);
        emit(w, EVT_SHOT_FIRED, 0, p->pos.x);
    }
}

static void update_shots(World *w, float dt)
{
    const float speed = tune.shot_speed * ship_def(w->ship)->shot_speed;
    const float margin = tune.shot_length;   /* gone once its whole streak has left the screen */
    for (int i = 0; i < SHOT_MAX; i++) {
        Shot *s = &w->shots[i];
        if (!s->active) continue;
        s->prev_pos = s->pos;
        s->pos = vec2_add(s->pos, vec2_scale(s->dir, speed * dt));
        if (s->pos.x < -margin || s->pos.x > (float)GAME_WIDTH + margin || s->pos.y < -margin || s->pos.y > (float)GAME_HEIGHT + margin) {
            s->active = false;   /* nothing to hit yet, so leaving the screen is not a "miss" */
        }
    }
}

void world_update(World *w, const Input *in, float dt)
{
    events_clear(&w->events);
    w->time       += dt;
    w->phase_time += dt;
    w->trauma = SDL_max(0.0f, w->trauma - tune.trauma_decay * dt);
    particles_update(&w->particles, dt);

    switch (w->phase) {
    case PHASE_WAVE_INTRO:
        update_player(w, in, dt);   /* walk and fire while "GET READY" shows */
        update_shots(w, dt);
        if (w->phase_time >= tune.wave_intro_time) set_phase(w, PHASE_PLAYING);
        break;
    case PHASE_PLAYING:
    case PHASE_WAVE_CLEAR:
        update_player(w, in, dt);
        update_shots(w, dt);
        break;
    case PHASE_GAME_OVER:
        /* FIRE plays again (after a moment, so a held FIRE can't skip the
         * screen): the same setup with the next seed. */
        if (w->phase_time >= tune.game_over_input_delay && input_pressed(in, ACTION_FIRE)) {
            GameSetup again = w->setup;
            int hi = w->hi_score;
            float shake = w->shake_strength;
            if (w->mode != MODE_DAILY) again.seed = w->seed * 6364136223846793005ull + 1442695040888963407ull;
            world_start(w, &again);
            w->hi_score = hi;
            w->shake_strength = shake;
        }
        break;
    }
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
    return w->phase == PHASE_PLAYING ? 0.6f : 0.3f;   /* (it will follow the danger once there is some) */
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
    if (on) w->cheated = true;   /* switching it off again doesn't un-cheat the run */
}

void world_cheat_set_immortal(World *w, bool on)
{
    w->cheat_immortal = on;
    if (on) w->cheated = true;
}

void world_cheat_clear_wave(World *w)
{
    w->cheated = true;
}

void world_cheat_skip_wave(World *w)
{
    if (w->phase == PHASE_GAME_OVER) return;
    w->cheated = true;
    start_wave(w, w->wave + 1);
}
