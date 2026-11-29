/* =============================================================================
 * tests/test_<id>.c: the game's own rules, run headless
 *
 * No window and no GPU: a World, an Input filled in by hand and the fixed
 * tick are all the rules need, so minutes of play take milliseconds. The
 * helpers (CHECK, start_game, fake_input, run_ticks, saw_event) are the
 * engine's tests/test_common.h. Each World is 'static': it is too big for
 * the stack (the effects pool, the event queue).
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "core/paths.h"    /* asset_path */
#include "core/tuning.h"
#include "game/demo_bot.h"
#include "states/state.h"   /* howto_*: the HOW TO PLAY pages */
#include "systems/achievements.h"
#include "systems/stats.h"

/* Past the wave's intro, the field empty, nothing more to come yet. */
static void to_playing(World *w, Input *in)
{
    run_ticks(w, in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
    for (int i = 0; i < DRONE_MAX; i++) w->drones[i].active = false;
    w->drones_to_spawn = 3;          /* more to come later: the wave stays open */
    w->spawn_timer = 1000.0f;
}

/* One drone, still, 'ahead' metres in front of the player at eye height. */
static Drone *one_drone(World *w, float ahead)
{
    const Vec3 at = vec3(w->player.pos.x, tune.eye_height, w->player.pos.z + ahead);   /* the player faces north (+z) */
    w->drones[0] = (Drone){ .active = true, .pos = at, .prev_pos = at };
    return &w->drones[0];
}

static void test_start(void)
{
    static World w;
    start_game(&w, 1, DIFFICULTY_NORMAL);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 1 && w.score == 0 && w.lives == NORMAL_LIVES);
    CHECK(saw_event(&w, EVT_GAME_STARTED, -1) && saw_event(&w, EVT_WAVE_STARTED, -1));
    CHECK(w.player.alive && w.pillar_count > 0 && world_hiscore_counts(&w));
    for (int i = 0; i < w.pillar_count; i++) CHECK(!point3_in_aabb(vec3(0, 0.5f, 0), w.pillars[i].box));   /* the start is clear */
    Input in;
    memset(&in, 0, sizeof in);
    run_ticks(&w, &in, (int)((tune.wave_intro_time + tune.drone_spawn_gap) * (float)GAME_TICK_RATE) + 2);
    CHECK(w.phase == PHASE_PLAYING && world_drones_alive(&w) > 0);
    CHECK(world_wave_drones(1) == tune.drone_count_base && world_wave_drones(9999) <= DRONE_MAX);
}

/* The same seed and the same inputs play the same game. */
static void test_deterministic(void)
{
    static World a, b;
    const GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 4242 };
    world_start(&a, &setup);
    world_start(&b, &setup);
    Input ia, ib;
    memset(&ia, 0, sizeof ia);
    memset(&ib, 0, sizeof ib);
    for (int t = 0; t < GAME_TICK_RATE * 40; t++) {
        demo_bot_input(&a, &ia, (Uint64)t);
        demo_bot_input(&b, &ib, (Uint64)t);
        world_update(&a, &ia, GAME_TICK_DT);
        world_update(&b, &ib, GAME_TICK_DT);
    }
    CHECK(a.score == b.score && a.wave == b.wave && a.lives == b.lives);
    CHECK(a.player.pos.x == b.player.pos.x && a.player.yaw == b.player.yaw);
    CHECK(a.score > 0);   /* the bot does shoot drones */
}

/* The mouse turns the view; walking forward goes where it faces; pillars stop the player. */
static void test_look_and_walk(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 3, DIFFICULTY_NORMAL);
    in.mouse_dx = 100.0f;
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(SDL_fabsf(w.player.yaw - 100.0f * tune.mouse_turn) < 0.0001f);
    in.mouse_dx = 0.0f;
    w.player.yaw = SDL_PI_F * 0.5f;   /* east */
    in.move_y = -1.0f;                /* FORWARD */
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.player.pos.x > 0.0f && SDL_fabsf(w.player.pos.z) < 0.001f);
    /* Walking into a pillar for a second leaves the player outside it. */
    const Aabb3 box = w.pillars[0].box;
    w.player.pos = vec3(box.min.x - 1.0f, 0.0f, (box.min.z + box.max.z) * 0.5f);
    for (int t = 0; t < GAME_TICK_RATE; t++) world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.player.pos.x <= box.min.x - tune.player_radius + 0.01f);
}

static void test_shooting(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 7, DIFFICULTY_NORMAL);
    w.pillar_count = 0;               /* nothing in the way */
    to_playing(&w, &in);
    one_drone(&w, 15.0f);
    bool fired = false, shot = false;
    for (int t = 0; t < GAME_TICK_RATE && !shot; t++) {
        fake_input(&in, true, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        fired = fired || saw_event(&w, EVT_SHOT_FIRED, -1);
        shot = saw_event(&w, EVT_DRONE_SHOT, 1);   /* value: the combo, 1 for a first kill */
    }
    CHECK(fired && shot && !w.drones[0].active && w.score == tune.score_drone);
    /* A second straight after: the combo goes to 2 and it scores double. */
    one_drone(&w, 15.0f);
    shot = false;
    for (int t = 0; t < GAME_TICK_RATE && !shot; t++) {
        fake_input(&in, true, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        shot = saw_event(&w, EVT_DRONE_SHOT, 2);
    }
    CHECK(shot && w.combo.level == 2 && w.score == tune.score_drone * 3);
    /* A shot at nothing is a miss. */
    bool missed = false;
    for (int t = 0; t < GAME_TICK_RATE * 3 && !missed; t++) {
        fake_input(&in, t == 0, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        missed = saw_event(&w, EVT_SHOT_MISSED, -1);
    }
    CHECK(missed && w.wave_misses == 1);
}

static void test_lives_and_game_over(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 9, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    const int dead_ticks = (int)(tune.player_dead_time * (float)GAME_TICK_RATE) + 2;
    one_drone(&w, 0.0f);
    run_ticks(&w, &in, 1);
    CHECK(!w.player.alive && w.lives == NORMAL_LIVES - 1 && saw_event(&w, EVT_PLAYER_HIT, -1) && w.wave_life_lost);
    run_ticks(&w, &in, dead_ticks);
    CHECK(w.player.alive && w.player.invuln > 0.0f);
    w.lives = 1;
    w.player.invuln = 0.0f;
    one_drone(&w, 0.0f);
    run_ticks(&w, &in, dead_ticks + 1);
    CHECK(w.phase == PHASE_GAME_OVER && w.lives == 0);
    run_ticks(&w, &in, (int)(tune.game_over_input_delay * (float)GAME_TICK_RATE) + 2);
    fake_input(&in, true, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.lives == NORMAL_LIVES);   /* FIRE played again */
}

static void test_waves_and_cheats(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 11, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    w.drones_to_spawn = 0;
    run_ticks(&w, &in, 1);
    CHECK(w.phase == PHASE_WAVE_CLEAR && saw_event(&w, EVT_WAVE_CLEARED, -1) && w.score == tune.wave_clear_bonus);
    run_ticks(&w, &in, (int)(tune.wave_clear_time * (float)GAME_TICK_RATE) + 2);
    CHECK(w.wave == 2 && w.phase == PHASE_WAVE_INTRO && !w.cheated);
    world_cheat_skip_wave(&w);
    CHECK(w.wave == 3 && w.cheated && !world_hiscore_counts(&w));
}

/* A game played by the bot with the shipped achievements and the stats on
 * a real event bus: the first ones unlock and the stats agree. */
static void test_bot_session(void)
{
    char path[1024];
    static Achievements a;
    if (!asset_path(path, sizeof path, "data/achievements.txt") || !achievements_load_defs(&a, path)) {
        CHECK(false);
        return;
    }
    Stats stats;
    stats_init(&stats);
    EventBus bus;
    event_bus_init(&bus);
    event_bus_subscribe(&bus, achievements_listener, &a);
    event_bus_subscribe(&bus, stats_listener, &stats);
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    const GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 2027 };
    world_start(&w, &setup);
    event_bus_dispatch(&bus, &w.events);
    int drones = 0;
    for (int t = 0; t < GAME_TICK_RATE * 90; t++) {
        demo_bot_input(&w, &in, (Uint64)t);
        world_update(&w, &in, GAME_TICK_DT);
        event_bus_dispatch(&bus, &w.events);
        for (int i = 0; i < w.events.count; i++) drones += w.events.items[i].type == EVT_DRONE_SHOT;
    }
    const int first = achievements_find(&a, "first_drone");
    CHECK(a.unlocked[0] && first >= 0 && a.unlocked[first]);
    CHECK(drones > 0 && stats.value[STAT_DRONES] == drones && w.events.dropped == 0);
}

/* The runner is earned by reaching the tuned wave, never in a cheated game;
 * its unlock text names that wave. */
static void test_ship_unlock(void)
{
    GameEvent e = { .type = EVT_WAVE_STARTED, .wave = tune.ship_unlock_wave };
    CHECK(ship_unlocked_by(SHIP_FAST, &e) && !ship_unlocked_by(SHIP_BALANCED, &e));
    e.wave--;
    CHECK(!ship_unlocked_by(SHIP_FAST, &e));
    e.wave++;
    e.cheated = true;
    CHECK(!ship_unlocked_by(SHIP_FAST, &e));
    char wave[16];
    SDL_snprintf(wave, sizeof wave, "WAVE %d ", tune.ship_unlock_wave);
    CHECK(SDL_strstr(ship_def(SHIP_FAST)->unlock_text, wave) != NULL);
    CHECK(ship_def(SHIP_FAST)->speed == tune.ship_speed[SHIP_FAST]);
}

/* Every word the game puts on the engine's screens is in the vector font. */
static bool drawable(const char *s)
{
    for (; s != NULL && *s != '\0'; s++) {
        if (SDL_strchr("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-+.:!<>/% ", *s) == NULL) return false;
    }
    return true;
}

static void test_words(void)
{
    for (int p = 0; p < howto_page_count(); p++) {
        CHECK(drawable(howto_title(p)));
        for (int l = 0; l < howto_line_count(p); l++) CHECK(drawable(howto_name(p, l)) && drawable(howto_line(p, l)));
    }
    for (int m = 0; m < MODE_COUNT; m++) CHECK(drawable(game_mode_name((GameMode)m)) && drawable(game_mode_about((GameMode)m)));
    for (int s = 0; s < SHIP_COUNT; s++) CHECK(drawable(ship_def((ShipType)s)->name) && drawable(ship_def((ShipType)s)->about));
}

int main(void)
{
    printf("test_%s\n", "starter_projected");   /* the id, a whole word: tools/new_game.py renames it */
    test_start();
    test_deterministic();
    test_look_and_walk();
    test_shooting();
    test_lives_and_game_over();
    test_waves_and_cheats();
    test_bot_session();
    test_ship_unlock();
    test_words();
    return test_finish();
}
