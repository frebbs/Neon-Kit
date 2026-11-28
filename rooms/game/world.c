/* =============================================================================
 * game/world.c: the rules of the rooms game (see world.h)
 *
 * Every tick runs the same steps in the same order, so a seed and the
 * inputs always replay the same game:
 *   the hero walks (the walls stop him) and turns -> FIRE sends a shot the
 *   way he faces -> shots fly and hit crawlers or walls -> the crawlers
 *   come for him round the walls -> one touching him costs a life -> the
 *   room is cleared when none is left.
 * The rules never play a sound or draw: they EMIT events (core/events.h) and
 * spawn particles; the engine's listeners and world_draw.c do the rest.
 * ============================================================================= */

#include "game/world.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"

/* Effect colours (art direction: colours stay in code). */
static const Color SHOT_SPARK  = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color ENEMY_SPARK = { 1.0f, 0.3f, 0.85f, 1.0f };

/* The rooms, as text (physics/tilemap.h): '#' is a wall, '.' floor, 'P'
 * where the hero starts. Design, so they are here in code. An array of
 * arrays of strings: LAYOUTS[layout][row] is one row's text. */
static const char *const LAYOUTS[ROOM_LAYOUTS][ROOM_ROWS] = {
    {   /* 0: four pillars */
        "################################",
        "#..............................#",
        "#..............................#",
        "#.....##................##.....#",
        "#.....##................##.....#",
        "#..............................#",
        "#..............................#",
        "#..............................#",
        "#...............P..............#",
        "#..............................#",
        "#..............................#",
        "#..............................#",
        "#.....##................##.....#",
        "#.....##................##.....#",
        "#..............................#",
        "#..............................#",
        "################################",
    },
    {   /* 1: two long walls and a block */
        "################################",
        "#.........#....................#",
        "#.........#....................#",
        "#.........#....................#",
        "#.........#...#####............#",
        "#.........#....................#",
        "#.........#....................#",
        "#..............................#",
        "#...............P..............#",
        "#..............................#",
        "#....................#.........#",
        "#....................#.........#",
        "#............######..#.........#",
        "#....................#.........#",
        "#....................#.........#",
        "#....................#.........#",
        "################################",
    },
    {   /* 2: a ring with four gates */
        "################################",
        "#..............................#",
        "#..............................#",
        "#..............................#",
        "#.......######....######.......#",
        "#.......#..............#.......#",
        "#.......#..............#.......#",
        "#..............................#",
        "#...............P..............#",
        "#..............................#",
        "#.......#..............#.......#",
        "#.......#..............#.......#",
        "#.......######....######.......#",
        "#..............................#",
        "#..............................#",
        "#..............................#",
        "################################",
    },
};

/* Adds an event to this tick's queue, with the snapshot every event carries
 * (wave, lives, score...), so a listener never has to look back into the World. */
static void emit(World *w, EventType type, int value, float x)
{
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

static void add_trauma(World *w, float amount)
{
    w->trauma = SDL_min(1.0f, w->trauma + amount);
}

/* The combo: each crawler shot within tune.combo_window of the last raises
 * the multiplier by one (up to tune.combo_max); waiting too long, or losing
 * a life, drops it back to 1. */
static void combo_hit(World *w, float x)
{
    int before = SDL_max(w->combo, 1);
    w->combo = (w->combo_time > 0.0f) ? SDL_min(before + 1, tune.combo_max) : 1;
    w->combo_time = tune.combo_window;
    if (w->combo != before) emit(w, EVT_COMBO_CHANGED, w->combo, x);
}

static void combo_break(World *w)
{
    if (w->combo > 1) emit(w, EVT_COMBO_CHANGED, 1, w->player.pos.x);
    w->combo = 1;
    w->combo_time = 0.0f;
}

/* Points, times the difficulty's multiplier; may earn an extra life. */
static void add_score(World *w, int points, float x)
{
    int gained = (int)((float)points * difficulty_profile(w->difficulty)->score_multiplier + 0.5f);
    if (gained <= 0) return;
    w->score += gained;
    emit(w, EVT_SCORE_CHANGED, gained, x);
    while (tune.extra_life_every > 0 && w->score >= w->next_extra_life) {
        w->next_extra_life += tune.extra_life_every;
        if (w->lives < tune.lives_max) {
            w->lives++;
            emit(w, EVT_EXTRA_LIFE, 0, x);
        }
    }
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

int world_wave_enemies(int wave)
{
    int count = tune.enemy_count_base + (SDL_max(wave, 1) - 1) * tune.enemy_count_per_wave;
    return SDL_clamp(count, 1, SDL_min(tune.enemy_count_max, ENEMY_MAX));
}

int world_enemies_alive(const World *w)
{
    int n = 0;
    for (int i = 0; i < ENEMY_MAX; i++) n += w->enemies[i].active;
    return n;
}

int world_room_layout(int wave)
{
    return (SDL_max(wave, 1) - 1) % ROOM_LAYOUTS;   /* the three in turn */
}

/* Half the side of the square that stands for the hero against the walls. */
static float player_half(const World *w)
{
    return tune.player_size * ship_def(w->ship)->draw_scale * 0.5f;
}

bool world_spawn_enemy(World *w, Vec2 pos)
{
    for (int i = 0; i < ENEMY_MAX; i++) {
        Enemy *e = &w->enemies[i];
        if (e->active) continue;
        /* A compound literal assigns the WHOLE struct: nothing of the
         * crawler that used this slot before is left over. */
        *e = (Enemy){ .active = true, .pos = pos, .prev_pos = pos, .phase = rng_float_range(&w->rng, 0.0f, 2.0f * SDL_PI_F) };
        return true;
    }
    return false;
}

/* The hero on the room's start mark, facing right, invulnerable for 'invuln' seconds. */
static void spawn_player(World *w, float invuln)
{
    Player *p = &w->player;
    SDL_memset(p, 0, sizeof *p);   /* 'sizeof *p': the size of the Player it points at, not of the pointer */
    if (!tilemap_find(&w->room, 'P', &p->pos)) p->pos = vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f);
    p->prev_pos = p->pos;
    p->aim    = vec2(1.0f, 0.0f);
    p->alive  = true;
    p->invuln = invuln;
}

/* Opens room 'wave': its layout, the hero on his mark, and its crawlers on
 * floor cells well away from him. */
static void start_wave(World *w, int wave)
{
    w->wave = wave;
    w->wave_life_lost = false;
    w->wave_misses = 0;
    /* CLASSIC puts the crawlers in the same places every game: its
     * randomness restarts from the room's number. The other modes carry on
     * from the game's seed. */
    if (w->mode == MODE_CLASSIC) rng_seed(&w->rng, 1000u + (Uint64)wave, 1u);
    tilemap_from_text(&w->room, LAYOUTS[world_room_layout(wave)], ROOM_ROWS, tune.room_cell,
                      vec2(0.0f, (float)GAME_HEIGHT - (float)ROOM_ROWS * tune.room_cell));
    for (int i = 0; i < SHOT_MAX; i++) w->shots[i].active = false;
    for (int i = 0; i < ENEMY_MAX; i++) w->enemies[i].active = false;
    spawn_player(w, w->player.invuln);
    int placed = 0;
    const int wanted = world_wave_enemies(wave);
    for (int tries = 0; tries < 2000 && placed < wanted; tries++) {
        const Vec2 at = tilemap_cell_center(&w->room, rng_range(&w->rng, 1, ROOM_COLS - 1), rng_range(&w->rng, 1, ROOM_ROWS - 1));
        if (tilemap_box_blocked(&w->room, at, tune.enemy_size * 0.5f)) continue;
        if (vec2_length(vec2_sub(at, w->player.pos)) < tune.enemy_start_distance) continue;
        placed += world_spawn_enemy(w, at);
    }
    set_phase(w, PHASE_WAVE_INTRO);
    emit(w, EVT_WAVE_STARTED, 0, (float)GAME_WIDTH * 0.5f);
}

void world_start(World *w, const GameSetup *setup)
{
    /* Copy the setup FIRST: 'setup' may point at w->setup itself ("play
     * again"), which the memset below would wipe. */
    GameSetup s = *setup;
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
    rng_seed(&w->rng, s.seed, 1u);
    particles_init(&w->particles, s.seed ^ 0x5EEDull);   /* effects have their own randomness (render/particle.h) */
    emit(w, EVT_GAME_STARTED, 0, (float)GAME_WIDTH * 0.5f);
    start_wave(w, 1);
}

/* FIRE held: a shot leaves the way the hero faces whenever one is allowed to. */
static bool try_fire(World *w, const Input *in)
{
    Player *p = &w->player;
    if (!input_down(in, ACTION_FIRE) || p->fire_cooldown > 0.0f) return false;
    if (world_shots_active(w) >= world_shot_limit(w)) return false;
    for (int i = 0; i < SHOT_MAX; i++) {
        Shot *s = &w->shots[i];
        if (s->active) continue;
        *s = (Shot){ .active = true, .dir = p->aim };
        s->pos = s->prev_pos = hero_muzzle(p->pos, player_half(w) * 2.0f, p->aim);
        p->fire_cooldown = tune.player_fire_cooldown;
        return true;
    }
    return false;
}

static void update_player(World *w, const Input *in, float dt)
{
    Player *p = &w->player;
    p->prev_pos = p->pos;
    if (!p->alive) {
        p->dead_time += dt;
        return;
    }
    if (p->invuln > 0.0f) p->invuln -= dt;
    if (p->fire_cooldown > 0.0f) p->fire_cooldown -= dt;

    /* The push from the keys or the stick. Diagonals aren't faster: a
     * (1, 1) push is scaled back to length 1. He faces the way he pushes;
     * with nothing pushed he keeps facing where he did. */
    Vec2 push = vec2(in->move_x, in->move_y);
    float len = vec2_length(push);
    if (len > 1.0f) {
        push = vec2_scale(push, 1.0f / len);
        len = 1.0f;
    }
    if (len > 0.1f) p->aim = vec2_scale(push, 1.0f / len);
    const float speed = tune.player_speed * ship_def(w->ship)->speed;
    p->pos = tilemap_move(&w->room, p->pos, player_half(w), vec2_scale(push, speed * dt));   /* the walls stop him; he slides along them */

    if (try_fire(w, in)) {
        particles_sparks(&w->particles, hero_muzzle(p->pos, player_half(w) * 2.0f, p->aim), SHOT_SPARK, 4, 0.0f);
        emit(w, EVT_SHOT_FIRED, 0, p->pos.x);
    }
}

/* The index of a crawler the path a-b passes through, or -1. */
static int enemy_on_path(const World *w, Vec2 a, Vec2 b)
{
    for (int i = 0; i < ENEMY_MAX; i++) {
        if (w->enemies[i].active && segment_point_distance(a, b, w->enemies[i].pos) <= tune.enemy_hit_radius) return i;
    }
    return -1;
}

static void destroy_enemy(World *w, Enemy *e, bool by_shot)
{
    e->active = false;
    particles_explosion(&w->particles, e->pos, ENEMY_SPARK);
    add_trauma(w, tune.trauma_enemy);
    if (!by_shot) return;
    combo_hit(w, e->pos.x);
    emit(w, EVT_ENEMY_SHOT, w->combo, e->pos.x);
    add_score(w, tune.score_enemy * w->combo, e->pos.x);
}

static void update_shots(World *w, float dt)
{
    const float speed = tune.shot_speed * ship_def(w->ship)->shot_speed;
    for (int i = 0; i < SHOT_MAX; i++) {
        Shot *s = &w->shots[i];
        if (!s->active) continue;
        s->prev_pos = s->pos;
        s->pos = vec2_add(s->pos, vec2_scale(s->dir, speed * dt));
        int hit = enemy_on_path(w, s->prev_pos, s->pos);
        if (hit >= 0) {
            s->active = false;
            destroy_enemy(w, &w->enemies[hit], true);
        } else if (tilemap_path_blocked(&w->room, s->prev_pos, s->pos)) {   /* a wall: it stops there, a miss */
            s->active = false;
            particles_sparks(&w->particles, s->prev_pos, SHOT_SPARK, 3, 0.0f);
            w->wave_misses++;
            emit(w, EVT_SHOT_MISSED, 0, s->pos.x);
        }
    }
}

static void kill_player(World *w)
{
    Player *p = &w->player;
    p->alive = false;
    p->dead_time = 0.0f;
    w->wave_life_lost = true;
    combo_break(w);
    if (!w->cheat_infinite_lives) w->lives--;
    particles_player_explosion(&w->particles, p->pos);
    add_trauma(w, tune.trauma_death);
    emit(w, EVT_PLAYER_HIT, 0, p->pos.x);
}

/* A crawler goes straight for the hero. When a wall stops it, it wanders
 * off in another direction for a moment, which gets it round corners. */
static void update_enemy(World *w, Enemy *e, float dt)
{
    const float speed = tune.enemy_speed * (1.0f + tune.enemy_speed_gain * wave_pressure(w->wave, w->difficulty));
    e->prev_pos = e->pos;
    Vec2 way = e->wander;
    if (e->wander_time > 0.0f) {
        e->wander_time -= dt;
    } else {
        const Vec2 to = vec2_sub(w->player.pos, e->pos);
        const float dist = vec2_length(to);
        way = dist > 1.0f ? vec2_scale(to, 1.0f / dist) : vec2(0.0f, 0.0f);
    }
    e->pos = tilemap_move(&w->room, e->pos, tune.enemy_size * 0.5f, vec2_scale(way, speed * dt));
    /* Covered less than half the ground it meant to: a wall. Pick a new way. */
    if (vec2_length(vec2_sub(e->pos, e->prev_pos)) < speed * dt * 0.5f) {
        const float a = rng_float_range(&w->rng, 0.0f, 2.0f * SDL_PI_F);
        e->wander = vec2(SDL_cosf(a), SDL_sinf(a));
        e->wander_time = tune.enemy_wander_time;
    }
}

static void update_enemies(World *w, float dt)
{
    const Player *p = &w->player;
    const float reach = tune.player_hit_radius * ship_def(w->ship)->hit_radius;
    for (int i = 0; i < ENEMY_MAX; i++) {
        Enemy *e = &w->enemies[i];
        if (!e->active) continue;
        update_enemy(w, e, dt);
        if (p->alive && p->invuln <= 0.0f && !w->cheat_immortal && vec2_length(vec2_sub(e->pos, p->pos)) <= reach) {
            destroy_enemy(w, e, false);
            kill_player(w);
        }
    }
}

/* After the explosion: the hero back on his mark, or game over on the last life. */
static void update_dead_player(World *w)
{
    if (w->player.alive || w->player.dead_time < tune.player_dead_time) return;
    if (w->lives <= 0) {
        set_phase(w, PHASE_GAME_OVER);
        emit(w, EVT_GAME_OVER, 0, (float)GAME_WIDTH * 0.5f);
        return;
    }
    spawn_player(w, difficulty_profile(w->difficulty)->respawn_invuln);
}

static void update_playing(World *w, const Input *in, float dt)
{
    update_player(w, in, dt);
    update_shots(w, dt);
    update_enemies(w, dt);
    update_dead_player(w);
    if (w->phase != PHASE_PLAYING) return;   /* game over */

    if (w->player.alive && world_enemies_alive(w) == 0) {
        emit(w, EVT_WAVE_CLEARED, 0, (float)GAME_WIDTH * 0.5f);
        add_score(w, tune.wave_clear_bonus * w->wave, (float)GAME_WIDTH * 0.5f);
        set_phase(w, PHASE_WAVE_CLEAR);
    }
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
    particles_update(&w->particles, dt);

    switch (w->phase) {
    case PHASE_WAVE_INTRO:
        update_player(w, in, dt);   /* walk and fire while "GET READY" shows; the crawlers wait */
        update_shots(w, dt);
        if (w->phase_time >= tune.wave_intro_time) set_phase(w, PHASE_PLAYING);
        break;
    case PHASE_PLAYING:
        update_playing(w, in, dt);
        break;
    case PHASE_WAVE_CLEAR:
        update_player(w, in, dt);
        update_shots(w, dt);
        if (w->phase_time >= tune.wave_clear_time) start_wave(w, w->wave + 1);
        break;
    case PHASE_GAME_OVER:
        /* FIRE plays again (after a moment, so a held FIRE can't skip the
         * screen): the same setup with the next seed. */
        if (w->phase_time >= tune.game_over_input_delay && input_pressed(in, ACTION_FIRE)) {
            GameSetup again = w->setup;
            int hi = w->hi_score;
            float shake = w->shake_strength;
            /* (The Daily run is the SAME run all day: its seed stays.) */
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
    /* Calm between rooms; full on the last life; in between, rising with the room. */
    if (w->phase != PHASE_PLAYING) return 0.3f;
    if (w->lives <= 1) return 1.0f;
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
    if (on) w->cheated = true;   /* switching it off again doesn't un-cheat the run */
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
    for (int i = 0; i < ENEMY_MAX; i++) {
        if (w->enemies[i].active) destroy_enemy(w, &w->enemies[i], false);
    }
}

void world_cheat_skip_wave(World *w)
{
    if (w->phase == PHASE_GAME_OVER) return;
    w->cheated = true;
    start_wave(w, w->wave + 1);
}
