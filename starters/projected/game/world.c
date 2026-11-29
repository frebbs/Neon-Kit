/* =============================================================================
 * game/world.c: the rules (see world.h)
 *
 * Every tick runs the same steps in the same order, so a seed and the
 * inputs always replay the same game:
 *   the player looks, walks and fires -> shots fly and hit drones, pillars
 *   or the ground -> the wave's drones arrive and close in -> a drone that
 *   touches the player costs a life -> the wave is cleared when none is left.
 * The rules never play a sound or draw: they EMIT events (core/events.h)
 * and spawn sparks; the engine's listeners and scene_draw.c do the rest.
 * The engine pieces used: physics/collide3d.h (pushing out of pillars,
 * sweeping shots), systems/run.h (score, combo, extra lives),
 * render3d/particle3d.h (sparks), render/shake.h.
 * ============================================================================= */

#include "game/world.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "render3d/math3d.h"

/* Effect colours: art direction, so they stay in code. */
static const Color DRONE_SPARK = { 1.0f, 0.3f, 0.85f, 1.0f };
static const Color WALL_SPARK  = { 0.3f, 0.9f, 1.0f, 1.0f };

/* Adds an event to this tick's queue, with the snapshot every event carries
 * (wave, lives, score...), so a listener never looks back into the World.
 * 'x' is for panning the sound: the middle of the screen in a 3D game. */
static void emit(World *w, EventType type, int value)
{
    const GameEvent e = {
        .type = type, .value = value, .x = (float)GAME_WIDTH * 0.5f,
        .wave = w->wave, .lives = w->lives, .score = w->score,
        .difficulty = (int)w->difficulty, .mode = (int)w->mode,
        .flawless = !w->wave_life_lost, .perfect = w->wave_misses == 0,
        .cheated = w->cheated || w->demo,
    };
    events_push(&w->events, &e);   /* copied into the queue: 'e' may go when this returns */
}

static void set_phase(World *w, WorldPhase phase)
{
    w->phase = phase;
    w->phase_time = 0.0f;
}

/* Points times the difficulty's multiplier; may earn extra lives (systems/run.h). */
static void add_score(World *w, int points)
{
    const int gained = run_points(points, difficulty_profile(w->difficulty)->score_multiplier);
    if (gained <= 0) return;
    w->score += gained;
    emit(w, EVT_SCORE_CHANGED, gained);
    for (int due = run_lives_due(w->score, &w->next_extra_life, tune.extra_life_every); due > 0; due--) {
        if (run_life_won(&w->lives, tune.lives_max)) emit(w, EVT_EXTRA_LIFE, 0);
    }
}

int world_wave_drones(int wave)
{
    const int count = tune.drone_count_base + (SDL_max(wave, 1) - 1) * tune.drone_count_per_wave;
    return SDL_clamp(count, 1, DRONE_MAX);
}

int world_drones_alive(const World *w)
{
    int n = 0;
    for (int i = 0; i < DRONE_MAX; i++) n += w->drones[i].active;   /* a bool counts as 0 or 1 */
    return n;
}

/* Which way a yaw and a pitch look (length 1; pitch positive looks down). */
static Vec3 look_dir(float yaw, float pitch)
{
    return vec3(SDL_sinf(yaw) * SDL_cosf(pitch), -SDL_sinf(pitch), SDL_cosf(yaw) * SDL_cosf(pitch));
}

/* The pillars, placed once a game. CLASSIC uses one fixed layout; the
 * other modes follow the game's seed. None stands near the start. */
static void place_pillars(World *w)
{
    Rng layout;   /* a local generator: placing pillars never shifts the rules' own numbers */
    rng_seed(&layout, w->mode == MODE_CLASSIC ? 1u : w->seed, 2u);
    const float edge = tune.arena_half - tune.pillar_half * 2.0f;
    w->pillar_count = 0;
    for (int tries = 0; tries < PILLAR_MAX * 8 && w->pillar_count < SDL_min(tune.pillar_count, PILLAR_MAX); tries++) {
        const float x = rng_float_range(&layout, -edge, edge), z = rng_float_range(&layout, -edge, edge);
        if (x * x + z * z < tune.pillar_clear * tune.pillar_clear) continue;
        const Vec3 half = vec3(tune.pillar_half, tune.pillar_height * 0.5f, tune.pillar_half);
        w->pillars[w->pillar_count++].box = aabb3_from_center(vec3(x, half.y, z), half);
    }
}

/* Pushes ball 's' out of every pillar it is sunk into: it slides along them. */
static Vec3 push_out_of_pillars(const World *w, Sphere3 s)
{
    for (int i = 0; i < w->pillar_count; i++) {
        Vec3 push;
        if (sphere3_resolve_aabb(s, w->pillars[i].box, &push)) s.center = vec3_add(s.center, push);
    }
    return s.center;
}

/* The player at the middle of the field, facing north, safe for 'invuln' seconds. */
static void spawn_player(World *w, float invuln)
{
    Player *p = &w->player;
    SDL_memset(p, 0, sizeof *p);   /* 'sizeof *p': the size of the Player it points at, not of the pointer */
    p->alive  = true;
    p->invuln = invuln;
}

static void start_wave(World *w, int wave)
{
    w->wave = wave;
    w->wave_life_lost = false;
    w->wave_misses = 0;
    /* CLASSIC plays the same waves every game: its randomness restarts from the wave's number. */
    if (w->mode == MODE_CLASSIC) rng_seed(&w->rng, 1000u + (Uint64)wave, 1u);
    w->drones_to_spawn = world_wave_drones(wave);
    w->spawn_timer = 0.0f;
    set_phase(w, PHASE_WAVE_INTRO);
    emit(w, EVT_WAVE_STARTED, 0);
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
    w->ship       = (s.ship >= 0 && s.ship < SHIP_COUNT) ? s.ship : SHIP_BALANCED;
    w->speed_percent = s.speed_percent > 0 ? s.speed_percent : 100;
    w->cheat_infinite_lives = s.infinite_lives;
    w->cheated    = s.infinite_lives || s.cheat_ship;
    w->lives      = difficulty_profile(w->difficulty)->lives;
    w->next_extra_life = tune.extra_life_every;
    w->shake_strength = 1.0f;
    run_combo_reset(&w->combo);
    rng_seed(&w->rng, s.seed, 1u);
    particles3_init(&w->fx, s.seed ^ 0x5EEDull);   /* effects have their own randomness */
    place_pillars(w);
    spawn_player(w, 0.0f);
    emit(w, EVT_GAME_STARTED, 0);
    start_wave(w, 1);
}

/* YOUR GAME: its enemies: how they arrive, move and are hit. */
/* One drone arrives at the edge of the field, from a random side. */
static void spawn_drone(World *w)
{
    for (int i = 0; i < DRONE_MAX; i++) {
        Drone *d = &w->drones[i];
        if (d->active) continue;
        const float a = rng_float_range(&w->rng, 0.0f, 2.0f * SDL_PI_F);
        /* A compound literal sets the WHOLE struct: nothing of the slot's last drone is left over. */
        *d = (Drone){
            .active = true,
            .pos    = vec3(SDL_cosf(a) * tune.arena_half, tune.drone_height, SDL_sinf(a) * tune.arena_half),
            .phase  = rng_float_range(&w->rng, 0.0f, 2.0f * SDL_PI_F),
            /* Later waves and harder levels close in faster (core/difficulty.h's curve). */
            .speed  = tune.drone_speed * (1.0f + tune.drone_speed_gain * wave_pressure(w->wave, w->difficulty))
                      * rng_float_range(&w->rng, 0.85f, 1.15f),
        };
        d->prev_pos = d->pos;
        return;
    }
}

static void update_drones(World *w, float dt)
{
    const Vec3 goal = w->player.pos;
    for (int i = 0; i < DRONE_MAX; i++) {
        Drone *d = &w->drones[i];
        if (!d->active) continue;
        d->prev_pos = d->pos;
        const Vec3 to = vec3(goal.x - d->pos.x, 0.0f, goal.z - d->pos.z);   /* across the ground only */
        const Vec3 step = vec3_scale(vec3_normalise(to, vec3(0.0f, 0.0f, 0.0f)), d->speed * dt);
        Vec3 next = vec3_add(d->pos, step);
        next.y = tune.drone_height + SDL_sinf(w->time * tune.drone_bob_speed + d->phase) * tune.drone_bob;
        d->pos = push_out_of_pillars(w, (Sphere3){ next, tune.drone_radius });
    }
}

static void destroy_drone(World *w, Drone *d)
{
    d->active = false;
    particles3_explosion(&w->fx, d->pos, DRONE_SPARK, tune.drone_radius, 24);
    shake_add(&w->shake, tune.trauma_drone, 1.0f);
}

static void shot_missed(World *w, Shot *s)
{
    s->active = false;
    w->wave_misses++;
    emit(w, EVT_SHOT_MISSED, 0);
}

/* A shot sweeps along its path for this tick (it never tunnels through a
 * thin thing): the nearest of the drones, the pillars and the ground it
 * would touch is what it hits. */
static void update_shot(World *w, Shot *s, float dt)
{
    s->prev_pos = s->pos;
    const Vec3 move = vec3_scale(s->vel, dt);
    const Sphere3 ball = { s->pos, tune.shot_radius };
    float nearest = 2.0f;   /* hit times run 0..1: 2 means "nothing" */
    int drone = -1;
    Hit3 hit;
    for (int i = 0; i < DRONE_MAX; i++) {
        const Drone *d = &w->drones[i];
        if (d->active && sweep3_sphere_sphere(ball, move, (Sphere3){ d->pos, tune.drone_radius }, &hit) && hit.t < nearest) {
            nearest = hit.t;
            drone = i;
        }
    }
    for (int i = 0; i < w->pillar_count; i++) {
        if (sweep3_sphere_aabb(ball, move, w->pillars[i].box, &hit) && hit.t < nearest) {
            nearest = hit.t;
            drone = -1;
        }
    }
    if (nearest <= 1.0f) s->pos = vec3_add(s->pos, vec3_scale(move, nearest));
    else s->pos = vec3_add(s->pos, move);
    s->life -= dt;
    if (drone >= 0) {
        Drone *d = &w->drones[drone];
        s->active = false;
        destroy_drone(w, d);
        if (run_combo_hit(&w->combo, tune.combo_window, tune.combo_max)) emit(w, EVT_COMBO_CHANGED, w->combo.level);
        emit(w, EVT_DRONE_SHOT, w->combo.level);
        add_score(w, tune.score_drone * w->combo.level);
    } else if (nearest <= 1.0f || s->pos.y < 0.0f) {
        particles3_explosion(&w->fx, s->pos, WALL_SPARK, tune.shot_radius * 2.0f, 6);
        shot_missed(w, s);
    } else if (s->life <= 0.0f) {
        shot_missed(w, s);
    }
}

static void update_shots(World *w, float dt)
{
    for (int i = 0; i < SHOT_MAX; i++) {
        if (w->shots[i].active) update_shot(w, &w->shots[i], dt);
    }
}

/* FIRE held: a shot leaves the eye along the view whenever one may. */
static void try_fire(World *w, const Input *in)
{
    Player *p = &w->player;
    if (!input_down(in, ACTION_FIRE) || p->fire_cooldown > 0.0f) return;
    for (int i = 0; i < SHOT_MAX; i++) {
        Shot *s = &w->shots[i];
        if (s->active) continue;
        const Vec3 eye = vec3_add(p->pos, vec3(0.0f, tune.eye_height, 0.0f));
        *s = (Shot){ .active = true, .pos = eye, .prev_pos = eye, .life = tune.shot_life,
                     .vel = vec3_scale(look_dir(p->yaw, p->pitch), tune.shot_speed) };
        p->fire_cooldown = tune.player_fire_cooldown;
        emit(w, EVT_SHOT_FIRED, 0);
        return;
    }
}

/* YOUR GAME: how the player moves. Here: mouse-look and walking on flat ground. */
static void update_player(World *w, const Input *in, float dt)
{
    Player *p = &w->player;
    p->prev_pos = p->pos;
    p->prev_yaw = p->yaw;
    p->prev_pitch = p->pitch;
    if (!p->alive) {
        p->dead_time += dt;
        return;
    }
    if (p->invuln > 0.0f) p->invuln -= dt;
    if (p->fire_cooldown > 0.0f) p->fire_cooldown -= dt;

    /* Looking: the mouse (window pixels this tick) and the LOOK axes (keys, right stick). */
    w->mouse_turned = in->mouse_dx != 0.0f || in->mouse_dy != 0.0f;
    p->yaw += in->mouse_dx * tune.mouse_turn + in->axis[AXIS_LOOK_X] * tune.look_rate * dt;
    p->yaw = angle_delta(0.0f, p->yaw);   /* kept in -pi..pi */
    p->pitch = clampf(p->pitch + in->mouse_dy * tune.mouse_turn + in->axis[AXIS_LOOK_Y] * tune.look_rate * dt,
                      -tune.pitch_limit, tune.pitch_limit);

    /* Walking: forward is where the view faces over the ground. MOVE_Y is
     * -1 for FORWARD; a diagonal is no faster than straight on. */
    const Vec3 forward = vec3(SDL_sinf(p->yaw), 0.0f, SDL_cosf(p->yaw));
    const Vec3 right   = vec3(SDL_cosf(p->yaw), 0.0f, -SDL_sinf(p->yaw));
    Vec3 move = vec3_add(vec3_scale(forward, -in->move_y), vec3_scale(right, in->move_x));
    if (vec3_length(move) > 1.0f) move = vec3_normalise(move, move);
    Vec3 at = vec3_add(p->pos, vec3_scale(move, tune.player_speed * ship_def(w->ship)->speed * dt));
    at = push_out_of_pillars(w, (Sphere3){ vec3(at.x, tune.player_radius, at.z), tune.player_radius });
    const float edge = tune.arena_half - tune.player_radius;
    p->pos = vec3(clampf(at.x, -edge, edge), 0.0f, clampf(at.z, -edge, edge));

    try_fire(w, in);
}

static void kill_player(World *w)
{
    Player *p = &w->player;
    p->alive = false;
    p->dead_time = 0.0f;
    w->wave_life_lost = true;
    if (run_combo_break(&w->combo)) emit(w, EVT_COMBO_CHANGED, 1);
    if (!w->cheat_infinite_lives) w->lives--;
    shake_add(&w->shake, tune.trauma_death, 1.0f);
    emit(w, EVT_PLAYER_HIT, 0);
}

/* A drone touching the player destroys both (unless the player is safe). */
static void check_player_hit(World *w)
{
    const Player *p = &w->player;
    if (!p->alive || p->invuln > 0.0f || w->cheat_immortal) return;
    const Sphere3 body = { vec3_add(p->pos, vec3(0.0f, tune.eye_height * 0.6f, 0.0f)), tune.player_radius };
    for (int i = 0; i < DRONE_MAX; i++) {
        Drone *d = &w->drones[i];
        if (!d->active || !sphere3_overlap_sphere(body, (Sphere3){ d->pos, tune.drone_radius })) continue;
        destroy_drone(w, d);
        kill_player(w);
        return;
    }
}

/* After a hit: the player again (safe for a moment), or game over on the last life. */
static void update_dead_player(World *w)
{
    if (w->player.alive || w->player.dead_time < tune.player_dead_time) return;
    if (w->lives <= 0) {
        set_phase(w, PHASE_GAME_OVER);
        emit(w, EVT_GAME_OVER, 0);
        return;
    }
    const float yaw = w->player.yaw;   /* the view keeps its direction */
    spawn_player(w, difficulty_profile(w->difficulty)->respawn_invuln);
    w->player.yaw = w->player.prev_yaw = yaw;
}

static void update_playing(World *w, const Input *in, float dt)
{
    w->spawn_timer -= dt;
    if (w->drones_to_spawn > 0 && w->spawn_timer <= 0.0f) {
        spawn_drone(w);
        w->drones_to_spawn--;
        w->spawn_timer = tune.drone_spawn_gap;
    }
    update_player(w, in, dt);
    update_shots(w, dt);
    update_drones(w, dt);
    check_player_hit(w);
    update_dead_player(w);
    if (w->phase != PHASE_PLAYING) return;   /* game over */
    if (w->player.alive && w->drones_to_spawn == 0 && world_drones_alive(w) == 0) {
        emit(w, EVT_WAVE_CLEARED, 0);
        add_score(w, tune.wave_clear_bonus * w->wave);
        set_phase(w, PHASE_WAVE_CLEAR);
    }
}

/* FIRE on GAME OVER (after a moment, so a held FIRE can't skip the screen):
 * the same setup again with the next seed (the Daily run keeps its seed). */
static void update_game_over(World *w, const Input *in)
{
    if (w->phase_time < tune.game_over_input_delay || !input_pressed(in, ACTION_FIRE)) return;
    GameSetup again = w->setup;
    const int hi = w->hi_score;
    const float shake = w->shake_strength;
    if (w->mode != MODE_DAILY) again.seed = w->seed * 6364136223846793005ull + 1442695040888963407ull;
    world_start(w, &again);
    w->hi_score = hi;
    w->shake_strength = shake;
}

void world_update(World *w, const Input *in, float dt)
{
    events_clear(&w->events);
    w->time       += dt;
    w->phase_time += dt;
    shake_decay(&w->shake, tune.trauma_decay, dt);
    if (run_combo_tick(&w->combo, dt)) emit(w, EVT_COMBO_CHANGED, 1);   /* too slow: back to 1 */
    particles3_update(&w->fx, dt, NULL, NULL);

    switch (w->phase) {
    case PHASE_WAVE_INTRO:
    case PHASE_WAVE_CLEAR:
        update_player(w, in, dt);   /* walk and shoot while waiting */
        update_shots(w, dt);
        if (w->phase == PHASE_WAVE_INTRO && w->phase_time >= tune.wave_intro_time) set_phase(w, PHASE_PLAYING);
        if (w->phase == PHASE_WAVE_CLEAR && w->phase_time >= tune.wave_clear_time) start_wave(w, w->wave + 1);
        break;
    case PHASE_PLAYING:
        update_playing(w, in, dt);
        break;
    case PHASE_GAME_OVER:
        update_game_over(w, in);
        break;
    }
}

/* ---- The view ------------------------------------------------------------ */

Vec3 world_eye(const World *w, float alpha)
{
    const Player *p = &w->player;
    return vec3_add(vec3_lerp(p->prev_pos, p->pos, alpha), vec3(0.0f, tune.eye_height, 0.0f));
}

/* True while the view follows the mouse directly (see World.look_dx). */
static bool mouse_drawn(const World *w)
{
    return w->mouse_turned || w->look_dx != 0.0f || w->look_dy != 0.0f;
}

float world_view_yaw(const World *w, float alpha)
{
    const Player *p = &w->player;
    if (mouse_drawn(w)) return p->yaw + w->look_dx * tune.mouse_turn;
    return p->prev_yaw + angle_delta(p->prev_yaw, p->yaw) * alpha;   /* the short way round */
}

float world_view_pitch(const World *w, float alpha)
{
    const Player *p = &w->player;
    if (mouse_drawn(w)) return clampf(p->pitch + w->look_dy * tune.mouse_turn, -tune.pitch_limit, tune.pitch_limit);
    return p->prev_pitch + (p->pitch - p->prev_pitch) * alpha;
}

void world_view(View3 *v, Vec3 eye, float yaw, float pitch)
{
    view3_init(v, eye, yaw, pitch, tune.view_fov, vec2((float)GAME_WIDTH, (float)GAME_HEIGHT),
               vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f), tune.view_near);
}

void world_frame_input(World *w, const Input *in)
{
    const bool looking = w->phase != PHASE_GAME_OVER && w->player.alive;
    w->look_dx = looking ? in->mouse_dx_pending : 0.0f;
    w->look_dy = looking ? in->mouse_dy_pending : 0.0f;
}

/* ---- The engine's other questions, and the dev cheats -------------------- */

bool world_hiscore_counts(const World *w)
{
    return !w->cheated && !w->demo && w->speed_percent >= 100;
}

void world_set_speed(World *w, int percent)
{
    w->speed_percent = run_speed_percent(w->speed_percent, percent);   /* once slowed, the run stays marked */
}

float world_music_intensity(const World *w)
{
    if (w->phase != PHASE_PLAYING) return 0.3f;
    return SDL_min(1.0f, 0.4f + 0.1f * (float)world_drones_alive(w));
}

void world_apply_autofire(const World *w, Input *in)
{
    if (w->phase == PHASE_GAME_OVER) return;   /* there FIRE means "play again": never pressed for the player */
    input_autofire(in, ACTION_FIRE, false);
}

void world_cheat_set_infinite_lives(World *w, bool on)
{
    run_cheat_switch(&w->cheat_infinite_lives, &w->cheated, on);   /* switching it off never un-cheats the run */
}

void world_cheat_set_immortal(World *w, bool on)
{
    run_cheat_switch(&w->cheat_immortal, &w->cheated, on);
}

void world_cheat_clear_wave(World *w)
{
    if (w->phase != PHASE_PLAYING) return;
    w->cheated = true;
    for (int i = 0; i < DRONE_MAX; i++) {
        if (w->drones[i].active) destroy_drone(w, &w->drones[i]);
    }
    w->drones_to_spawn = 0;   /* the next tick finds the field empty and ends the wave */
}

void world_cheat_skip_wave(World *w)
{
    if (w->phase == PHASE_GAME_OVER) return;
    w->cheated = true;
    for (int i = 0; i < DRONE_MAX; i++) w->drones[i].active = false;
    start_wave(w, w->wave + 1);
}
