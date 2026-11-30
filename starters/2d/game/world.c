/* =============================================================================
 * game/world.c: the rules of this game (see world.h)
 *
 * Every tick runs the same steps in the same order, so a seed and the
 * inputs always replay the same game:
 *   the player aims, moves and fires -> shots fly, stop at walls, hit
 *   enemies -> the wave's enemies come in at the gates and walk at the
 *   player -> one touching him costs a life -> the camera follows -> the
 *   wave is cleared when no enemy is left.
 * The rules never play a sound or draw: they EMIT events (core/events.h) and
 * spawn particles; the engine's listeners (game/sounds.def, stats.def,
 * data/achievements.txt) and world_draw.c do the rest.
 * ============================================================================= */

#include "game/world.h"

#include <SDL3/SDL.h>
#include "core/config.h"   /* GAME_WIDTH, GAME_HEIGHT, GAME_TICK_DT */
#include "core/tuning.h"   /* tune.*: the numbers in data/tuning.cfg */

/* Effect colours (art direction: colours stay in code). */
static const Color ENEMY_SPARK = { 1.0f, 0.3f, 0.6f, 1.0f };
static const Color SHOT_SPARK  = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color WALL_SPARK  = { 0.5f, 0.6f, 1.0f, 1.0f };

/* YOUR GAME: your room. One string per row, all the same length
 * (physics/tilemap.h): '#' a wall, anything else floor; 'P' is where the
 * player starts and each 'E' a gate enemies come in by. 'static const
 * char *const': an array of pointers to string literals, none of which
 * may change; the compiler counts the rows (ROOM_ROWS below). */
static const char *const ROOM[] = {
    "####################################",
    "#E...............EE...............E#",
    "#..................................#",
    "#..................................#",
    "#.....###..................###.....#",
    "#.....###..................###.....#",
    "#..................................#",
    "#..................................#",
    "#...........####....####...........#",
    "#...........#..........#...........#",
    "#E.................P..............E#",
    "#E................................E#",
    "#...........#..........#...........#",
    "#...........####....####...........#",
    "#..................................#",
    "#..................................#",
    "#.....###..................###.....#",
    "#.....###..................###.....#",
    "#..................................#",
    "#..................................#",
    "#E...............EE...............E#",
    "####################################",
};
enum { ROOM_ROWS = (int)(sizeof ROOM / sizeof ROOM[0]) };   /* bytes of the array / bytes of one pointer */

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

/* Points, times the difficulty's multiplier; may earn extra lives
 * (systems/run.h: one event for each life won, after the score's). */
static void add_score(World *w, int points, float x)
{
    const int gained = run_points(points, difficulty_profile(w->difficulty)->score_multiplier);
    if (gained <= 0) return;
    w->score += gained;
    emit(w, EVT_SCORE_CHANGED, gained, x);
    for (int due = run_lives_due(w->score, &w->next_extra_life, tune.extra_life_every); due > 0; due--) {
        if (run_life_won(&w->lives, tune.lives_max)) emit(w, EVT_EXTRA_LIFE, 0, x);
    }
}

int world_wave_enemies(int wave)
{
    const int count = tune.enemy_count_base + (SDL_max(wave, 1) - 1) * tune.enemy_count_per_wave;
    return SDL_clamp(count, 1, SDL_min(tune.enemy_count_max, ENEMY_MAX));
}

int world_enemies_alive(const World *w)
{
    int n = 0;
    for (int i = 0; i < ENEMY_MAX; i++) n += w->enemies[i].active;   /* a bool counts as 0 or 1 */
    return n;
}

/* The room's size in world units (its top-left corner is at (0, 0)). */
static Vec2 room_size(const World *w)
{
    return vec2((float)w->room.cols * w->room.cell, (float)w->room.rows * w->room.cell);
}

/* The room from its text, and the gates from its 'E' cells. */
static void build_room(World *w)
{
    tilemap_from_text(&w->room, ROOM, ROOM_ROWS, tune.room_cell, vec2(0.0f, 0.0f));
    w->gate_count = 0;
    for (int row = 0; row < w->room.rows; row++) {
        for (int col = 0; col < w->room.cols && w->gate_count < GATE_MAX; col++) {
            if (tilemap_get(&w->room, col, row) == 'E') w->gates[w->gate_count++] = tilemap_cell_center(&w->room, col, row);
        }
    }
}

/* The player at the 'P' cell, invulnerable for 'invuln' seconds. */
static void spawn_player(World *w, float invuln)
{
    Player *p = &w->player;
    SDL_memset(p, 0, sizeof *p);   /* 'sizeof *p': the size of the Player it points at, not of the pointer */
    if (!tilemap_find(&w->room, 'P', &p->pos)) p->pos = vec2_scale(room_size(w), 0.5f);
    p->prev_pos = p->pos;
    p->aim = vec2(1.0f, 0.0f);
    p->mouse_idle = tune.mouse_aim_hold;   /* the mouse aims only once it has been used */
    p->alive = true;
    p->invuln = invuln;
}

static void start_wave(World *w, int wave)
{
    w->wave = wave;
    w->wave_life_lost = false;
    w->wave_misses = 0;
    /* CLASSIC plays the same waves every game: its randomness restarts from
     * the wave's number. The other modes carry on from the game's seed. */
    if (w->mode == MODE_CLASSIC) rng_seed(&w->rng, 1000u + (Uint64)wave, 1u);
    w->enemies_to_spawn = world_wave_enemies(wave);
    w->spawn_timer = 0.0f;
    set_phase(w, PHASE_WAVE_INTRO);
    emit(w, EVT_WAVE_STARTED, 0, w->player.pos.x);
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
    w->shake_strength  = 1.0f;
    run_combo_reset(&w->combo);
    rng_seed(&w->rng, s.seed, 1u);
    particles_init(&w->particles, s.seed ^ 0x5EEDull);   /* effects have their own randomness (render/particle.h) */
    shots2d_clear(&w->shots);
    build_room(w);
    spawn_player(w, 0.0f);
    camera_init(&w->camera, w->player.pos);
    camera_clamp(&w->camera, vec2(0.0f, 0.0f), room_size(w));
    w->camera.prev_pos = w->camera.pos;   /* no slide on the first frame */
    emit(w, EVT_GAME_STARTED, 0, w->player.pos.x);
    start_wave(w, 1);
}

/* YOUR GAME: how an enemy arrives. One comes in at a gate the rng picks,
 * the next gate along if that one is too near the player. */
static void spawn_enemy(World *w)
{
    if (w->gate_count == 0) return;   /* a room with no gates brings no one */
    for (int i = 0; i < ENEMY_MAX; i++) {
        Enemy *e = &w->enemies[i];
        if (e->active) continue;
        int gate = rng_range(&w->rng, 0, w->gate_count);
        for (int tries = 0; tries < w->gate_count; tries++) {
            if (vec2_length(vec2_sub(w->gates[gate], w->player.pos)) >= tune.gate_safe_distance) break;
            gate = (gate + 1) % w->gate_count;
        }
        /* A compound literal assigns the WHOLE struct, so nothing of the
         * enemy that used this slot before is left over. Later waves and
         * harder levels walk faster (core/difficulty.h's wave curve). */
        *e = (Enemy){
            .active = true, .pos = w->gates[gate], .prev_pos = w->gates[gate], .hp = tune.enemy_hp,
            .speed  = tune.enemy_speed * (1.0f + tune.enemy_speed_gain * wave_pressure(w->wave, w->difficulty))
                      * rng_float_range(&w->rng, 0.8f, 1.2f),
        };
        return;
    }
}

/* Two enemies closer than one enemy's size push each other apart, half the
 * overlap each (tilemap_move: never into a wall), so a crowd spreads into a
 * swarm instead of one pile. Every pair once, in slot order: deterministic. */
static void separate_enemies(World *w)
{
    const float size = tune.enemy_size, r = size * 0.5f;
    for (int i = 0; i < ENEMY_MAX; i++) {
        Enemy *a = &w->enemies[i];
        if (!a->active) continue;
        for (int j = i + 1; j < ENEMY_MAX; j++) {
            Enemy *b = &w->enemies[j];
            if (!b->active) continue;
            const Vec2 d = vec2_sub(b->pos, a->pos);
            const float dist = vec2_length(d);
            if (dist >= size) continue;
            /* Two on the same spot: apart along x, the lower slot to the left. */
            const Vec2 n = dist > 0.001f ? vec2_scale(d, 1.0f / dist) : vec2(1.0f, 0.0f);
            const Vec2 push = vec2_scale(n, (size - dist) * 0.5f);
            a->pos = tilemap_move(&w->room, a->pos, r, vec2_scale(push, -1.0f));
            b->pos = tilemap_move(&w->room, b->pos, r, push);
        }
    }
}

/* YOUR GAME: how an enemy moves. Along the flow field (physics/flow.h:
 * the way to the player round the walls), or straight at him once in his
 * cell; tilemap_move slides it along a wall it brushes. */
static void update_enemies(World *w, float dt)
{
    int col = 0, row = 0;   /* the field is built again only when the player changes cell */
    if (tilemap_cell_at(&w->room, w->player.pos, &col, &row) && (!w->flow.valid || col != w->flow.target_col || row != w->flow.target_row)) {
        flow_build(&w->flow, &w->room, w->player.pos);
    }
    for (int i = 0; i < ENEMY_MAX; i++) {
        Enemy *e = &w->enemies[i];
        if (!e->active) continue;
        e->prev_pos = e->pos;
        if (e->flash > 0.0f) e->flash -= dt;
        if (!w->player.alive) continue;
        Vec2 dir = flow_direction(&w->flow, &w->room, e->pos);
        if (dir.x == 0.0f && dir.y == 0.0f) {   /* in his cell (or no way): straight at him */
            const Vec2 to = vec2_sub(w->player.pos, e->pos);
            const float far = vec2_length(to);
            if (far < 1.0f) continue;
            dir = vec2_scale(to, 1.0f / far);
        }
        e->pos = tilemap_move(&w->room, e->pos, tune.enemy_size * 0.5f, vec2_scale(dir, e->speed * dt));
    }
    separate_enemies(w);
}

/* A shot struck enemy 'e': a hit point less, and at none it is destroyed. */
static void hit_enemy(World *w, Enemy *e)
{
    e->flash = tune.enemy_flash_time;
    if (--e->hp > 0) {
        particles_sparks(&w->particles, e->pos, ENEMY_SPARK, 4, 0.0f);
        return;
    }
    e->active = false;
    particles_explosion(&w->particles, e->pos, ENEMY_SPARK);
    shake_add(&w->shake, tune.trauma_kill, 1.0f);
    if (run_combo_hit(&w->combo, tune.combo_window, tune.combo_max)) emit(w, EVT_COMBO_CHANGED, w->combo.level, e->pos.x);
    emit(w, EVT_ENEMY_DOWN, w->combo.level, e->pos.x);
    add_score(w, tune.score_enemy * w->combo.level, e->pos.x);
}

/* The first enemy the path a-b passes through, or NULL. */
static Enemy *enemy_on_path(World *w, Vec2 a, Vec2 b)
{
    const float reach = tune.enemy_size * 0.5f;
    for (int i = 0; i < ENEMY_MAX; i++) {
        Enemy *e = &w->enemies[i];
        if (e->active && segment_point_distance(a, b, e->pos) <= reach) return e;
    }
    return NULL;
}

/* Shots fly (shots2d_update), then each one's path of this tick is checked:
 * an enemy on it is hit; a wall on it stops the shot, a miss. */
static void update_shots(World *w, float dt)
{
    shots2d_update(&w->shots, dt, room_size(w), 0.0f);
    for (int i = 0; i < SHOTS2D_MAX; i++) {
        Shot2D *s = &w->shots.items[i];
        if (!s->alive) continue;
        Enemy *e = enemy_on_path(w, s->prev_pos, s->pos);
        if (e != NULL) {
            s->alive = false;
            hit_enemy(w, e);
        } else if (tilemap_path_blocked(&w->room, s->prev_pos, s->pos)) {
            s->alive = false;
            w->wave_misses++;
            particles_sparks(&w->particles, s->prev_pos, WALL_SPARK, 3, 0.0f);
            emit(w, EVT_SHOT_MISSED, 0, s->pos.x);
        }
    }
}

/* The way the gun points: at the mouse while it is in use (moved, or a
 * button held), else the way he walks (keys or a stick), else where it
 * pointed before. */
static void update_aim(World *w, const Input *in, Vec2 move)
{
    Player *p = &w->player;
    const bool used = in->mouse_moved || in->mouse_down[INPUT_MOUSE_LEFT];
    p->mouse_idle = used ? 0.0f : p->mouse_idle + GAME_TICK_DT;
    p->mouse_aim = in->mouse_seen && p->mouse_idle < tune.mouse_aim_hold;
    if (in->mouse_seen) p->cursor = camera_to_world(&w->camera, vec2(in->mouse_x, in->mouse_y));
    const Vec2 to = p->mouse_aim ? vec2_sub(p->cursor, p->pos) : move;
    const float len = vec2_length(to);
    if (len > 1.0f || (!p->mouse_aim && len > 0.1f)) p->aim = vec2_scale(to, 1.0f / len);
}

/* FIRE held (a key, a pad button or the left mouse button: game/actions.def,
 * rebindable on the controls screen): a shot leaves whenever one may. */
static void try_fire(World *w, const Input *in)
{
    Player *p = &w->player;
    if (!input_down(in, ACTION_FIRE) || p->fire_cooldown > 0.0f || shots2d_count(&w->shots) >= tune.player_shots) return;
    const Vec2 muzzle = player_muzzle(p->pos, p->aim);
    if (tilemap_solid_at(&w->room, muzzle)) return;   /* the gun is in a wall */
    if (shots2d_spawn(&w->shots, muzzle, vec2_scale(p->aim, tune.shot_speed)) == NULL) return;
    p->fire_cooldown = tune.player_fire_cooldown;
    particles_muzzle_flash(&w->particles, muzzle, SHOT_SPARK);
    emit(w, EVT_SHOT_FIRED, 0, p->pos.x);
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
    /* Diagonals aren't faster: a (1, 1) push is scaled back to length 1. */
    Vec2 move = vec2(in->move_x, in->move_y);
    const float len = vec2_length(move);
    if (len > 1.0f) move = vec2_scale(move, 1.0f / len);
    p->pos = tilemap_move(&w->room, p->pos, tune.player_size * 0.5f, vec2_scale(move, tune.player_speed * dt));
    update_aim(w, in, move);
    try_fire(w, in);
}

static void kill_player(World *w)
{
    Player *p = &w->player;
    p->alive = false;
    p->dead_time = 0.0f;
    w->wave_life_lost = true;
    if (run_combo_break(&w->combo)) emit(w, EVT_COMBO_CHANGED, 1, p->pos.x);
    if (!w->cheat_infinite_lives) w->lives--;
    particles_player_explosion(&w->particles, p->pos);
    shake_add(&w->shake, tune.trauma_death, 1.0f);
    emit(w, EVT_PLAYER_HIT, 0, p->pos.x);
}

/* An enemy touching the player costs a life (unless he is invulnerable);
 * the enemies near him are cleared away, so he comes back to some room. */
static void check_player_hit(World *w)
{
    const Player *p = &w->player;
    if (!p->alive || p->invuln > 0.0f || w->cheat_immortal) return;
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *e = &w->enemies[i];
        if (!e->active || vec2_length(vec2_sub(e->pos, p->pos)) > tune.player_hit_radius) continue;
        kill_player(w);
        for (int j = 0; j < ENEMY_MAX; j++) {
            Enemy *near = &w->enemies[j];
            if (near->active && vec2_length(vec2_sub(near->pos, p->pos)) < tune.gate_safe_distance) {
                near->active = false;
                w->enemies_to_spawn++;   /* it comes back later, at a gate */
                particles_explosion(&w->particles, near->pos, ENEMY_SPARK);
            }
        }
        return;
    }
}

/* After the explosion: the player again, or game over on the last life. */
static void update_dead_player(World *w)
{
    if (w->player.alive || w->player.dead_time < tune.player_dead_time) return;
    if (w->lives <= 0) {
        set_phase(w, PHASE_GAME_OVER);
        emit(w, EVT_GAME_OVER, 0, w->player.pos.x);
        return;
    }
    const Vec2 aim = w->player.aim;
    spawn_player(w, difficulty_profile(w->difficulty)->respawn_invuln);
    w->player.aim = aim;
}

static void update_playing(World *w, const Input *in, float dt)
{
    w->spawn_timer -= dt;
    if (w->enemies_to_spawn > 0 && w->spawn_timer <= 0.0f && world_enemies_alive(w) < ENEMY_MAX) {
        spawn_enemy(w);
        w->enemies_to_spawn--;
        w->spawn_timer = tune.enemy_spawn_gap;
    }
    update_player(w, in, dt);
    update_shots(w, dt);
    update_enemies(w, dt);
    check_player_hit(w);
    update_dead_player(w);
    if (w->phase != PHASE_PLAYING) return;   /* game over */
    if (w->player.alive && w->enemies_to_spawn == 0 && world_enemies_alive(w) == 0) {
        emit(w, EVT_WAVE_CLEARED, 0, w->player.pos.x);
        add_score(w, tune.wave_clear_bonus * w->wave, w->player.pos.x);
        set_phase(w, PHASE_WAVE_CLEAR);
    }
}

/* GAME OVER: FIRE plays again (after a moment, so a held FIRE can't skip
 * the screen), the same setup with the next seed. */
static void update_game_over(World *w, const Input *in)
{
    if (w->phase_time < tune.game_over_input_delay || !input_pressed(in, ACTION_FIRE)) return;
    GameSetup again = w->setup;
    const int hi = w->hi_score;
    const float shake = w->shake_strength;
    /* (The Daily run is the SAME run all day: its seed stays.) */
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
    if (run_combo_tick(&w->combo, dt)) emit(w, EVT_COMBO_CHANGED, 1, w->player.pos.x);   /* too slow: back to 1 */
    particles_update(&w->particles, dt);

    switch (w->phase) {
    case PHASE_WAVE_INTRO:
    case PHASE_WAVE_CLEAR:
        update_player(w, in, dt);   /* move and fire while waiting */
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
    /* The camera eases after the player and never shows outside the room. */
    w->camera.prev_pos = w->camera.pos;
    camera_follow(&w->camera, w->player.pos, tune.camera_rate, dt);
    camera_clamp(&w->camera, vec2(0.0f, 0.0f), room_size(w));
}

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
    /* Calm between waves; full on the last life; in between, rising with the wave. */
    if (w->phase != PHASE_PLAYING) return 0.3f;
    if (w->lives <= 1) return 1.0f;
    return SDL_min(1.0f, 0.5f + 0.5f * wave_pressure(w->wave, w->difficulty));
}

void world_apply_autofire(const World *w, Input *in)
{
    if (w->phase == PHASE_GAME_OVER) return;   /* there FIRE means "play again": never pressed for you */
    input_autofire(in, ACTION_FIRE, false);
}

/* ---- Dev cheats ----------------------------------------------------------- */

void world_cheat_set_infinite_lives(World *w, bool on)
{
    run_cheat_switch(&w->cheat_infinite_lives, &w->cheated, on);   /* switching it off doesn't un-cheat the run */
}

void world_cheat_set_immortal(World *w, bool on)
{
    run_cheat_switch(&w->cheat_immortal, &w->cheated, on);
}

void world_cheat_clear_wave(World *w)
{
    if (w->phase != PHASE_PLAYING) return;
    w->cheated = true;
    for (int i = 0; i < ENEMY_MAX; i++) w->enemies[i].active = false;
    w->enemies_to_spawn = 0;   /* the next tick finds the room empty and ends the wave */
}

void world_cheat_skip_wave(World *w)
{
    if (w->phase == PHASE_GAME_OVER) return;
    w->cheated = true;
    for (int i = 0; i < ENEMY_MAX; i++) w->enemies[i].active = false;
    start_wave(w, w->wave + 1);
}
