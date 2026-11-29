/* =============================================================================
 * The game's own tests: its rules, run headless
 *
 * The World needs only an Input struct (filled in by hand) and a fixed dt,
 * so these tests play whole games in milliseconds: no window, no GPU.
 * 'static World' everywhere: a World is big (the particle pool, the event
 * queue, the room), so it lives in the program's static memory, not on the
 * stack. tests/test_common.h (the engine's) has start_game, fake_input,
 * run_ticks and saw_event.
 * YOUR GAME: a test for each rule you add.
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "core/paths.h"
#include "core/tuning.h"
#include "game/demo_bot.h"
#include "states/state.h"   /* howto_*: the HOW TO PLAY pages */
#include "systems/achievements.h"
#include "systems/stats.h"

/* Runs the intro out, so the game is in PHASE_PLAYING. */
static void to_playing(World *w, Input *in)
{
    run_ticks(w, in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
}

/* An empty room but for ONE enemy standing still at 'pos'. One more is
 * "still to come", a long time from now, so destroying this one doesn't
 * end the wave. */
static void one_enemy(World *w, Vec2 pos)
{
    for (int i = 0; i < ENEMY_MAX; i++) w->enemies[i].active = false;
    w->enemies_to_spawn = 1;
    w->spawn_timer = 1000.0f;
    w->enemies[0] = (Enemy){ .active = true, .pos = pos, .prev_pos = pos, .hp = tune.enemy_hp };
}

static void test_start(void)
{
    static World w;
    start_game(&w, 1, DIFFICULTY_NORMAL);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 1 && w.score == 0 && w.lives == NORMAL_LIVES);
    CHECK(saw_event(&w, EVT_GAME_STARTED, -1) && saw_event(&w, EVT_WAVE_STARTED, -1));
    CHECK(w.player.alive && w.gate_count > 0 && w.room.cols > 0 && world_hiscore_counts(&w));
    CHECK(!tilemap_box_blocked(&w.room, w.player.pos, tune.player_size * 0.5f));   /* he starts on open floor */
    for (int g = 0; g < w.gate_count; g++) CHECK(!tilemap_solid_at(&w.room, w.gates[g]));
    Input in;
    memset(&in, 0, sizeof in);
    to_playing(&w, &in);
    CHECK(w.phase == PHASE_PLAYING);
    run_ticks(&w, &in, GAME_TICK_RATE * 2);
    CHECK(world_enemies_alive(&w) > 0);   /* the wave's enemies are coming in */
    CHECK(world_wave_enemies(2) > world_wave_enemies(1) && world_wave_enemies(9999) <= ENEMY_MAX);
}

/* The same seed and the same inputs play the same game. */
static void test_deterministic(void)
{
    static World a, b;
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_HARD, .seed = 4242 };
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
    CHECK(a.player.pos.x == b.player.pos.x && a.player.pos.y == b.player.pos.y);
    CHECK(world_enemies_alive(&a) == world_enemies_alive(&b));
    CHECK(a.score > 0);   /* the bot does hit enemies */
}

/* CLASSIC brings the same waves whatever the seed; ENDLESS follows the seed. */
static void test_modes(void)
{
    static World a, b;
    Input in;
    memset(&in, 0, sizeof in);
    for (int mode = MODE_CLASSIC; mode <= MODE_ENDLESS; mode++) {
        GameSetup sa = { .mode = (GameMode)mode, .difficulty = DIFFICULTY_NORMAL, .seed = 1 };
        GameSetup sb = sa;
        sb.seed = 2;
        world_start(&a, &sa);
        world_start(&b, &sb);
        to_playing(&a, &in);
        to_playing(&b, &in);
        CHECK(a.enemies[0].active && b.enemies[0].active);
        CHECK((a.enemies[0].speed == b.enemies[0].speed) == (mode == MODE_CLASSIC));
    }
}

/* Walls stop the player (he slides along them) and his shots. */
static void test_walls(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 3, DIFFICULTY_NORMAL);
    one_enemy(&w, vec2(0.0f, 0.0f));   /* one "to come" much later, then none in the room: an empty room */
    w.enemies[0].active = false;
    for (int t = 0; t < GAME_TICK_RATE * 6; t++) {
        fake_input(&in, false, -1.0f);
        in.move_y = -1.0f;   /* up and left, into the corner */
        world_update(&w, &in, GAME_TICK_DT);
    }
    const float half = tune.player_size * 0.5f;
    CHECK(!tilemap_box_blocked(&w.room, w.player.pos, half));
    CHECK(w.player.pos.x < w.room.cell * 2.0f && w.player.pos.y < w.room.cell * 2.0f);   /* he reached the corner */
    /* Three cells from the wall, aiming at it: the shot stops there, a miss. */
    w.player.pos = w.player.prev_pos = tilemap_cell_center(&w.room, 3, 3);
    w.player.aim = vec2(-1.0f, 0.0f);
    w.wave_misses = 0;
    bool missed = false;
    for (int t = 0; t < GAME_TICK_RATE && !missed; t++) {
        fake_input(&in, t == 0, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        missed = saw_event(&w, EVT_SHOT_MISSED, -1);
    }
    CHECK(missed && w.wave_misses == 1);
    /* The camera never shows outside the room. */
    Vec2 lo, hi;
    camera_view(&w.camera, &lo, &hi);
    CHECK(lo.x >= -0.5f && lo.y >= -0.5f);
}

static void test_shooting(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 7, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    one_enemy(&w, vec2_add(w.player.pos, vec2(300.0f, 0.0f)));   /* to his right, where he aims at the start */
    bool down = false, fired = false;
    for (int t = 0; t < GAME_TICK_RATE * 2 && !down; t++) {
        fake_input(&in, true, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        fired = fired || saw_event(&w, EVT_SHOT_FIRED, -1);
        down = saw_event(&w, EVT_ENEMY_DOWN, 1);   /* value: the combo, 1 for a first kill */
    }
    CHECK(fired && down && world_enemies_alive(&w) == 0);
    CHECK(w.score == tune.score_enemy);   /* Normal: x1 */
    for (int t = 0; t < 30; t++) {   /* never more shots in flight than tune.player_shots */
        fake_input(&in, true, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        CHECK(shots2d_count(&w.shots) <= tune.player_shots);
    }
    /* The mouse aims: pointed above him, the gun turns up. */
    const Vec2 above = camera_to_screen(&w.camera, vec2_add(w.player.pos, vec2(0.0f, -200.0f)));
    input_set_mouse(&in, 10.0f, 10.0f, false, false, false);
    input_set_mouse(&in, above.x, above.y, false, false, false);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.player.mouse_aim && w.player.aim.y < -0.9f);
}

static void test_lives(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 9, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    const int dead_ticks = (int)(tune.player_dead_time * (float)GAME_TICK_RATE) + 2;

    /* Immortal (a dev cheat): the enemy does nothing, and the run is marked. */
    world_cheat_set_immortal(&w, true);
    one_enemy(&w, w.player.pos);
    run_ticks(&w, &in, 1);
    CHECK(w.player.alive && w.cheated && !world_hiscore_counts(&w));
    world_cheat_set_immortal(&w, false);
    CHECK(w.cheated);   /* once cheated, always cheated */

    /* An enemy on him: a life is lost, he comes back invulnerable. */
    run_ticks(&w, &in, 1);
    CHECK(!w.player.alive && w.lives == NORMAL_LIVES - 1 && saw_event(&w, EVT_PLAYER_HIT, -1) && w.wave_life_lost);
    run_ticks(&w, &in, dead_ticks);
    CHECK(w.player.alive && w.player.invuln > 0.0f && w.phase == PHASE_PLAYING);

    /* The last life: game over, then FIRE (after a moment) plays again. */
    w.lives = 1;
    w.player.invuln = 0.0f;
    one_enemy(&w, w.player.pos);
    run_ticks(&w, &in, dead_ticks + 1);
    CHECK(w.phase == PHASE_GAME_OVER && w.lives == 0);
    fake_input(&in, true, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_GAME_OVER);   /* too soon: a held FIRE can't skip the screen */
    run_ticks(&w, &in, (int)(tune.game_over_input_delay * (float)GAME_TICK_RATE) + 2);
    w.hi_score = 1234;
    fake_input(&in, true, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 1 && w.lives == NORMAL_LIVES && w.hi_score == 1234);
}

static void test_waves_and_cheats(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 11, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    run_ticks(&w, &in, GAME_TICK_RATE);
    world_cheat_clear_wave(&w);
    CHECK(w.cheated && world_enemies_alive(&w) == 0);
    run_ticks(&w, &in, 1);
    CHECK(w.phase == PHASE_WAVE_CLEAR && saw_event(&w, EVT_WAVE_CLEARED, -1));
    CHECK(w.events.items[0].cheated);   /* a cheated run's events say so: nothing counts them */
    run_ticks(&w, &in, (int)(tune.wave_clear_time * (float)GAME_TICK_RATE) + 2);
    CHECK(w.wave == 2 && w.phase == PHASE_WAVE_INTRO);
    world_cheat_skip_wave(&w);
    CHECK(w.wave == 3 && saw_event(&w, EVT_WAVE_STARTED, -1));

    /* The speed setting marks a run for good; auto-fire never presses FIRE on game over. */
    start_game(&w, 12, DIFFICULTY_NORMAL);
    world_set_speed(&w, 85);
    world_set_speed(&w, 100);
    CHECK(w.speed_percent == 85 && !world_hiscore_counts(&w));
    memset(&in, 0, sizeof in);
    world_apply_autofire(&w, &in);
    CHECK(in.down[ACTION_FIRE]);
    w.phase = PHASE_GAME_OVER;
    memset(&in, 0, sizeof in);
    world_apply_autofire(&w, &in);
    CHECK(!in.down[ACTION_FIRE]);
    CHECK(world_music_intensity(&w) >= 0.0f && world_music_intensity(&w) <= 1.0f);
}

/* A game played by the bot, with the shipped achievements and the stats
 * listening on a real bus (core/events.h): the first ones unlock, every
 * unlock is reported once, and the stats agree with what happened. */
static void test_bot_session(void)
{
    char path[1024];
    static Achievements a;   /* static: keep it off the stack */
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
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 2027 };
    world_start(&w, &setup);
    event_bus_dispatch(&bus, &w.events);
    int popped = 0, kills = 0, best_wave = 0;
    for (int t = 0; t < GAME_TICK_RATE * 90; t++) {
        demo_bot_input(&w, &in, (Uint64)t);
        world_update(&w, &in, GAME_TICK_DT);
        event_bus_dispatch(&bus, &w.events);
        for (int i = 0; i < w.events.count; i++) kills += w.events.items[i].type == EVT_ENEMY_DOWN;
        while (achievements_pop_unlocked(&a) >= 0) popped++;
        best_wave = SDL_max(best_wave, w.wave);
    }
    CHECK(achievements_find(&a, "first_game") == 0 && a.unlocked[0]);
    const int first_kill = achievements_find(&a, "first_kill"), clear = achievements_find(&a, "room_clear");
    CHECK(first_kill >= 0 && a.unlocked[first_kill] && clear >= 0 && a.unlocked[clear]);
    CHECK(popped == achievements_unlocked_count(&a));
    CHECK(kills > 0 && stats.value[STAT_ENEMIES] == kills && stats.value[STAT_GAMES] >= 1);
    CHECK(best_wave >= 2 && w.events.dropped == 0);
    if (best_wave < 2) fprintf(stderr, "  the bot reached wave %d\n", best_wave);
}

/* The vector font only has A-Z 0-9 - + . : ! < > / % and space: every word
 * the game puts on the engine's screens must stay inside it. */
static bool drawable(const char *s)
{
    for (; s != NULL && *s != '\0'; s++) {
        if (SDL_strchr("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-+.:!<>/% ", *s) == NULL) return false;
    }
    return true;
}

/* FIRE is an action with a mouse button (game/actions.def), so the left
 * button fires and the controls screen can rebind it; a mouse button bound
 * to no action fires nothing. Two enemies on one spot are pushed apart. */
static void test_fire_binding_and_crowd(void)
{
    CHECK(input_default_mouse(ACTION_FIRE) == INPUT_MOUSE_LEFT);
    static World w;
    start_game(&w, 1, DIFFICULTY_NORMAL);
    Input in;
    memset(&in, 0, sizeof in);
    to_playing(&w, &in);
    one_enemy(&w, vec2(w.player.pos.x + 600.0f, w.player.pos.y));
    for (int a = 0; a < ACTION_COUNT; a++) (void)input_bind_mouse(&in, (Action)a, INPUT_MOUSE_NONE);
    input_set_mouse(&in, 10.0f, 10.0f, false, true, false);   /* the right button: bound to nothing */
    run_ticks(&w, &in, 1);
    CHECK(shots2d_count(&w.shots) == 0);
    (void)input_bind_mouse(&in, ACTION_FIRE, INPUT_MOUSE_LEFT);
    input_set_mouse(&in, 10.0f, 10.0f, true, false, false);    /* the left button: FIRE */
    CHECK(input_down(&in, ACTION_FIRE));
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(saw_event(&w, EVT_SHOT_FIRED, -1));

    const Vec2 spot = vec2(w.player.pos.x + 400.0f, w.player.pos.y - 300.0f);
    one_enemy(&w, spot);
    w.enemies[1] = w.enemies[0];
    w.enemies[0].speed = w.enemies[1].speed = 0.0f;   /* standing: only the push moves them */
    memset(&in, 0, sizeof in);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(vec2_length(vec2_sub(w.enemies[0].pos, w.enemies[1].pos)) >= tune.enemy_size * 0.99f);
}

/* A crowd let in at once still walks to the player: pushing apart never pins it. */
static void test_crowd_walks(void)
{
    static World w;
    start_game(&w, 1, DIFFICULTY_NORMAL);
    Input in;
    memset(&in, 0, sizeof in);
    to_playing(&w, &in);
    w.cheat_immortal = true;
    w.enemies_to_spawn = 0;
    for (int i = 0; i < 30; i++) {
        const Vec2 gate = w.gates[i % w.gate_count];
        w.enemies[i] = (Enemy){ .active = true, .pos = gate, .prev_pos = gate, .hp = tune.enemy_hp, .speed = tune.enemy_speed };
    }
    float before = 0.0f, after = 0.0f;
    for (int i = 0; i < 30; i++) before += vec2_length(vec2_sub(w.enemies[i].pos, w.player.pos));
    run_ticks(&w, &in, GAME_TICK_RATE * 8);
    for (int i = 0; i < 30; i++) after += vec2_length(vec2_sub(w.enemies[i].pos, w.player.pos));
    CHECK(after < before * 0.4f);
}

static void test_words(void)
{
    CHECK(howto_page_count() >= 1);
    for (int p = 0; p < howto_page_count(); p++) {
        CHECK(drawable(howto_title(p)) && howto_line_count(p) >= 1);
        for (int l = 0; l < howto_line_count(p); l++) CHECK(drawable(howto_name(p, l)) && drawable(howto_line(p, l)));
    }
    for (int m = 0; m < MODE_COUNT; m++) CHECK(drawable(game_mode_name((GameMode)m)) && drawable(game_mode_about((GameMode)m)));
    for (int s = 0; s < SHIP_COUNT; s++) {
        const ShipDef *d = ship_def((ShipType)s);
        CHECK(drawable(d->name) && drawable(d->about) && drawable(d->unlock_text));
    }
    CHECK(drawable(GAME_NAME) && drawable(GAME_TAGLINE));
}

int main(void)
{
    printf("the game's own tests\n");
    test_start();
    test_deterministic();
    test_modes();
    test_walls();
    test_shooting();
    test_lives();
    test_waves_and_cheats();
    test_bot_session();
    test_fire_binding_and_crowd();
    test_crowd_walks();
    test_words();
    return test_finish();
}
