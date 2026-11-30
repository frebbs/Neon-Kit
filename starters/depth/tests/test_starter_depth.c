/* =============================================================================
 * tests/test_starter_depth.c: the game's rules, run headless
 *
 * The World needs only an Input (filled in by hand, or by the demo bot) and a
 * fixed dt, so these play the level in milliseconds with no window: it
 * starts whole, the bot plays it through (the same game twice), the red door
 * stays shut without its key and opens with it, a shot barrel sets off its
 * neighbour, a walker comes to the player and strikes, the exit clears the
 * wave. 'static World': a World is megabytes (the walking map), too big for
 * the stack.
 * YOUR GAME: a test for each rule it adds.
 * ============================================================================= */
#include "test_common.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/demo_bot.h"

static void fresh(World *w)
{
    const GameSetup s = { .mode = MODE_CLASSIC, .difficulty = DIFFICULTY_NORMAL, .seed = 9 };
    world_start(w, &s);
}

/* Runs 'seconds' with 'in' held; returns how many events of 'type' came. */
static int run_held(World *w, const Input *in, float seconds, EventType type)
{
    int seen = 0;
    for (int t = 0; t < (int)(seconds * (float)GAME_TICK_RATE); t++) {
        world_update(w, in, GAME_TICK_DT);
        for (int e = 0; e < w->events.count; e++) seen += w->events.items[e].type == type ? 1 : 0;
    }
    return seen;
}

/* Takes every walker away, or all but the first ('keep_one'). */
static void clear_walkers(World *w, bool keep_one)
{
    bool kept = false;
    for (int i = 0; i < WALKERS3_MAX; i++) {
        if (!w->walkers.items[i].active) continue;
        if (keep_one && !kept) kept = true;
        else w->walkers.items[i].active = false;
    }
}

static void test_start(void)
{
    static World w;
    fresh(&w);
    CHECK(w.phase == PHASE_PLAYING && w.wave == 1 && w.lives == NORMAL_LIVES && w.player.alive);
    CHECK(saw_event(&w, EVT_GAME_STARTED, -1) && saw_event(&w, EVT_WAVE_STARTED, -1));
    CHECK(w.level.dropped == 0 && w.doors.count == 1 && w.doors.doors[0].key == LEVEL_RED_KEY);
    CHECK(w.nav.built && w.nav.node_count > 500 && w.nav.dropped == 0);
    CHECK(walkers3_alive_count(&w.walkers) == 2 && w.hazards.count == 4 && w.pickups.count == 3);
}

/* The bot plays; the same seed and inputs play the same game. */
static void test_bot_plays_through(void)
{
    static World a, b;
    fresh(&a);
    fresh(&b);
    Input ia, ib;
    memset(&ia, 0, sizeof ia);
    memset(&ib, 0, sizeof ib);
    int shots = 0, blasts = 0;
    for (int t = 0; t < GAME_TICK_RATE * 60 && a.wave < 2; t++) {
        demo_bot_input(&a, &ia, (Uint64)t);
        demo_bot_input(&b, &ib, (Uint64)t);
        world_update(&a, &ia, GAME_TICK_DT);
        world_update(&b, &ib, GAME_TICK_DT);
        shots += saw_event(&a, EVT_SHOT_FIRED, -1) ? 1 : 0;
        blasts += saw_event(&a, EVT_BARREL_BLAST, -1) ? 1 : 0;
    }
    CHECK(SDL_memcmp(&a.player.body.pos, &b.player.body.pos, sizeof(Vec3)) == 0);
    CHECK(a.score == b.score && a.kills == b.kills && a.lives == b.lives);
    CHECK(shots > 0 && a.kills > 0 && a.wave >= 2);   /* it fought its way through and out */
    CHECK(blasts > 0);                                  /* and shot a barrel on the way */
}

static void test_red_door(void)
{
    static World w;
    fresh(&w);
    clear_walkers(&w, false);
    Input in;
    memset(&in, 0, sizeof in);
    in.move_y = -1.0f;   /* walking forward, north, into the door */
    world_place_player(&w, vec3(0.0f, 0.0f, -1.5f), 0.0f);
    CHECK(run_held(&w, &in, 2.0f, EVT_DOOR_LOCKED) == 1);
    CHECK(w.doors.doors[0].open <= 0.0f && w.player.body.pos.z < 0.0f && w.message == MSG_NEED_KEY);
    memset(&in, 0, sizeof in);
    world_place_player(&w, vec3(4.5f, 0.0f, -10.0f), 0.0f);   /* on the key */
    CHECK(run_held(&w, &in, 0.2f, EVT_KEY_TAKEN) == 1 && keys3_has(w.player.keys, LEVEL_RED_KEY));
    in.move_y = -1.0f;
    world_place_player(&w, vec3(0.0f, 0.0f, -1.5f), 0.0f);
    CHECK(run_held(&w, &in, 2.5f, EVT_DOOR_OPENED) >= 1);
    CHECK(w.player.body.pos.z > 2.0f);   /* through, into the yard */
}

static void test_barrel_chain(void)
{
    static World w;
    fresh(&w);
    clear_walkers(&w, false);
    const Vec3 c = hazards3_centre(&w.hazards, 0);   /* the room's first barrel */
    world_place_player(&w, vec3(0.5f, 0.0f, c.z), SDL_PI_F * 0.5f);   /* west of it, looking east */
    w.player.body.pitch = SDL_atan2f(w.player.body.eye - c.y, c.x - 0.5f);
    Input in;
    memset(&in, 0, sizeof in);
    in.down[ACTION_FIRE] = true;
    world_update(&w, &in, GAME_TICK_DT);   /* one shot */
    CHECK(saw_event(&w, EVT_SHOT_FIRED, -1) && w.hazards.barrels[0].lit);
    in.down[ACTION_FIRE] = false;
    CHECK(run_held(&w, &in, 3.0f, EVT_BARREL_BLAST) == 2);   /* it, and its neighbour */
    CHECK(!w.hazards.barrels[0].active && !w.hazards.barrels[1].active && w.hazards.barrels[2].active);
    CHECK(w.player.alive && w.player.health < tune.player_health);   /* close enough to feel it */
}

static void test_walker_comes(void)
{
    static World w;
    fresh(&w);
    clear_walkers(&w, true);   /* only the room's walker */
    world_place_player(&w, vec3(0.0f, 0.0f, -8.0f), 0.0f);
    Input in;
    memset(&in, 0, sizeof in);
    CHECK(run_held(&w, &in, 0.5f, EVT_WALKER_SPOTTED) == 1);
    CHECK(run_held(&w, &in, 10.0f, EVT_WALKER_SWING) >= 1 && w.player.health < tune.player_health);
}

static void test_exit(void)
{
    static World w;
    fresh(&w);
    world_cheat_clear_wave(&w);
    Input in;
    memset(&in, 0, sizeof in);
    CHECK(run_held(&w, &in, 0.1f, EVT_WAVE_CLEARED) == 1 && w.phase == PHASE_WAVE_CLEAR);
    (void)run_held(&w, &in, tune.level_clear_time + 0.2f, EVT_WAVE_STARTED);
    CHECK(w.phase == PHASE_PLAYING && w.wave == 2 && w.player.body.pos.z < -8.0f);
}

int main(void)
{
    printf("the game's own rules\n");
    test_start();
    test_bot_plays_through();
    test_red_door();
    test_barrel_chain();
    test_walker_comes();
    test_exit();
    return test_finish();
}
