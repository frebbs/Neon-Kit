/* =============================================================================
 * core/app_dev.c: Debug builds only: open the game straight into a scene
 *
 * Environment variables, read once at start-up (app_init calls
 * app_dev_scene), so a scene can be looked at by eye or saved with
 * NEON_SNAP (core/snap.h) without driving the menus:
 *
 *   NEON_SCENE=play      straight into a game (the saved mode, difficulty, craft)
 *   NEON_SCENE=bot       the attract-mode demo: the bot plays
 *   NEON_SCENE=launch    the launch screen
 *   NEON_SCENE=achievements   the achievements (NEON_STATS=1: the stats page)
 *   NEON_SCENE=howto     HOW TO PLAY
 *   NEON_SCENE=scores    the high-score tables (NEON_MODE picks which mode's)
 *   NEON_MODE=endless    (with play or bot) that mode: classic, endless or daily
 *   NEON_WAVE=5          (with a scene) start at that wave
 *   NEON_MODIFIER=dark   (with a scene) that grove modifier: dark, overgrowth,
 *                        swarm, brittle or frenzy (SWARM shows from the next
 *                        wave, so NEON_WAVE is applied after it)
 *   NEON_GIFTS=7         the capsule cheat that many times, and four Elites
 *   NEON_GIFTS=upgrade   straight to CHOOSE 1 OF 3
 *
 * Everything here is a cheat, so such a run never counts. Moved out of
 * app.c at M10 (it was near its size limit). The whole file is empty in a
 * Release build (NDEBUG).
 * ============================================================================= */

#include "core/app.h"

#ifndef NDEBUG

#include <SDL3/SDL.h>
#include "core/config.h"
#include "states/state.h"

/* NEON_GIFTS: the rewards on screen without waiting for a drop. */
static void dev_scene_rewards(App *app)
{
    const char *gifts = SDL_getenv("NEON_GIFTS");   /* borrowed: owned by the environment */
    World *w = &app->world;
    if (gifts == NULL) return;
    if (SDL_strcmp(gifts, "upgrade") == 0) {
        Input none;                                 /* nothing pressed (and no gamepads: it owns nothing) */
        SDL_memset(&none, 0, sizeof none);
        world_cheat_to_guardian(w);
        world_cheat_clear_wave(w);                  /* the guardian, gone: the next ticks start the Harvest Run */
        for (int t = 0; t < 3; t++) world_update(w, &none, GAME_TICK_DT);
        world_cheat_clear_wave(w);                  /* ...and this ends it */
        world_update(w, &none, GAME_TICK_DT);
        return;
    }
    for (int i = 0; i < SDL_atoi(gifts); i++) world_cheat_capsule(w);
    w->cheat_creature = 7;                          /* the creature cheat's Elites: moth, Sower, Wisp, Weaver */
    for (int i = 0; i < 4; i++) world_cheat_spawn_creature(w);
}

/* NEON_MODE: the game or demo that has just been started, started again in
 * that mode (the settings are left alone, so nothing is saved). */
static void dev_scene_mode(App *app)
{
    const char *want = SDL_getenv("NEON_MODE");
    if (want == NULL) return;
    for (int m = 0; m < MODE_COUNT; m++) {
        if (SDL_strcasecmp(want, game_mode_name((GameMode)m)) != 0) continue;
        GameSetup setup = app->world.setup;   /* a copy: world_start wipes the World it is in */
        setup.mode = (GameMode)m;
        if (m == MODE_DAILY) setup.seed = waves_daily_seed(app_today());
        world_start(&app->world, &setup);
        app->world.hi_score = scores_best(&app->scores, app->world.mode, app->world.difficulty);
        app_apply_settings(app);
        app_dispatch_events(app);
        return;
    }
    SDL_Log("NEON_MODE=%s: not a mode (classic, endless, daily)", want);
}

/* NEON_MODIFIER: the modifier cheat (F3) pressed until it is that one. */
static void dev_scene_modifier(App *app)
{
    const char *want = SDL_getenv("NEON_MODIFIER");
    if (want == NULL) return;
    for (int m = MOD_NONE + 1; m < MOD_COUNT; m++) {
        /* "dark" matches "DARK GROVE": only as many letters as were given are compared. */
        if (SDL_strncasecmp(want, grove_modifier_name((GroveModifier)m), SDL_strlen(want)) != 0) continue;
        while (app->world.modifier != m) world_cheat_next_modifier(&app->world);
        return;
    }
    SDL_Log("NEON_MODIFIER=%s: not a modifier (dark, overgrowth, swarm, brittle, frenzy)", want);
}

void app_dev_scene(App *app)
{
    const char *scene = SDL_getenv("NEON_SCENE");   /* borrowed: owned by the environment */
    if (scene != NULL && SDL_strcmp(scene, "play") == 0) {
        app_start_game(app);
        state_reset(app, STATE_PLAY);
        dev_scene_mode(app);
    } else if (scene != NULL && SDL_strcmp(scene, "launch") == 0) {
        state_push(app, STATE_LAUNCH);  /* the launch screen (mode, difficulty, craft), over the title */
    } else if (scene != NULL && SDL_strcmp(scene, "achievements") == 0) {
        state_push(app, STATE_ACHIEVEMENTS);   /* the achievements, or the STATS page with NEON_STATS=1 */
        app->screens.achievements.show_stats = SDL_getenv("NEON_STATS") != NULL;
    } else if (scene != NULL && SDL_strcmp(scene, "howto") == 0) {
        state_push(app, STATE_HOWTO);   /* HOW TO PLAY, over the title (NEON_HOWTO_PAGE=3 opens page 4) */
        const char *pg = SDL_getenv("NEON_HOWTO_PAGE");
        if (pg != NULL) app->screens.howto.page = SDL_clamp(SDL_atoi(pg), 0, HOWTO_PAGE_COUNT - 1);
    } else if (scene != NULL && SDL_strcmp(scene, "scores") == 0) {
        app->screens.scores.highlight = -1;
        app->screens.scores.mode = (GameMode)app->save.settings.mode;                 /* as the title opens it: the tables last played */
        app->screens.scores.difficulty = (Difficulty)app->save.settings.difficulty;
        for (int m = 0; m < MODE_COUNT; m++) {       /* NEON_MODE picks the table shown */
            const char *want = SDL_getenv("NEON_MODE");
            if (want != NULL && SDL_strcasecmp(want, game_mode_name((GameMode)m)) == 0) app->screens.scores.mode = (GameMode)m;
        }
        state_push(app, STATE_HISCORES);
    } else if (scene != NULL && SDL_strcmp(scene, "bot") == 0) {
        app_start_demo(app);            /* straight into the attract-mode demo */
        state_reset(app, STATE_DEMO);
        dev_scene_mode(app);
    }
    if (scene != NULL) dev_scene_modifier(app);
    /* NEON_WAVE=5: jump the game to that wave, e.g. to see the guardian. A
     * skipped wave is a cheat, so the run never counts. */
    const char *wave = SDL_getenv("NEON_WAVE");
    if (scene != NULL && wave != NULL) {
        int target = SDL_atoi(wave);
        while (app->world.wave < target && app->world.wave < 999) world_cheat_skip_wave(&app->world);
    }
    if (scene != NULL) dev_scene_rewards(app);
    snap_start(&app->snap, &app->renderer);   /* NEON_SNAP: still frames for checking (core/snap.h) */
}

#else
/* A Release build: nothing. (A .c file must declare something: ISO C
 * forbids an empty translation unit.) */
typedef int app_dev_unused;
#endif
