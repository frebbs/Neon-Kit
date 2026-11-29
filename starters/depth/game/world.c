/* =============================================================================
 * game/world.c: the rules (see world.h)
 *
 * Every tick runs the same steps in the same order, so a seed and the inputs
 * always replay the same game:
 *   the player looks, moves (pmove3_tick) and fires -> the pickups are
 *   collected (pickups3_collect) -> the door opens for whoever may pass
 *   (doors3_tick) -> the walkers think and walk, and their blows land
 *   (walkers3_tick) -> the barrels' fuses burn and blasts go off
 *   (hazards3_tick) -> the exit, a death, the game over.
 * The engine's systems keep their own pools and hand back each tick's
 * events; this file reads them and does the game's part: the score, the
 * player's health, the HUD's message, and the game's events (game/events.def)
 * for the sounds, stats and achievements.
 * ============================================================================= */
#include "game/world.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "physics/collide3d.h"   /* Ray3, Aabb3, ray3_aabb: the gun's line against a walker */
#include "systems/events3d.h"     /* the systems' events through a table (below) */

/* ---- Events, traces and the systems' callbacks -------------------------------------- */

/* Adds an event to this tick's queue, with the snapshot every event carries. */
static void emit(World *w, EventType type, int value, Vec3 at)
{
    const GameEvent e = {
        .type = type, .value = value, .x = at.x,
        .wave = w->wave, .lives = w->lives, .score = w->score,
        .difficulty = (int)w->difficulty, .mode = (int)w->mode,
        .flawless = !w->life_lost, .cheated = w->cheated || w->demo,
    };
    events_push(&w->events, &e);
}

/* Sweeps a box through everything solid: the brushes, the door, the barrels. */
static void world_trace(const World *w, Vec3 start, Vec3 end, Vec3 half, Trace3 *t)
{
    brush3_trace_begin(t);
    level_trace_brushes(&w->level, start, end, half, t);
    doors3_trace(&w->doors, t, HIT_DOORS, start, end, half);
    hazards3_trace_box(&w->hazards, t, HIT_BARRELS, start, end, half);
    brush3_trace_finish(t, start, end);
}

bool world_open_line(const World *w, Vec3 a, Vec3 b)
{
    Trace3 t;
    brush3_trace_begin(&t);
    level_trace_brushes(&w->level, a, b, vec3(0, 0, 0), &t);
    doors3_trace(&w->doors, &t, HIT_DOORS, a, b, vec3(0, 0, 0));
    brush3_trace_finish(&t, a, b);
    return !t.start_solid && t.fraction >= 0.999f;
}

/* The engine's systems ask through callbacks; 'user' is the World handed back. */
static void trace_cb(void *user, Vec3 start, Vec3 end, Vec3 half, Trace3 *out) { world_trace(user, start, end, half, out); }
static bool open_cb(void *user, Vec3 a, Vec3 b) { return world_open_line(user, a, b); }

/* The walkers' world: the trace their bodies move by, the bodies' numbers, the map, the line of sight. */
static Walker3World world_walker_world(const World *w)
{
    /* The callbacks only read the World; the cast drops 'const' for the author pointer the engine hands back. */
    World *u = (World *)w;
    return (Walker3World){ .move = { trace_cb, u }, .tuning = &w->move, .nav = &u->nav, .user = u, .sees = open_cb };
}

/* The walking map's questions (systems/nav3d.h), from the brushes alone: the locked door is a barrier. */
static void nav_trace(void *user, Vec3 start, Vec3 end, Vec3 half, Nav3dTrace *out)
{
    const World *w = user;
    Trace3 t;
    brush3_trace_begin(&t);
    level_trace_brushes(&w->level, start, end, half, &t);
    brush3_trace_finish(&t, start, end);
    *out = (Nav3dTrace){ t.fraction, t.start_solid, t.end, t.normal };
}

static int nav_floors(void *user, float x, float z, float min_normal_y, float *tops, int max)
{
    return level_floors(&((const World *)user)->level, x, z, min_normal_y, tops, max);
}

static bool nav_barrier(void *user, int i, Vec3 *lo, Vec3 *hi)
{
    return doors3_barrier(&((const World *)user)->doors, i, lo, hi);
}

/* The player's box, as the systems want it: its centre and half size, or its corners. */
static void player_box(const World *w, Vec3 *centre, Vec3 *half)
{
    *centre = pmove3_centre(&w->move, w->player.body.pos, w->player.body.crouched);
    *half = pmove3_half(&w->move, w->player.body.crouched);
}

/* ---- Score and damage ------------------------------------------------------------------- */

static void add_score(World *w, int points, Vec3 at)
{
    const int gained = run_points(points, difficulty_profile(w->difficulty)->score_multiplier);
    if (gained <= 0) return;
    w->score += gained;
    emit(w, EVT_SCORE_CHANGED, gained, at);
}

static void hurt_player(World *w, int amount, Vec3 from)
{
    Player *p = &w->player;
    if (!p->alive || amount <= 0 || w->cheat_immortal) return;
    p->health -= amount;
    p->hurt_flash = 1.0f;
    shake_add(&w->shake, tune.trauma_hurt, 1.0f);
    if (p->health > 0) return;
    p->health = 0;
    p->alive = false;
    p->dead_time = 0.0f;
    w->life_lost = true;
    w->lives--;
    emit(w, EVT_PLAYER_HIT, 0, from);
}

/* 'amount' damage to walker i, from direction 'dir'; the score if it dies. */
static void hurt_walker(World *w, int i, int amount, Vec3 dir)
{
    if (!walkers3_hurt(&w->walkers, i, amount, dir)) return;
    w->kills++;
    add_score(w, tune.score_walker, w->walkers.items[i].body.pos);
    emit(w, EVT_WALKER_DOWN, w->walkers.items[i].kind, w->walkers.items[i].body.pos);
}

/* ---- Starting ------------------------------------------------------------------------- */

void world_place_player(World *w, Vec3 feet, float yaw)
{
    pmove3_spawn(&w->player.body, &w->move, feet, yaw);
}

static void spawn_player(World *w)
{
    Player *p = &w->player;
    const Keys3 keys = p->keys;   /* a death keeps the keys */
    SDL_memset(p, 0, sizeof *p);
    p->keys = keys;
    p->alive = true;
    p->health = (int)((float)tune.player_health * ship_def(w->ship)->health);
    p->body.speed_scale = ship_def(w->ship)->speed;   /* pmove3_spawn keeps it */
    world_place_player(w, w->level.spawn, w->level.spawn_yaw);
}

/* The systems' numbers from the tuning file: each starts from the engine's defaults. */
static void configure_systems(World *w)
{
    w->doors.cfg = (Doors3Config){ tune.door_speed, tune.door_hold_time, tune.door_trigger_range, tune.door_lock_range };
    Pickups3Config pc = pickups3_config_default();
    pc.radius = tune.pickup_radius;
    pickups3_init(&w->pickups, &pc);
    Hazards3Config hc = hazards3_config_default();
    hc.health = tune.barrel_health;
    hc.blast_radius = tune.blast_radius;
    hc.blast_damage = tune.blast_damage;
    hc.chain_delay = tune.chain_delay;
    hazards3_init(&w->hazards, &hc);
    Walker3Config wc = walker3_config_default();   /* YOUR GAME: a config per kind in w->walkers.kinds[k] */
    wc.health = tune.walker_health;
    wc.speed = tune.walker_speed;
    wc.damage = tune.walker_damage;
    wc.reach = tune.walker_reach;
    wc.windup = tune.walker_windup;
    wc.sight_range = tune.walker_sight;
    wc.eye_height = tune.walker_eye_height;
    walkers3_init(&w->walkers, &wc);
}

/* The level fresh: its brushes and door, the pickups, barrels, walkers, and the walking map. */
static void start_level(World *w)
{
    level_build(&w->level, &w->doors);
    configure_systems(w);
    for (int i = 0; i < w->level.thing_count; i++) {
        const LevelThing *t = &w->level.things[i];   /* borrowed: points into the Level */
        if (t->type == THING_HEALTH) (void)pickups3_add(&w->pickups, PICKUP_HEALTH, tune.health_pickup, t->pos, 0.0f);
        if (t->type == THING_KEY) (void)pickups3_add(&w->pickups, PICKUP_KEY, t->kind, t->pos, 0.0f);
        if (t->type == THING_BARREL) (void)hazards3_add(&w->hazards, t->pos, t->kind);
        if (t->type == THING_WALKER) {
            (void)walkers3_spawn(&w->walkers, t->kind, t->pos, t->yaw, w->seed ^ ((Uint64)t->seed * 7919u), &w->move);
        }
    }
    Nav3dConfig nc = nav3d_config_default();
    nc.lo_x = -11.0f;
    nc.lo_z = -13.0f;
    nc.hi_x = 11.0f;
    nc.hi_z = 21.0f;
    nc.half = pmove3_half(&w->move, false);
    nc.step_height = w->move.step_height;
    const Nav3dWorld nw = { .user = w, .trace = nav_trace, .floors = nav_floors, .barrier = nav_barrier,
                            .barrier_count = w->doors.count };
    nav3d_build(&w->nav, &nc, &nw);
    w->player.keys = 0;
    spawn_player(w);
    w->life_lost = false;
    w->message = MSG_NONE;
    emit(w, EVT_WAVE_STARTED, 0, w->level.spawn);
}

void world_start(World *w, const GameSetup *setup)
{
    const GameSetup s = *setup;   /* copied FIRST: 'setup' may be w->setup itself, which the memset clears */
    SDL_memset(w, 0, sizeof *w);
    w->setup = s;
    w->mode = s.mode;
    w->difficulty = s.difficulty;
    w->seed = s.seed;
    w->demo = s.demo;
    w->ship = (s.ship >= 0 && s.ship < SHIP_COUNT) ? s.ship : SHIP_BALANCED;
    w->speed_percent = s.speed_percent > 0 ? s.speed_percent : 100;
    w->cheated = s.infinite_lives || s.cheat_ship;
    w->lives = difficulty_profile(w->difficulty)->lives;
    w->shake_strength = 1.0f;
    w->move = pmove3_default_tuning();
    w->move.move_speed = tune.player_speed;
    rng_seed(&w->rng, s.seed, 1u);
    w->wave = 1;
    emit(w, EVT_GAME_STARTED, 0, vec3(0, 0, 0));
    start_level(w);
}

/* ---- The player ----------------------------------------------------------------------- */

static void look_and_move(World *w, const Input *in, float dt)
{
    PmoveBody *b = &w->player.body;
    b->prev_pos = b->pos;
    b->prev_yaw = b->yaw;
    b->prev_pitch = b->pitch;
    b->prev_eye = b->eye;
    b->yaw = angle_delta(0.0f, b->yaw + in->mouse_dx * tune.mouse_turn + in->axis[AXIS_LOOK_X] * tune.turn_rate * dt);
    b->pitch = SDL_clamp(b->pitch + in->mouse_dy * tune.mouse_turn + in->axis[AXIS_LOOK_Y] * tune.turn_rate * dt,
                         -tune.pitch_limit, tune.pitch_limit);
    w->mouse_turned = in->mouse_dx != 0.0f || in->mouse_dy != 0.0f;
    w->look_dx = w->look_dy = 0.0f;   /* used by this tick: the next frame brings what came since */
    const PmoveCmd cmd = { .forward = -in->move_y, .side = in->move_x, .jump = input_down(in, ACTION_JUMP),
                           .crouch = input_down(in, ACTION_CROUCH) };
    const PmoveWorld pw = { trace_cb, w };
    pmove3_tick(b, &w->move, &pw, &cmd, dt);
}

/* The nearest living walker on the line a -> a + dir * len: its index (-1 none) and distance. */
static int walker_on_line(const World *w, Vec3 a, Vec3 dir, float len, float *dist)
{
    const Walker3World ww = world_walker_world(w);
    int best = -1;
    for (int i = 0; i < WALKERS3_MAX; i++) {
        if (!walker3_alive(&w->walkers.items[i])) continue;
        Aabb3 box;
        walkers3_box(&w->walkers, &ww, i, &box.min, &box.max);
        Hit3 hit;
        if (ray3_aabb((Ray3){ a, dir }, box, &hit) && hit.t >= 0.0f && hit.t < len) {
            len = hit.t;
            best = i;
        }
    }
    *dist = len;
    return best;
}

/* FIRE held and the gun ready: a hitscan shot along the view. The nearest
 * wall, door, walker or barrel on its line takes it. YOUR GAME: its weapons. */
static void fire(World *w, const Input *in, float dt)
{
    Player *p = &w->player;
    p->fire_cooldown = SDL_max(0.0f, p->fire_cooldown - dt);
    if (!input_down(in, ACTION_FIRE) || p->fire_cooldown > 0.0f) return;
    p->fire_cooldown = tune.fire_cooldown;
    /* Along the view: yaw 0 looks north (+z), a quarter turn east (+x); pitch is down from level. */
    const float cp = SDL_cosf(p->body.pitch);
    const Vec3 dir = vec3(SDL_sinf(p->body.yaw) * cp, -SDL_sinf(p->body.pitch), SDL_cosf(p->body.yaw) * cp);
    const Vec3 eye = vec3_add(p->body.pos, vec3(0, p->body.eye, 0));
    Trace3 t;
    world_trace(w, eye, vec3_add(eye, vec3_scale(dir, tune.shot_range)), vec3(0, 0, 0), &t);
    const float wall = t.fraction * tune.shot_range;
    float reach = wall;
    const int walker = walker_on_line(w, eye, dir, wall, &reach);
    w->shot_from = vec3_add(eye, vec3_add(vec3_scale(dir, 0.6f), vec3(0, -0.15f, 0)));   /* from the gun's muzzle */
    w->shot_to = vec3_add(eye, vec3_scale(dir, reach));
    w->shot_age = 0.0f;
    emit(w, EVT_SHOT_FIRED, 0, eye);
    if (walker >= 0) hurt_walker(w, walker, tune.shot_damage, vec3(dir.x, 0, dir.z));
    else if (t.hit >= HIT_BARRELS) hazards3_hurt(&w->hazards, t.hit - HIT_BARRELS, tune.shot_damage);
}

/* ---- The systems' events: a table (systems/events3d.h) ------------------------------------ */

/* The rules a kit event brings beside its game event. Each returns the value to emit. */
static int act_score_pickup(void *user, const Events3Event *ev, int value)
{
    add_score(user, tune.score_pickup, ev->pos);
    return value;
}

static int act_locked(void *user, const Events3Event *ev, int value)
{
    World *w = user;
    (void)ev;
    w->message = MSG_NEED_KEY;
    w->message_age = 0.0f;
    return value;
}

static int act_blow(void *user, const Events3Event *ev, int value)
{
    hurt_player(user, value, ev->pos);   /* the row's value is the blow's damage */
    return value;
}

/* A blast: its light, the score and the shake; the game event's value is its distance in metres. */
static int act_blast(void *user, const Events3Event *ev, int value)
{
    World *w = user;
    const Blast3 *b = &ev->hazard->blast;   /* borrowed: points into the hazards' event list */
    (void)value;
    w->flashes[w->next_flash] = (BlastFlash){ true, b->pos, b->radius, 0.0f };
    w->next_flash = (w->next_flash + 1) % FLASH_MAX;   /* a ring: the oldest flash gives way */
    add_score(w, tune.score_barrel, b->pos);
    const float dist = vec3_length(vec3_sub(b->pos, w->player.body.pos));
    shake_add(&w->shake, tune.trauma_blast * SDL_clamp(1.0f - dist / (tune.blast_radius * 5.0f), 0.0f, 1.0f), 1.0f);
    return (int)dist;
}

/* kit event -> game event. YOUR GAME: a row for each kit event it hears. */
static const Events3Row KIT_EVENTS[] = {
    { EVENTS3_PICKUPS, PICKUP3_EV_TAKEN,     EVENTS3_ANY,   EVENTS3_NONE,       EVENTS3_VALUE_ZERO,   act_score_pickup },
    { EVENTS3_PICKUPS, PICKUP3_EV_TAKEN,     PICKUP_KEY,    EVT_KEY_TAKEN,      EVENTS3_VALUE_AMOUNT, NULL },
    { EVENTS3_PICKUPS, PICKUP3_EV_TAKEN,     PICKUP_HEALTH, EVT_PICKUP_TAKEN,   EVENTS3_VALUE_ZERO,   NULL },
    { EVENTS3_DOORS,   DOOR3_EV_OPENED,      EVENTS3_ANY,   EVT_DOOR_OPENED,    EVENTS3_VALUE_TYPE,   NULL },
    { EVENTS3_DOORS,   DOOR3_EV_LOCKED_BUMP, EVENTS3_ANY,   EVT_DOOR_LOCKED,    EVENTS3_VALUE_TYPE,   act_locked },
    { EVENTS3_WALKERS, WALKER3_EV_HIT,       EVENTS3_ANY,   EVENTS3_NONE,       EVENTS3_VALUE_AMOUNT, act_blow },
    { EVENTS3_WALKERS, WALKER3_EV_SPOTTED,   EVENTS3_ANY,   EVT_WALKER_SPOTTED, EVENTS3_VALUE_TYPE,   NULL },
    { EVENTS3_WALKERS, WALKER3_EV_SWING,     EVENTS3_ANY,   EVT_WALKER_SWING,   EVENTS3_VALUE_TYPE,   NULL },
    { EVENTS3_HAZARDS, HAZARD3_EV_BLAST,     EVENTS3_ANY,   EVT_BARREL_BLAST,   EVENTS3_VALUE_ZERO,   act_blast },
};

static void emit_cb(void *user, int event, int value, Vec3 at) { emit(user, (EventType)event, value, at); }

static Events3Map kit_events(World *w)
{
    return (Events3Map){ KIT_EVENTS, (int)SDL_arraysize(KIT_EVENTS), emit_cb, w };
}

/* ---- The systems' ticks ----------------------------------------------------------------- */

/* The pool asks whether the player takes a pickup: yes when it does something. */
static bool want_pickup(void *user, int body, int kind, int amount)
{
    World *w = user;
    Player *p = &w->player;
    (void)body;
    if (kind == PICKUP_HEALTH) {
        const int most = (int)((float)tune.player_health * ship_def(w->ship)->health);
        if (p->health >= most) return false;   /* a full player leaves it */
        p->health = SDL_min(most, p->health + amount);
        return true;
    }
    p->keys = keys3_with(p->keys, amount);   /* PICKUP_KEY: its amount is the key's colour */
    w->message = MSG_GOT_KEY;
    w->message_age = 0.0f;
    return true;
}

static void tick_pickups(World *w, float dt)
{
    pickups3_tick(&w->pickups, dt);
    if (!w->player.alive) return;
    Vec3 c, h;
    player_box(w, &c, &h);
    (void)pickups3_collect(&w->pickups, 0, c, h, want_pickup, w);
    const Events3Map map = kit_events(w);
    (void)events3_pickups(&map, &w->pickups);
}

static void tick_doors(World *w, float dt)
{
    Door3Body bodies[1 + WALKERS3_MAX];   /* the player and every walker: on the stack, rebuilt each tick */
    int n = 0;
    if (w->player.alive) {
        Vec3 c, h;
        player_box(w, &c, &h);
        bodies[n++] = (Door3Body){ vec3_sub(c, h), vec3_add(c, h), w->player.keys, DOOR3_BODY_OPENS | DOOR3_BODY_TOLD, -1 };
    }
    const Walker3World ww = world_walker_world(w);
    for (int i = 0; i < WALKERS3_MAX; i++) {
        if (!w->walkers.items[i].active) continue;
        Door3Body *b = &bodies[n++];
        walkers3_box(&w->walkers, &ww, i, &b->lo, &b->hi);
        b->keys = 0;
        b->flags = walker3_alive(&w->walkers.items[i]) ? DOOR3_BODY_OPENS : 0;   /* a body only holds a door open */
        b->id = i;
    }
    doors3_tick(&w->doors, bodies, n, dt);
    const Events3Map map = kit_events(w);
    (void)events3_doors(&map, &w->doors);
}

static void tick_walkers(World *w, float dt)
{
    const Walker3World ww = world_walker_world(w);
    nav3d_budget(&w->nav, tune.nav_budget);
    walkers3_tick(&w->walkers, &ww, w->player.body.pos, w->player.alive, dt);
    walkers3_separate(&w->walkers, &ww, w->player.alive ? &w->player.body : NULL);
    const Events3Map map = kit_events(w);
    (void)events3_walkers(&map, &w->walkers);
}

/* A blast's damage (hazards3_tick calls it once a blast): every walker and the player in reach, walls shelter. */
static void blast_cb(void *user, const Blast3 *b)
{
    World *w = user;
    const Hazards3World hw = { w, open_cb, NULL };
    const Walker3World ww = world_walker_world(w);
    for (int i = 0; i < WALKERS3_MAX; i++) {
        if (!walker3_alive(&w->walkers.items[i])) continue;
        Vec3 lo, hi;
        walkers3_box(&w->walkers, &ww, i, &lo, &hi);
        const int amount = hazards3_damage_to_box(b, lo, hi);
        if (amount <= 0 || !hazards3_reaches(&hw, b->pos, lo, hi)) continue;
        hurt_walker(w, i, amount, vec3_normalise(vec3(lo.x + hi.x - 2.0f * b->pos.x, 0, lo.z + hi.z - 2.0f * b->pos.z), vec3(0, 0, 1)));
    }
    if (!w->player.alive) return;
    Vec3 c, h;
    player_box(w, &c, &h);
    const int amount = hazards3_damage_to_box(b, vec3_sub(c, h), vec3_add(c, h));
    if (amount <= 0 || !hazards3_reaches(&hw, b->pos, vec3_sub(c, h), vec3_add(c, h))) return;
    const Vec3 away = vec3_normalise(vec3_add(vec3_sub(c, b->pos), vec3(0, 0.5f, 0)), vec3(0, 1, 0));
    w->player.body.vel = vec3_add(w->player.body.vel, vec3_scale(away, tune.blast_push * (float)amount / SDL_max(b->damage, 1.0f)));
    hurt_player(w, amount, b->pos);
}

static void tick_barrels(World *w, float dt)
{
    const Hazards3World hw = { w, open_cb, blast_cb };
    hazards3_tick(&w->hazards, &hw, dt);
    const Events3Map map = kit_events(w);
    (void)events3_hazards(&map, &w->hazards);
}

/* ---- The tick ----------------------------------------------------------------------- */

/* After a death the view sinks to the floor; then the next life, or the game over. */
static void update_dead(World *w, float dt)
{
    PmoveBody *b = &w->player.body;
    w->player.dead_time += dt;
    b->prev_pos = b->pos;
    b->prev_eye = b->eye;
    b->eye = SDL_max(0.3f, b->eye - dt * 2.0f);
    if (w->player.dead_time < tune.respawn_time) return;
    if (w->lives > 0) {
        spawn_player(w);
        return;
    }
    w->phase = PHASE_GAME_OVER;
    w->phase_time = 0.0f;
    emit(w, EVT_GAME_OVER, 0, b->pos);
}

static bool on_exit(const World *w)
{
    const Vec3 f = w->player.body.pos, lo = w->level.exit_lo, hi = w->level.exit_hi;
    return f.x >= lo.x && f.x <= hi.x && f.y >= lo.y && f.y <= hi.y && f.z >= lo.z && f.z <= hi.z;
}

static void update_playing(World *w, const Input *in, float dt)
{
    if (w->player.alive) {
        look_and_move(w, in, dt);
        fire(w, in, dt);
    } else {
        update_dead(w, dt);
        if (w->phase != PHASE_PLAYING) return;
    }
    tick_pickups(w, dt);
    tick_doors(w, dt);
    tick_walkers(w, dt);
    tick_barrels(w, dt);
    if (w->player.alive && on_exit(w)) {   /* YOUR GAME: its own way to win a wave */
        add_score(w, tune.exit_bonus * w->wave, w->player.body.pos);
        w->phase = PHASE_WAVE_CLEAR;
        w->phase_time = 0.0f;
        emit(w, EVT_WAVE_CLEARED, 0, w->player.body.pos);
    }
}

void world_update(World *w, const Input *in, float dt)
{
    events_clear(&w->events);
    w->time += dt;
    w->phase_time += dt;
    w->message_age += dt;
    w->shot_age += dt;
    shake_decay(&w->shake, tune.trauma_decay, dt);
    w->player.hurt_flash = SDL_max(0.0f, w->player.hurt_flash - dt * 2.0f);
    for (int i = 0; i < FLASH_MAX; i++) {
        w->flashes[i].age += dt;
        if (w->flashes[i].age > tune.blast_light_time) w->flashes[i].active = false;
    }
    if (w->phase == PHASE_PLAYING) {
        update_playing(w, in, dt);
    } else if (w->phase == PHASE_WAVE_CLEAR && w->phase_time >= tune.level_clear_time) {
        w->wave++;
        w->phase = PHASE_PLAYING;
        w->phase_time = 0.0f;
        start_level(w);
    } else if (w->phase == PHASE_GAME_OVER && w->phase_time >= tune.game_over_input_delay && input_pressed(in, ACTION_FIRE)) {
        GameSetup again = w->setup;
        const int hi = w->hi_score;
        const float shake = w->shake_strength;
        again.seed = w->seed * 6364136223846793005ull + 1442695040888963407ull;   /* the next seed (an LCG step) */
        world_start(w, &again);
        w->hi_score = hi;
        w->shake_strength = shake;
    }
}

/* ---- The view between ticks ------------------------------------------------------------ */

void world_frame_input(World *w, const Input *in)
{
    const bool looking = w->phase == PHASE_PLAYING && w->player.alive;
    w->look_dx = looking ? in->mouse_dx_pending : 0.0f;
    w->look_dy = looking ? in->mouse_dy_pending : 0.0f;
}

/* While the mouse turns the view, it is drawn at the last tick's direction
 * plus the motion since (not blended): the screen follows the hand. */
static bool mouse_drawn(const World *w)
{
    return w->mouse_turned || w->look_dx != 0.0f || w->look_dy != 0.0f;
}

Vec3 world_eye(const World *w, float alpha)
{
    const PmoveBody *b = &w->player.body;
    return vec3_add(vec3_lerp(b->prev_pos, b->pos, alpha), vec3(0.0f, b->prev_eye + (b->eye - b->prev_eye) * alpha, 0.0f));
}

float world_yaw(const World *w, float alpha)
{
    const PmoveBody *b = &w->player.body;
    if (mouse_drawn(w)) return b->yaw + w->look_dx * tune.mouse_turn;
    return b->prev_yaw + angle_delta(b->prev_yaw, b->yaw) * alpha;   /* the short way round */
}

float world_pitch(const World *w, float alpha)
{
    const PmoveBody *b = &w->player.body;
    if (mouse_drawn(w)) return SDL_clamp(b->pitch + w->look_dy * tune.mouse_turn, -tune.pitch_limit, tune.pitch_limit);
    return b->prev_pitch + (b->pitch - b->prev_pitch) * alpha;
}

/* ---- The engine's other questions ---------------------------------------------------- */

bool world_hiscore_counts(const World *w)
{
    return !w->cheated && !w->demo && w->speed_percent >= 100;
}

void world_set_speed(World *w, int percent)
{
    w->speed_percent = run_speed_percent(w->speed_percent, percent);
}

float world_music_intensity(const World *w)
{
    if (w->phase != PHASE_PLAYING) return tune.music_calm;
    int chasing = 0;
    for (int i = 0; i < WALKERS3_MAX; i++) chasing += w->walkers.items[i].state == WALKER3_CHASE ? 1 : 0;
    return SDL_min(1.0f, tune.music_calm + tune.music_per_chaser * (float)chasing);
}

void world_apply_autofire(const World *w, Input *in)
{
    if (w->phase != PHASE_GAME_OVER) input_autofire(in, ACTION_FIRE, false);
}

void world_cheat_set_immortal(World *w, bool on)
{
    run_cheat_switch(&w->cheat_immortal, &w->cheated, on);
}

void world_cheat_clear_wave(World *w)
{
    if (w->phase != PHASE_PLAYING) return;
    w->cheated = true;
    world_place_player(w, vec3_scale(vec3_add(w->level.exit_lo, w->level.exit_hi), 0.5f), 0.0f);
    w->player.body.pos.y = 0.0f;
}

void world_cheat_skip_wave(World *w)
{
    if (w->phase == PHASE_GAME_OVER) return;
    w->cheated = true;
    w->wave++;
    w->phase = PHASE_PLAYING;
    w->phase_time = 0.0f;
    start_level(w);
}
