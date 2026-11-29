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
 *   NEON_SCENE=controls  the controls screen (NEON_CONTROLS_PAD=1: the gamepad page)
 *   NEON_SCENE=settings  the settings screen (with the game's own settings)
 *   NEON_MODE=endless    (with play or bot) that mode: classic, endless or daily
 *   NEON_WAVE=5          (with a scene) start at that wave
 *   NEON_VECTORS=1, NEON_CRT=1, NEON_COLOUR_AID=1   (with NEON_SNAP) the picture with GRAPHICS = VECTOR, the CRT
 *                        filter, the colour aid: for pictures of each, whatever the saved settings say
 *
 * The game's own variables come through its GAME_DEV_SCENE(world, stage)
 * hook (game/game_info.h), called with stage 0 before the NEON_WAVE jump
 * and 1 after it: only when NEON_SCENE is set, unless the game also defines
 * GAME_DEV_SCENE_ALWAYS, when it is called whatever NEON_SCENE says (the
 * World is then the title's, if no scene started a game; the hook can read
 * NEON_SCENE itself). A game that defines GAME_SNAP_READY(world) holds a
 * snapshot run until its moment has come (core/snap.h, snap_wait).
 *
 * Everything here is a cheat, so such a run never counts. The whole file is
 * empty in a Release build (NDEBUG), unless it is configured with
 * -DNEON_MEDIA=ON to record media (NEON_DEV_SCENES, core/app.h).
 * ============================================================================= */

#include "core/app.h"
#include "game/game_info.h"   /* the game's optional hooks (GAME_...) are named there */

#ifdef NEON_DEV_SCENES

#include <SDL3/SDL.h>
#include "core/config.h"
#include "states/state.h"

#ifdef GAME_DEV_SCENE
#ifdef GAME_DEV_SCENE_ALWAYS
#define DEV_GAME_SCENE(scene) true              /* the game's variables are read with or without a scene */
#else
#define DEV_GAME_SCENE(scene) ((scene) != NULL) /* only with NEON_SCENE (the default) */
#endif
#endif

#ifdef GAME_SNAP_READY
/* The game's moment (GAME_SNAP_READY), in the form snap_wait asks it:
 * 'world' is the App's World, handed over as a const void pointer. */
static bool game_snap_ready(const void *world)
{
    return GAME_SNAP_READY((const World *)world);
}
#endif

/* NEON_MODE: the game or demo that has just been started, started again in
 * that mode (the settings are left alone, so nothing is saved). */
static void dev_scene_mode(App *app)
{
    const char *want = SDL_getenv("NEON_MODE");
    if (want == NULL) return;
    for (int m = 0; m < MODE_COUNT; m++) {
        if (!game_mode_offered((GameMode)m) || SDL_strcasecmp(want, game_mode_name((GameMode)m)) != 0) continue;
        GameSetup setup = app->world.setup;   /* a copy: world_start wipes the World it is in */
        setup.mode = (GameMode)m;
        if (m == MODE_DAILY) setup.seed = game_mode_daily_seed(app_today());
        world_start(&app->world, &setup);
#ifdef GAME_READ_STATS
        if (!setup.demo) GAME_READ_STATS(&app->world, &app->stats);   /* as app_start_game does */
#endif
        app->world.hi_score = scores_best(&app->scores, app->world.mode, app->world.difficulty);
        app_apply_settings(app);
        app_dispatch_events(app);
        return;
    }
    SDL_Log("NEON_MODE=%s: not a mode (classic, endless, daily, campaign)", want);
}

/* The picture options of a snapshot run, over the saved settings. Only for
 * an unattended run: it saves nothing, so they never become the player's. */
static void dev_scene_picture(App *app)
{
    if (!app->unattended) return;
    Settings *s = &app->save.settings;
    if (SDL_getenv("NEON_VECTORS") != NULL) s->sprites = false;
    if (SDL_getenv("NEON_CRT") != NULL) s->crt = true;
    if (SDL_getenv("NEON_COLOUR_AID") != NULL) s->colour_aid = true;
    app_apply_settings(app);
}

void app_dev_scene(App *app)
{
    const char *scene = SDL_getenv("NEON_SCENE");   /* borrowed: owned by the environment */
    dev_scene_picture(app);   /* before a game is started: starting one applies the settings again */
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
        if (pg != NULL) app->screens.howto.page = SDL_clamp(SDL_atoi(pg), 0, howto_page_count() - 1);
    } else if (scene != NULL && SDL_strcmp(scene, "controls") == 0) {
        state_push(app, STATE_CONTROLS);   /* the controls screen, over the title */
        app->screens.controls.pad = SDL_getenv("NEON_CONTROLS_PAD") != NULL;
    } else if (scene != NULL && SDL_strcmp(scene, "settings") == 0) {
        state_push(app, STATE_SETTINGS);   /* the settings screen, over the title */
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
#ifdef GAME_DEV_SCENE
    if (DEV_GAME_SCENE(scene)) GAME_DEV_SCENE(&app->world, 0);   /* the game's own NEON_ variables (optional hook): before the wave jump... */
#endif
    /* NEON_WAVE=5: jump the game to that wave. A
     * skipped wave is a cheat, so the run never counts. */
    const char *wave = SDL_getenv("NEON_WAVE");
    if (scene != NULL && wave != NULL) {
        int target = SDL_atoi(wave);
        while (app->world.wave < target && app->world.wave < 999) world_cheat_skip_wave(&app->world);
    }
#ifdef GAME_DEV_SCENE
    if (DEV_GAME_SCENE(scene)) GAME_DEV_SCENE(&app->world, 1);   /* ...and after it */
#endif
    snap_start(&app->snap, &app->renderer);   /* NEON_SNAP: still frames for checking (core/snap.h) */
#ifdef GAME_SNAP_READY
    snap_wait(&app->snap, game_snap_ready, &app->world);   /* held until the game's moment */
#endif
}

#else
/* A Release build: nothing. (A .c file must declare something: ISO C
 * forbids an empty translation unit.) */
typedef int app_dev_unused;
#endif
