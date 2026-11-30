/* =============================================================================
 * core/app.h: the application object (window, GPU device, main loop)
 *
 * A ".h" header file is the PUBLIC face of a module. It declares what exists
 * (types and function signatures) so other .c files can use them. The actual
 * code lives in app.c. Anything not declared here stays private to app.c.
 *
 * Every game on the engine runs inside ONE App: main.c makes it on its stack,
 * app_init fills it, app_run loops until 'running' turns false, and
 * app_shutdown releases what app_init made, in reverse order. The App OWNS
 * its window, GPU device, renderer, audio, World and the rest; the screens in
 * states/ borrow it through 'App *' and call the services declared below. A
 * game never makes an App itself: it supplies the headers included below
 * (game/world.h and friends) and the engine builds the App around them.
 *
 * Example (from src/main.c):
 *     App app;
 *     if (!app_init(&app, GAME_WINDOW_NAME)) {
 *         return startup_report();
 *     }
 *     app_run(&app);
 *     app_shutdown(&app);
 * ============================================================================= */

/* An "include guard". If two files both #include "app.h", the compiler would
 * otherwise see these declarations twice and complain. #pragma once tells it
 * to read this file only once per .c file. */
#pragma once

#include <stdbool.h>   /* gives us the 'bool' type with 'true' and 'false' */
#include <SDL3/SDL.h>

#include "input/input.h"
#include "render/renderer.h"
/* The headers the GAME supplies to the App (the kit finds them in the
 * game's folder, one of NEON_GAMES in CMakeLists.txt): */
#include "game/world.h"      /* the play session: its rules and drawing */
#include "render/art.h"      /* the game's images, listed in its game/art.def */
#include "game/backdrop.h"   /* the menus' moving backdrop */
#include "game/demo_bot.h"   /* the scripted player of the attract mode */
#include "systems/save.h"
#include "states/state.h"
#include "ui/menu.h"
#include "audio/audio.h"
#include "audio/music_stream.h"   /* MusicId: every music track, and the loader thread */
#include "core/events.h"
#include "core/snap.h"
#include "core/bench.h"
#include "core/pacing.h"      /* Pacer: the frame-rate cap */
#include "ui/perf_overlay.h"  /* PerfOverlay: F12 */
#include "systems/achievements.h"
#include "systems/stats.h"
#include "ui/toast.h"
#include "states/screens.h"
#include "systems/scores.h"

/* A 'struct' groups related variables into one type.
 *
 * Notice that 'window' and 'gpu' are POINTERS (the '*'). SDL creates those
 * objects internally and only hands us their address. We never see inside
 * them. We just pass the pointer back to SDL functions. This is called an
 * "opaque handle", and it's a very common C pattern.
 *
 * 'renderer', 'input' and 'world' are NOT pointers. They are whole structs
 * embedded inside App, so App's memory contains them directly. */
typedef struct App {
    SDL_Window    *window;   /* the OS window; we must destroy it         */
    SDL_GPUDevice *gpu;      /* the GPU device (Vulkan underneath)        */
    Renderer       renderer;
    Input          input;
    World          world;
    Art            art;      /* generated sprites/background (GPU textures) */
    Audio          audio;    /* sound mixer; silent if no audio device */
    MusicStream    music_stream;   /* loads music tracks when they are wanted (OWNS a worker thread; audio/music_stream.h) */
    bool           running;  /* the main loop keeps going while this is true */

    /* Settings and hi-scores, loaded at start-up and written when they
     * change. save_path is empty if SDL has no pref path (nothing is saved). */
    SaveData       save;
    char           save_path[1024];
    bool           fullscreen_applied;   /* the fullscreen state the window is in */
    SDL_DisplayID  display;              /* monitor chosen with NEON_DISPLAY, 0 = the desktop's choice */
    bool           dev_immortal;         /* F9 dev cheat (Debug builds only); survives new games */
    int            dev_speed;            /* F4: index into the cheat speeds (0 = normal) */
    int            dev_tick_carry;       /* half-ticks owed by the speed cheat */
    bool           dev_help;             /* F1: the cheat list is showing */
    bool           dev_unlock_all;       /* F8 on the launch screen: every craft open for this session (a game in an unearned one is cheated) */
    bool           unattended;           /* a snapshot run (NEON_SNAP) or a benchmark (NEON_BENCH): it plays by itself, so it reads no keyboard or gamepad and writes no player files */
    bool           mouse_captured;       /* the pointer is captured for mouse-look (GAME_MOUSE_LOOK) */
    Snap           snap;                 /* NEON_SNAP still frames (Debug builds; core/snap.h) */
    Bench          bench;                /* NEON_BENCH=1: the benchmark mode (core/bench.h) */
    Pacer          pacer;                /* the frame-rate cap and vsync (core/pacing.h); off in an unattended run */
    PerfOverlay    perf;                 /* the performance overlay (ui/perf_overlay.h) */

    /* The event bus: after every tick the World's events go to these
     * listeners (sounds, achievements). It holds BORROWED pointers to
     * app->audio and app->achievements, which live as long as App does. */
    EventBus       bus;
    Achievements   achievements;              /* definitions + progress */
    char           achievements_path[1024];   /* progress file; empty = not saved */
    Toast          toast;                     /* "ACHIEVEMENT UNLOCKED" popup */
    Stats          stats;                     /* M10: lifetime statistics (a bus listener too) */
    char           stats_path[1024];          /* stats.cfg; empty = not saved */
    Scores         scores;                    /* M13: the top-10 tables (scores.cfg) */
    char           scores_path[1024];         /* empty = not saved */
    Uint64         progress_retry_ns;         /* M14: after a failed write, don't try again before this (SDL_GetTicksNS) */

    /* Screens. The stack of what's showing, and each screen's own data
     * (states/screens.h, M13: was loose fields here, TD-019). The data lives
     * here, not in the screen, so a screen keeps its selection when it's
     * covered and uncovered again. */
    StateStack     states;
    Screens        screens;
    bool           show_stats;             /* M10: the achievements screen shows the STATS page */
    float          ui_time;   /* seconds since start, for menu animations */
    Uint64         ui_ticks;  /* ticks since start, for the menu backdrop  */

    /* Frame-rate counter, shown in the window title. */
    Uint64 fps_timer_ns;
    int    fps_frames;
} App;

/* Function declarations ("prototypes").
 *
 * Every function takes 'App *app': a pointer to an App that the CALLER owns.
 * Passing a pointer (8 bytes) instead of the whole struct means:
 *   1. no copy is made, and
 *   2. the function can MODIFY the caller's App (e.g. set app->running = false).
 * If we passed 'App app' by value, the function would get a private copy and
 * its changes would vanish when it returned.
 *
 * app_init: opens the window and GPU, loads the save, art, sounds and the
 * World, and pushes the first screen; 'title' (borrowed) is the window's
 * title. Returns false on failure, with the reason recorded for
 * startup_report (core/startup.h). app_run: the main loop, returns once
 * app->running is false. app_shutdown: saves what changed and frees
 * everything app_init made. */
bool app_init(App *app, const char *title);
void app_run(App *app);
void app_shutdown(App *app);

/* ---- Services for the screens in states/ ----------------------------- */

/* Pushes app->save.settings into the renderer, art, audio, world and
 * window. Call after changing a setting. */
void app_apply_settings(App *app);

/* Writes app->save to disk (does nothing without a save path). */
void app_save(App *app);

/* Starts a new game in app->world with the mode, difficulty and craft in
 * app->save.settings (a mode the game does not offer falls back to Classic,
 * a locked craft to the first). Daily games are seeded from today's date,
 * the others from the clock. Dispatches the World's first events. */
void app_start_game(App *app);

/* Whether craft 'ship' may be flown: earned (in the save file, or through
 * the game's GAME_SHIP_ACHIEVEMENT hook), or opened for this session by the
 * F8 dev cheat. app_ship_earned asks only the first. The first craft
 * (SHIP_BALANCED) is always earned; an out-of-range one never is. */
bool app_ship_unlocked(const App *app, ShipType ship);
bool app_ship_earned(const App *app, ShipType ship);

/* The track a game in this state should play ('w' is only read): the
 * first the game's GAME_MUSIC_WANTED hook lists, or MUSIC_GAME without one. A track that isn't loaded yet
 * (audio/music_stream.h) simply starts a moment later: app_play_music
 * keeps the one before until it is there. */
MusicId app_music_for_world(const World *w);
/* The tracks that World needs now or soon, most urgent first, into want[]
 * (an OUT array the caller owns, room for 5: the [5] is documentation only,
 * since an array parameter is really a pointer); returns how many. For the
 * music loader. */
int app_music_wanted(const World *w, MusicId want[5]);

/* Starts a demo game (attract mode) in app->world for the scripted player:
 * Endless on Normal, the next of a few fixed seeds, nothing saved. */
void app_start_demo(App *app);

/* Writes the score tables, achievement progress and stats if they changed.
 * Cheap and safe to call every tick: it only writes files when something
 * changed. */
void app_record_progress(App *app);

/* Today's date as yyyymmdd: the Daily's day. In UTC, the same for
 * everyone, unless the game defines GAME_DAILY_LOCAL_DAY (then the player's
 * own date: core/game_mode.h). Defined in core/app_hooks.c. */
int app_today(void);

/* Calls the game's GAME_STARTED_UP hook, if it names one, with its save
 * folder (a path ending in '/', borrowed for the call), or with NULL when
 * 'unattended' (a snapshot run, a benchmark, a --check: no player file is
 * written) or SDL gives no folder. app_init calls it once, after the window
 * and before any save, score, stats or achievement file is read, so files the
 * game brings over are read as its own. Does nothing without the hook.
 * Defined in core/app_hooks.c. */
void app_started_up(bool unattended);

/* NEON_DEV_SCENES: the scenes below are compiled in. Every Debug build has
 * them (NDEBUG is not defined); a Release build only when it is configured
 * with -DNEON_MEDIA=ON, to record a game's media at full speed
 * (tools/capture_media.py). A build for players never has them. */
#if !defined(NDEBUG) || defined(NEON_MEDIA)
#define NEON_DEV_SCENES 1
#endif

#ifdef NEON_DEV_SCENES
/* Debug builds (core/app_dev.c): the NEON_SCENE / NEON_WAVE / NEON_MODE
 * environment variables open the game straight into a scene, for checking
 * by eye or by NEON_SNAP. Called once by app_init. */
void app_dev_scene(App *app);
#endif

/* M13: the place (0 = first) the game that just ended takes in its top-10
 * table, or -1 if it doesn't make it (or doesn't count: cheats, slowed
 * speed, the demo). */
int app_score_rank(const App *app);

/* M13: puts the game that just ended into its table under 'initials' and
 * saves the tables. Returns its place, or -1. */
int app_submit_score(App *app, const char *initials);

/* Hands the World's events from the last update to every listener on the
 * bus, then shows a toast (and saves) for each newly unlocked achievement.
 * Call after every world_update / world_init. */
void app_dispatch_events(App *app);

/* Plays a user-interface sound in the centre. */
void app_ui_sound(App *app, SfxId id);

/* Switches music (does nothing if that track is already playing). */
void app_play_music(App *app, MusicId id);

/* Asks the main loop to stop (app->running = false, and a log line): the
 * game quits after the current frame. Used by the title's QUIT and by the
 * benchmark when its last scene is done. */
void app_quit(App *app);

/* Whether the window losing the focus pauses the game: only in play, and
 * never in an unattended run (a snapshot or a benchmark: its window never
 * takes the focus, and a pause would hide the scene). Engine 0.28. */
bool app_pauses_on_focus_loss(bool unattended, StateId top);
