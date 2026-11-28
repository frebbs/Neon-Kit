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
#include "core/paths.h"
#include "core/tuning.h"
#include "game/demo_bot.h"
#include "states/state.h"   /* howto_*: the HOW TO PLAY pages */
#include "systems/achievements.h"
#include "systems/stats.h"

/* One tick with the given push on the move keys and FIRE held or not (JUMP not held). */
static void step(World *w, Input *in, float move_x, float move_y, bool fire)
{
    in->down[ACTION_JUMP] = false;
    fake_input(in, fire, move_x);
    in->move_y = move_y;
    world_update(w, in, GAME_TICK_DT);
}

/* One tick with JUMP held (a fresh press if the tick before was a plain step). */
static void step_jump(World *w, Input *in, float move_x)
{
    fake_input(in, false, move_x);  /* (it copies what was down the tick before into was_down) */
    in->down[ACTION_JUMP] = true;
    in->pressed[ACTION_JUMP] = !in->was_down[ACTION_JUMP];   /* a press only if it was not already down */
    in->move_y = 0.0f;
    world_update(w, in, GAME_TICK_DT);
}

/* Runs until the figure stands on the land (he starts in the air), and past the intro. */
static void settle(World *w, Input *in)
{
    run_ticks(w, in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
    for (int t = 0; t < GAME_TICK_RATE * 3 && !w->player.body.on_ground; t++) run_ticks(w, in, 1);
}

/* No enemies on the field and none to come for a long time (so the wave stays open). */
static void quiet(World *w)
{
    for (int i = 0; i < ENEMY_MAX; i++) w->enemies[i].active = false;
    w->enemies_to_spawn = 1;
    w->spawn_timer = 100000.0f;
}

static float feet_y(const World *w)
{
    return w->player.body.pos.y + world_player_height(w) * 0.5f;
}

static void test_start_and_gravity(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 1, DIFFICULTY_NORMAL);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 1 && w.score == 0 && w.lives == NORMAL_LIVES);
    CHECK(saw_event(&w, EVT_GAME_STARTED, -1) && saw_event(&w, EVT_WAVE_STARTED, -1));
    /* The figure: alive, in the middle of the screen, in the air, gun to the right. */
    const Player *p = &w.player;   /* borrowed: a look into the World */
    CHECK(p->alive && p->body.pos.x == (float)GAME_WIDTH * 0.5f && p->body.pos.y == (float)GAME_HEIGHT * 0.5f && !p->body.on_ground);
    CHECK(p->aim.x == 1.0f && p->aim.y == 0.0f && world_shots_active(&w) == 0 && world_hiscore_counts(&w));
    /* Gravity: he drops, straight down, and lands with his feet on the land. */
    run_ticks(&w, &in, 5);
    CHECK(p->body.pos.y > (float)GAME_HEIGHT * 0.5f && p->body.vel.y > 0.0f && p->body.pos.x == (float)GAME_WIDTH * 0.5f);
    settle(&w, &in);
    CHECK(w.phase == PHASE_PLAYING && p->body.on_ground);
    CHECK(SDL_fabsf(feet_y(&w) - ground_y_at(&w.ground, p->body.pos.x)) < 0.01f);
    /* The land: flat where he lands, higher on the hill and on the plateau. */
    const float flat = (float)GAME_HEIGHT - tune.ground_base;
    CHECK(ground_y_at(&w.ground, 960.0f) == flat && ground_y_at(&w.ground, 380.0f) < flat - 60.0f && ground_y_at(&w.ground, 1400.0f) < flat - 120.0f);
}

static void test_walking_and_jumping(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 1, DIFFICULTY_NORMAL);
    settle(&w, &in);
    quiet(&w);
    const Player *p = &w.player;
    /* Walking on the flat: at the walking speed, legs swinging, gun the way he goes. */
    float from = p->body.pos.x;
    for (int t = 0; t < 10; t++) step(&w, &in, -1.0f, 0.0f, false);
    CHECK(SDL_fabsf((from - p->body.pos.x) - tune.player_speed * GAME_TICK_DT * 10.0f) < 0.01f);
    CHECK(p->moving && p->stride > 0.0f && p->aim.x == -1.0f && p->aim.y == 0.0f && p->body.on_ground);
    /* Standing still: he stops, the gun stays. */
    from = p->body.pos.x;
    step(&w, &in, 0.0f, 0.0f, false);
    CHECK(!p->moving && p->body.pos.x == from && p->aim.x == -1.0f);
    /* The gun follows the push, eight ways: down-right, with length 1, without walking down. */
    step(&w, &in, 1.0f, 1.0f, false);
    CHECK(SDL_fabsf(p->aim.x - 0.7071f) < 0.001f && SDL_fabsf(p->aim.y - 0.7071f) < 0.001f && p->body.on_ground);
    /* Pushing UP turns the gun up and does NOT jump. */
    step(&w, &in, 0.0f, 0.0f, false);
    const float ground = p->body.pos.y;
    step(&w, &in, 0.0f, -1.0f, false);
    CHECK(p->body.on_ground && p->body.pos.y == ground && p->aim.x == 0.0f && p->aim.y == -1.0f);
    /* JUMP: up he goes (the gun stays as it was), comes down on the same land; holding it does not bounce him. */
    step_jump(&w, &in, 0.0f);
    CHECK(!p->body.on_ground && p->body.pos.y < ground && p->aim.y == -1.0f);
    float top = p->body.pos.y;
    int landings = 0;
    for (int t = 0; t < GAME_TICK_RATE * 3; t++) {
        const bool was = p->body.on_ground;
        step_jump(&w, &in, 0.0f);                   /* JUMP held the whole time */
        top = SDL_min(top, p->body.pos.y);
        landings += !was && p->body.on_ground;
    }
    CHECK(landings == 1 && p->body.on_ground && SDL_fabsf(p->body.pos.y - ground) < 0.01f);
    CHECK(ground - top > 150.0f);                   /* high enough for the plateau */
    /* The hill on the left is walked over: feet on the land all the way to the edge. */
    bool on_land = true;
    for (int t = 0; t < GAME_TICK_RATE * 6; t++) {
        step(&w, &in, -1.0f, 0.0f, false);
        on_land = on_land && p->body.on_ground && SDL_fabsf(feet_y(&w) - ground_y_at(&w.ground, p->body.pos.x)) < 0.01f;
    }
    CHECK(on_land && p->body.pos.x == tune.player_edge_margin);
    /* The plateau on the right is a wall when walked at, and a jump gets onto it. */
    for (int t = 0; t < GAME_TICK_RATE * 6; t++) step(&w, &in, 1.0f, 0.0f, false);
    CHECK(p->body.pos.x < 1240.0f && p->body.pos.x > 1000.0f);
    step_jump(&w, &in, 1.0f);
    for (int t = 0; t < GAME_TICK_RATE * 2; t++) step(&w, &in, 1.0f, 0.0f, false);
    CHECK(p->body.pos.x > 1240.0f);
    /* He never leaves the screen. */
    for (int t = 0; t < GAME_TICK_RATE * 6; t++) {   /* walking right, hopping now and then over the last step */
        if ((t % 40) == 0) step_jump(&w, &in, 1.0f);
        else step(&w, &in, 1.0f, 0.0f, false);
    }
    CHECK(p->body.pos.x == (float)GAME_WIDTH - tune.player_edge_margin);
}

static void test_shooting(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 1, DIFFICULTY_NORMAL);
    settle(&w, &in);
    quiet(&w);
    const Player *p = &w.player;
    step(&w, &in, -1.0f, -1.0f, false);           /* gun up-left */
    step(&w, &in, 0.0f, 0.0f, true);
    CHECK(saw_event(&w, EVT_SHOT_FIRED, 0) && world_shots_active(&w) == 1);
    const Shot *s = NULL;                         /* borrowed: a look into the World's pool */
    for (int i = 0; i < SHOT_MAX; i++) if (w.shots[i].active) s = &w.shots[i];
    CHECK(s != NULL);
    if (s == NULL) return;
    CHECK(s->counts && s->dir.x == p->aim.x && s->dir.y == p->aim.y && s->dir.x < 0.0f && s->dir.y < 0.0f);
    /* It keeps its own direction when he turns, and flies at the shot speed. */
    const Vec2 before = s->pos, dir = s->dir;
    step(&w, &in, 1.0f, 0.0f, false);
    CHECK(s->dir.x == dir.x && s->dir.y == dir.y);
    CHECK(SDL_fabsf(vec2_length(vec2_sub(s->pos, before)) - tune.shot_speed * GAME_TICK_DT) < 0.01f);
    /* Off the screen it is gone, and an aimed shot that hit nothing is a miss. */
    bool missed = false;
    for (int t = 0; t < GAME_TICK_RATE * 2; t++) {
        step(&w, &in, 0.0f, 0.0f, false);
        missed = missed || saw_event(&w, EVT_SHOT_MISSED, -1);
    }
    CHECK(world_shots_active(&w) == 0 && missed && w.wave_misses == 1);
    /* A shot aimed at the land stops there. */
    step(&w, &in, 1.0f, 1.0f, false);
    step(&w, &in, 0.0f, 0.0f, true);
    for (int t = 0; t < 20; t++) step(&w, &in, 0.0f, 0.0f, false);
    CHECK(world_shots_active(&w) == 0 && w.wave_misses == 2);
    /* Never more aimed shots in flight than allowed while FIRE is held. */
    step(&w, &in, 1.0f, 0.0f, false);
    for (int t = 0; t < GAME_TICK_RATE * 2; t++) {
        step(&w, &in, 0.0f, 0.0f, true);
        CHECK(world_shots_active(&w) <= world_shot_limit(&w));
    }
    CHECK(world_shot_limit(&w) == tune.player_shots);
}

static void test_enemies(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 2, DIFFICULTY_NORMAL);
    settle(&w, &in);
    quiet(&w);
    const Player *p = &w.player;
    const float chance = tune.pickup_chance;
    tune.pickup_chance = 0.0f;                    /* (no pickups in this test; tuning_reset puts it back) */
    /* A walker on the flat to his right: it comes for him over the land. */
    const Vec2 right = vec2(p->body.pos.x + 220.0f, p->body.pos.y);
    CHECK(world_spawn_enemy(&w, ENEMY_WALKER, right) && world_enemies_alive(&w) == 1);
    run_ticks(&w, &in, 20);
    CHECK(w.enemies[0].body.pos.x < right.x && w.enemies[0].body.on_ground);
    /* One shot destroys it: the event, the points, a combo of 1. */
    step(&w, &in, 1.0f, 0.0f, false);
    bool shot = false;
    for (int t = 0; t < GAME_TICK_RATE && !shot; t++) {
        step(&w, &in, 0.0f, 0.0f, true);
        shot = saw_event(&w, EVT_ENEMY_SHOT, ENEMY_WALKER);
    }
    CHECK(shot && world_enemies_alive(&w) == 0 && w.score == tune.score_walker && w.combo == 1);
    /* A flyer straight after: the combo is 2 and it scores double. */
    for (int i = 0; i < SHOT_MAX; i++) w.shots[i].active = false;
    CHECK(world_spawn_enemy(&w, ENEMY_FLYER, vec2(p->body.pos.x + 200.0f, p->body.pos.y)));   /* (still over the flat land) */
    shot = false;
    for (int t = 0; t < GAME_TICK_RATE / 2 && !shot; t++) {
        step(&w, &in, 0.0f, 0.0f, true);
        shot = saw_event(&w, EVT_ENEMY_SHOT, ENEMY_FLYER);
    }
    CHECK(shot && w.combo == 2 && w.score == tune.score_walker + tune.score_flyer * 2);
    /* A flyer high up comes down to him, and its touch costs a life; he comes back invulnerable. */
    for (int i = 0; i < SHOT_MAX; i++) w.shots[i].active = false;
    CHECK(world_spawn_enemy(&w, ENEMY_FLYER, vec2(p->body.pos.x - 300.0f, 200.0f)));
    bool hit = false;
    for (int t = 0; t < GAME_TICK_RATE * 8 && !hit; t++) {
        step(&w, &in, 0.0f, 0.0f, false);
        hit = saw_event(&w, EVT_PLAYER_HIT, -1);
    }
    CHECK(hit && !p->alive && w.lives == NORMAL_LIVES - 1 && world_enemies_alive(&w) == 0 && w.wave_life_lost && w.combo == 1);
    run_ticks(&w, &in, (int)(tune.player_dead_time * (float)GAME_TICK_RATE) + 2);
    CHECK(p->alive && p->invuln > 0.0f && p->body.pos.x == (float)GAME_WIDTH * 0.5f);
    /* Invulnerable (and with the dev cheat: immortal), a touch does nothing. */
    CHECK(world_spawn_enemy(&w, ENEMY_WALKER, p->body.pos));
    run_ticks(&w, &in, 2);
    CHECK(p->alive && w.lives == NORMAL_LIVES - 1);
    /* The last life: game over, then FIRE (after a moment) plays again. */
    w.lives = 1;
    w.player.invuln = 0.0f;
    run_ticks(&w, &in, (int)(tune.player_dead_time * (float)GAME_TICK_RATE) + 10);
    CHECK(w.phase == PHASE_GAME_OVER && w.lives == 0);
    step(&w, &in, 0.0f, 0.0f, true);
    CHECK(w.phase == PHASE_GAME_OVER);            /* too soon: a held FIRE can't skip the screen */
    run_ticks(&w, &in, (int)(tune.game_over_input_delay * (float)GAME_TICK_RATE) + 2);
    w.hi_score = 1234;
    step(&w, &in, 0.0f, 0.0f, true);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 1 && w.lives == NORMAL_LIVES && w.score == 0 && w.hi_score == 1234);
    tune.pickup_chance = chance;
    tuning_reset(&tune);
}

static void test_waves(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    CHECK(world_wave_enemies(1) == tune.enemy_count_base && world_wave_enemies(2) > world_wave_enemies(1) && world_wave_enemies(9999) <= ENEMY_MAX);
    start_game(&w, 5, DIFFICULTY_NORMAL);
    settle(&w, &in);
    world_cheat_set_immortal(&w, true);           /* (so the test's figure outlives the wave) */
    /* Wave 1 brings its enemies one by one, walkers only, from the edges. */
    int arrived = world_enemies_alive(&w);
    for (int t = 0; t < GAME_TICK_RATE * 30 && w.enemies_to_spawn > 0; t++) {
        run_ticks(&w, &in, 1);
        for (int i = 0; i < ENEMY_MAX; i++) CHECK(!w.enemies[i].active || w.enemies[i].kind == ENEMY_WALKER);
        arrived = SDL_max(arrived, world_enemies_alive(&w));
    }
    CHECK(w.enemies_to_spawn == 0 && arrived > 1);
    /* Every enemy gone: the wave is cleared, pays its bonus, and the next begins. */
    world_cheat_clear_wave(&w);
    run_ticks(&w, &in, 1);
    CHECK(w.phase == PHASE_WAVE_CLEAR && saw_event(&w, EVT_WAVE_CLEARED, -1) && w.score == tune.wave_clear_bonus);
    run_ticks(&w, &in, (int)(tune.wave_clear_time * (float)GAME_TICK_RATE) + 2);
    CHECK(w.wave == 2 && w.phase == PHASE_WAVE_INTRO && w.enemies_to_spawn == world_wave_enemies(2));
    world_cheat_skip_wave(&w);
    CHECK(w.wave == 3 && w.cheated && !world_hiscore_counts(&w) && w.events.items[w.events.count - 1].cheated);
    /* CLASSIC brings the same waves whatever the seed; ENDLESS follows the seed. */
    static World a, b;
    for (int mode = MODE_CLASSIC; mode <= MODE_ENDLESS; mode++) {
        GameSetup sa = { .mode = (GameMode)mode, .difficulty = DIFFICULTY_NORMAL, .seed = 1 }, sb = sa;
        sb.seed = 2;
        world_start(&a, &sa);
        world_start(&b, &sb);
        bool same = true;
        for (int t = 0; t < GAME_TICK_RATE * 8; t++) {
            run_ticks(&a, &in, 1);
            run_ticks(&b, &in, 1);
            for (int i = 0; i < ENEMY_MAX; i++) same = same && a.enemies[i].active == b.enemies[i].active && a.enemies[i].body.pos.x == b.enemies[i].body.pos.x;
        }
        CHECK(same == (mode == MODE_CLASSIC));
    }
}

static void test_pickups(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 3, DIFFICULTY_NORMAL);
    settle(&w, &in);
    quiet(&w);
    const Player *p = &w.player;
    /* A pickup dropped a little way off pops up, falls to the land and lies there. */
    CHECK(world_drop_pickup(&w, PICKUP_SPREAD, vec2(p->body.pos.x + 150.0f, p->body.pos.y - 100.0f)) && saw_event(&w, EVT_PICKUP_DROPPED, PICKUP_SPREAD));
    run_ticks(&w, &in, GAME_TICK_RATE * 2);
    CHECK(w.pickups[0].active && w.pickups[0].body.on_ground && p->weapon == WEAPON_PLAIN);
    /* Walking onto it takes it: SPREAD fires three shots at once, only one of them "aimed". */
    bool taken = false;
    for (int t = 0; t < GAME_TICK_RATE * 2 && !taken; t++) {
        step(&w, &in, 1.0f, 0.0f, false);
        taken = saw_event(&w, EVT_PICKUP_TAKEN, PICKUP_SPREAD);
    }
    CHECK(taken && !w.pickups[0].active && p->weapon == WEAPON_SPREAD && p->weapon_time > tune.weapon_time - 1.0f);
    step(&w, &in, 0.0f, 0.0f, true);
    int aimed = 0;
    for (int i = 0; i < SHOT_MAX; i++) aimed += w.shots[i].active && w.shots[i].counts;
    CHECK(world_shots_active(&w) == 3 && aimed == 1 && saw_event(&w, EVT_SHOT_FIRED, WEAPON_SPREAD));
    /* RAPID replaces it: more shots allowed, and it runs out after weapon_time. */
    CHECK(world_drop_pickup(&w, PICKUP_RAPID, p->body.pos));
    run_ticks(&w, &in, 1);
    CHECK(p->weapon == WEAPON_RAPID && world_shot_limit(&w) == tune.player_shots + tune.rapid_extra_shots);
    bool ended = false;
    for (int t = 0; t < (int)((tune.weapon_time + 1.0f) * (float)GAME_TICK_RATE) && !ended; t++) {
        run_ticks(&w, &in, 1);
        ended = saw_event(&w, EVT_WEAPON_ENDED, WEAPON_RAPID);
    }
    CHECK(ended && p->weapon == WEAPON_PLAIN && world_shot_limit(&w) == tune.player_shots);
    /* A + pickup is points; one nobody takes fades away. */
    const int before = w.score;
    CHECK(world_drop_pickup(&w, PICKUP_POINTS, p->body.pos));
    run_ticks(&w, &in, 1);
    CHECK(w.score == before + tune.score_pickup);
    CHECK(world_drop_pickup(&w, PICKUP_POINTS, vec2(200.0f, 300.0f)));
    run_ticks(&w, &in, (int)((tune.pickup_life + 1.0f) * (float)GAME_TICK_RATE));
    CHECK(!w.pickups[0].active && !w.pickups[1].active && w.score == before + tune.score_pickup);
}

/* A game played by the bot, with the shipped achievements and the stats
 * listening on a real bus; the same inputs play the same game. */
static void test_bot_session(void)
{
    char path[1024];
    static Achievements ach;   /* static: keep it off the stack */
    if (!asset_path(path, sizeof path, "data/achievements.txt") || !achievements_load_defs(&ach, path)) {
        CHECK(false);
        return;
    }
    Stats stats;
    stats_init(&stats);
    EventBus bus;
    event_bus_init(&bus);
    event_bus_subscribe(&bus, achievements_listener, &ach);
    event_bus_subscribe(&bus, stats_listener, &stats);

    static World a, b;
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 2027 };
    world_start(&a, &setup);
    world_start(&b, &setup);
    event_bus_dispatch(&bus, &a.events);
    Input ia, ib;
    memset(&ia, 0, sizeof ia);
    memset(&ib, 0, sizeof ib);
    int popped = 0, enemies = 0;
    for (int t = 0; t < GAME_TICK_RATE * 90; t++) {
        demo_bot_input(&a, &ia, (Uint64)t);
        demo_bot_input(&b, &ib, (Uint64)t);
        world_update(&a, &ia, GAME_TICK_DT);
        world_update(&b, &ib, GAME_TICK_DT);
        event_bus_dispatch(&bus, &a.events);
        for (int i = 0; i < a.events.count; i++) enemies += a.events.items[i].type == EVT_ENEMY_SHOT;
        while (achievements_pop_unlocked(&ach) >= 0) popped++;
    }
    CHECK(a.score == b.score && a.wave == b.wave && a.lives == b.lives && a.player.body.pos.x == b.player.body.pos.x);
    CHECK(enemies > 20 && stats.value[STAT_ENEMIES] == enemies && stats.value[STAT_GAMES] >= 1 && stats.value[STAT_TOTAL_SCORE] > 0);
    CHECK(achievements_find(&ach, "first_steps") == 0 && ach.unlocked[0]);
    int first = achievements_find(&ach, "first_blood");
    CHECK(first >= 0 && ach.unlocked[first] && popped == achievements_unlocked_count(&ach));
    CHECK(a.events.dropped == 0);
}

static void test_settings_and_unlocks(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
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
    GameSetup heavy = { .mode = MODE_CLASSIC, .difficulty = DIFFICULTY_NORMAL, .seed = 1, .ship = SHIP_HEAVY };
    world_start(&w, &heavy);
    CHECK(world_shot_limit(&w) == tune.player_shots + tune.ship_extra_shots[SHIP_HEAVY] && world_shot_limit(&w) <= SHOT_MAX);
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
    CHECK(drawable(weapon_name(WEAPON_SPREAD)) && drawable(weapon_name(WEAPON_RAPID)) && weapon_name(WEAPON_PLAIN)[0] == '\0');
}

int main(void)
{
    printf("test_arena\n");
    test_start_and_gravity();
    test_walking_and_jumping();
    test_shooting();
    test_enemies();
    test_waves();
    test_pickups();
    test_bot_session();
    test_settings_and_unlocks();
    test_words();
    return test_finish();
}
