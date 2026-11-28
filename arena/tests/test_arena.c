/* =============================================================================
 * tests/test_arena.c: the arena game's rules, run headless
 *
 * The World needs only an Input struct (filled in by hand) and a fixed dt,
 * so these tests play in milliseconds: no window, no GPU. 'static World'
 * everywhere: a World is big (the particle pool, the event queue), so it
 * lives in the program's static memory, not on the stack.
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/demo_bot.h"
#include "states/state.h"   /* howto_*: the HOW TO PLAY pages */

/* One tick with the given push on the move keys and FIRE held or not. */
static void step(World *w, Input *in, float move_x, float move_y, bool fire)
{
    fake_input(in, fire, move_x);
    in->move_y = move_y;
    world_update(w, in, GAME_TICK_DT);
}

static float length(Vec2 v)
{
    return SDL_sqrtf(v.x * v.x + v.y * v.y);
}

static void test_start(void)
{
    static World w;
    start_game(&w, 1, DIFFICULTY_NORMAL);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 1 && w.score == 0 && w.lives == NORMAL_LIVES);
    CHECK(saw_event(&w, EVT_GAME_STARTED, -1) && saw_event(&w, EVT_WAVE_STARTED, -1));
    /* The figure: alive, in the middle of the screen, gun to the right, no shots. */
    CHECK(w.player.alive && w.player.pos.x == (float)GAME_WIDTH * 0.5f && w.player.pos.y == (float)GAME_HEIGHT * 0.5f);
    CHECK(w.player.aim.x == 1.0f && w.player.aim.y == 0.0f && world_shots_active(&w) == 0);
    CHECK(world_hiscore_counts(&w));
    Input in;
    memset(&in, 0, sizeof in);
    run_ticks(&w, &in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
    CHECK(w.phase == PHASE_PLAYING);
    /* An empty arena: nothing ends the wave, takes a life or scores, however long it runs. */
    run_ticks(&w, &in, GAME_TICK_RATE * 60);
    CHECK(w.phase == PHASE_PLAYING && w.wave == 1 && w.lives == NORMAL_LIVES && w.score == 0 && w.events.dropped == 0);
}

/* He walks in all eight directions at the same speed, and the gun follows. */
static void test_walking(void)
{
    static const float WAYS[8][2] = { { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 } };
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    const float per_tick = tune.player_speed * GAME_TICK_DT;   /* the balanced figure: x1 */
    for (int k = 0; k < 8; k++) {
        start_game(&w, 1, DIFFICULTY_NORMAL);
        const Vec2 from = w.player.pos;
        for (int t = 0; t < 10; t++) step(&w, &in, WAYS[k][0], WAYS[k][1], false);
        const Vec2 moved = vec2_sub(w.player.pos, from);
        /* Ten ticks' worth of ground, diagonal or not (a diagonal is not faster). */
        CHECK(SDL_fabsf(length(moved) - per_tick * 10.0f) < 0.01f);
        /* He went the way that was pushed, and the gun points that way, at length 1. */
        const float push = SDL_sqrtf(WAYS[k][0] * WAYS[k][0] + WAYS[k][1] * WAYS[k][1]);
        CHECK(SDL_fabsf(w.player.aim.x - WAYS[k][0] / push) < 0.001f && SDL_fabsf(w.player.aim.y - WAYS[k][1] / push) < 0.001f);
        CHECK(moved.x * WAYS[k][0] >= 0.0f && moved.y * WAYS[k][1] >= 0.0f && w.player.moving && w.player.stride > 0.0f);
        /* Standing still: he stops, the gun keeps pointing where it did. */
        const Vec2 aim = w.player.aim, at = w.player.pos;
        step(&w, &in, 0.0f, 0.0f, false);
        CHECK(!w.player.moving && w.player.pos.x == at.x && w.player.pos.y == at.y && w.player.aim.x == aim.x && w.player.aim.y == aim.y);
    }
}

/* The whole screen is his, but he never leaves it or walks under the HUD strip. */
static void test_edges(void)
{
    static const float CORNERS[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 1, DIFFICULTY_NORMAL);
    const float half = world_player_height(&w) * 0.5f;
    for (int k = 0; k < 4; k++) {
        for (int t = 0; t < GAME_TICK_RATE * 6; t++) step(&w, &in, CORNERS[k][0], CORNERS[k][1], false);   /* far longer than the screen is wide */
        const Vec2 p = w.player.pos;
        CHECK(p.x - half >= 0.0f && p.x + half <= (float)GAME_WIDTH);
        CHECK(p.y - half >= tune.hud_strip_height && p.y + half <= (float)GAME_HEIGHT);
        /* ...and he did get to that corner's quarter of the screen. */
        CHECK((p.x < (float)GAME_WIDTH * 0.25f) == (CORNERS[k][0] < 0) && (p.y < (float)GAME_HEIGHT * 0.25f) == (CORNERS[k][1] < 0));
    }
}

/* FIRE sends a shot the way the gun points; shots leave the screen and are gone. */
static void test_shooting(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 1, DIFFICULTY_NORMAL);
    step(&w, &in, -1.0f, 1.0f, false);            /* turn the gun down-left */
    step(&w, &in, 0.0f, 0.0f, true);              /* stand and fire */
    CHECK(saw_event(&w, EVT_SHOT_FIRED, -1) && world_shots_active(&w) == 1);
    const Shot *s = NULL;                         /* borrowed: a look into the World's pool */
    for (int i = 0; i < SHOT_MAX; i++) if (w.shots[i].active) s = &w.shots[i];
    CHECK(s != NULL);
    if (s == NULL) return;
    CHECK(s->dir.x == w.player.aim.x && s->dir.y == w.player.aim.y && s->dir.x < 0.0f && s->dir.y > 0.0f);
    /* It started at the muzzle, away from him along the aim. */
    const Vec2 muzzle = stickman_muzzle(w.player.pos, world_player_height(&w), w.player.aim);
    CHECK(SDL_fabsf(length(vec2_sub(s->pos, muzzle)) - tune.shot_speed * GAME_TICK_DT) < 0.01f);
    /* It keeps its own direction when he turns, and flies at the shot speed. */
    const Vec2 before = s->pos, dir = s->dir;
    step(&w, &in, 1.0f, 0.0f, false);
    CHECK(s->dir.x == dir.x && s->dir.y == dir.y && SDL_fabsf(length(vec2_sub(s->pos, before)) - tune.shot_speed * GAME_TICK_DT) < 0.01f);
    /* Never more in flight than allowed while FIRE is held; all gone a while after it is let go. */
    for (int t = 0; t < GAME_TICK_RATE * 3; t++) {
        step(&w, &in, 0.0f, 0.0f, true);
        CHECK(world_shots_active(&w) <= world_shot_limit(&w));
    }
    CHECK(world_shot_limit(&w) == tune.player_shots && world_shots_active(&w) > 0);
    run_ticks(&w, &in, GAME_TICK_RATE * 3);
    CHECK(world_shots_active(&w) == 0 && w.score == 0);
    /* The heavy figure may have more in flight. */
    GameSetup heavy = { .mode = MODE_CLASSIC, .difficulty = DIFFICULTY_NORMAL, .seed = 1, .ship = SHIP_HEAVY };
    world_start(&w, &heavy);
    CHECK(world_shot_limit(&w) == tune.player_shots + tune.ship_extra_shots[SHIP_HEAVY] && world_shot_limit(&w) <= SHOT_MAX);
}

/* The same inputs play the same game; the bot walks about and fires. */
static void test_bot(void)
{
    static World a, b;
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 4242 };
    world_start(&a, &setup);
    world_start(&b, &setup);
    Input ia, ib;
    memset(&ia, 0, sizeof ia);
    memset(&ib, 0, sizeof ib);
    int fired = 0;
    float far = 0.0f;
    const Vec2 start = a.player.pos;
    for (int t = 0; t < GAME_TICK_RATE * 40; t++) {
        demo_bot_input(&a, &ia, (Uint64)t);
        demo_bot_input(&b, &ib, (Uint64)t);
        world_update(&a, &ia, GAME_TICK_DT);
        world_update(&b, &ib, GAME_TICK_DT);
        fired += saw_event(&a, EVT_SHOT_FIRED, -1);
        far = SDL_max(far, length(vec2_sub(a.player.pos, start)));
    }
    CHECK(a.player.pos.x == b.player.pos.x && a.player.pos.y == b.player.pos.y && a.player.aim.x == b.player.aim.x);
    CHECK(fired > 20 && far > 200.0f);
}

static void test_cheats_and_settings(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 3, DIFFICULTY_NORMAL);
    world_cheat_skip_wave(&w);
    CHECK(w.wave == 2 && w.phase == PHASE_WAVE_INTRO && w.cheated && !world_hiscore_counts(&w));
    CHECK(saw_event(&w, EVT_WAVE_STARTED, -1) && w.events.items[w.events.count - 1].cheated);
    start_game(&w, 3, DIFFICULTY_NORMAL);
    world_cheat_set_immortal(&w, true);
    world_cheat_set_immortal(&w, false);
    CHECK(w.cheated);                             /* once cheated, always cheated */
    start_game(&w, 3, DIFFICULTY_NORMAL);
    world_set_speed(&w, 85);
    world_set_speed(&w, 100);
    CHECK(w.speed_percent == 85 && !world_hiscore_counts(&w));
    world_apply_autofire(&w, &in);
    CHECK(in.down[ACTION_FIRE] && in.pressed[ACTION_FIRE]);
    CHECK(world_music_intensity(&w) >= 0.0f && world_music_intensity(&w) <= 1.0f);
    /* The figures are earned by reaching waves, never in a cheated game. */
    GameEvent e = { .type = EVT_WAVE_STARTED, .wave = tune.ship_unlock_wave };
    CHECK(ship_unlocked_by(SHIP_FAST, &e) && !ship_unlocked_by(SHIP_HEAVY, &e) && !ship_unlocked_by(SHIP_BALANCED, &e));
    e.wave = tune.ship_unlock_wave * 2;
    CHECK(ship_unlocked_by(SHIP_HEAVY, &e));
    e.cheated = true;
    CHECK(!ship_unlocked_by(SHIP_HEAVY, &e));
    char wave[16];
    SDL_snprintf(wave, sizeof wave, "WAVE %d ", tune.ship_unlock_wave);
    CHECK(SDL_strstr(ship_def(SHIP_FAST)->unlock_text, wave) != NULL);
    SDL_snprintf(wave, sizeof wave, "WAVE %d ", tune.ship_unlock_wave * 2);
    CHECK(SDL_strstr(ship_def(SHIP_HEAVY)->unlock_text, wave) != NULL);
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
}

int main(void)
{
    printf("test_arena\n");
    test_start();
    test_walking();
    test_edges();
    test_shooting();
    test_bot();
    test_cheats_and_settings();
    test_words();
    return test_finish();
}
