/* =============================================================================
 * core/bench.h: the benchmark mode
 *
 * Start a game with the environment variable NEON_BENCH=1 and it measures
 * itself instead of waiting for a player: fullscreen at native resolution,
 * vsync OFF (so a frame takes as long as it really costs, not 1/60 s), and a
 * list of SCENES, each the title screen or a game the demo bot plays. Each
 * scene warms up for 3 seconds, then is measured for 12 (NEON_BENCH_SECONDS=n
 * measures n instead; NEON_BENCH_WINDOW=1 stays in a window); the report goes
 * to the log (stderr) and the game quits by itself. Like a snapshot run it is UNATTENDED: it reads no keyboard or
 * gamepad and writes no player files, so the settings it switches for itself
 * never become the player's.
 *
 * THE SCENES ARE THE GAME'S, if it names two functions of its own in
 * game/game_info.h:
 *     #define GAME_BENCH_SCENES my_bench_scenes   const BenchScene *(int *count)
 *     #define GAME_BENCH_FRAME  my_bench_frame    void (World *w, int scene, double seconds)
 * The first returns its table of scenes (its heaviest wave, its busiest
 * boss...). The second is optional and is called once a frame while a scene
 * runs, with the scene's index and the frame's length: for whatever keeps a
 * scene heavy (hold a boss in its last phase, fill the particle pool). A game
 * with neither gets a default list: the title, the demo, and the demo again
 * with glow off, CRT on, vector graphics and RENDER 1080P.
 *
 * Measured per scene:
 *   frame time   average, percentiles (50/95/99 %) and the worst frame
 *   update       the fixed ticks this frame (game rules, input, events)
 *   draw         building the vertex batch (all the *_draw functions)
 *   submit       renderer_end_frame: upload, wait for a swapchain image,
 *                record the GPU passes. A big "submit" with a small
 *                update + draw means the GPU (or the display) is the limit.
 *   peaks        vertices and draw runs per frame (vs the renderer's fixed limits)
 *
 * No allocation: the frame times go into a fixed histogram (0.02 ms bins).
 * The Bench lives inside the App (App.bench), so it lasts as long as the
 * program; the scene table is static and never freed.
 *
 * Example (from src/core/app.c, the main loop):
 *     app->unattended = snap_requested() || bench_requested() || startup_check_requested();
 *     if (bench_requested()) bench_start(app);
 *     // ... once per rendered frame, after filling app->bench.now:
 *     app->bench.now.frame_ms = (double)(now_ns - last_frame_ns) / 1e6;
 *     bench_frame(app);
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL.h>
#include "core/difficulty.h"
#include "core/game_mode.h"

/* A forward declaration: says "struct App exists" without its fields, which
 * is enough for the 'struct App *' parameters below. */
struct App;   /* app.h includes this file, so only a forward declaration here */

/* One scene: what to show and with which picture options. */
typedef struct BenchScene {
    const char *name;         /* for the report */
    bool        title;        /* the title screen; false: a game the demo bot plays, as below */
    GameMode    mode;
    Difficulty  difficulty;
    int         wave;         /* skipped ahead to this wave (0 or 1: the start) */
    bool        no_bloom;     /* GLOW off */
    bool        crt;          /* the CRT filter on */
    bool        vectors;      /* GRAPHICS = VECTOR */
    bool        render_1080;  /* RENDER = 1080P (the others run NATIVE) */
} BenchScene;

/* The histogram's size: sizeof(BenchStats) grows with it (4 bytes a bin). */
enum {
    BENCH_BINS = 2500,   /* 0.02 ms each: 0 .. 50 ms; slower frames go in the last bin */
};

/* What one frame cost, in milliseconds. */
typedef struct BenchFrame {
    double frame_ms;    /* start of this frame to the start of the next */
    double update_ms;
    double draw_ms;
    double submit_ms;
    int    ticks;       /* game ticks run in this frame (often 0 at high frame rates) */
} BenchFrame;

/* One scene's numbers. Plain data with no pointers: SDL_zero resets it. */
typedef struct BenchStats {
    Uint32 hist[BENCH_BINS];
    Uint64 frames;
    double frame_sum, frame_max;
    double update_sum, draw_sum, submit_sum;
    double update_max, draw_max, submit_max;
    Uint64 ticks;           /* game ticks run while measuring (update_sum is their total) */
    Uint32 max_vertices, max_runs;
} BenchStats;

/* The benchmark's state, embedded in the App (App.bench). All zero (active
 * false) unless bench_start ran. */
typedef struct Bench {
    bool       active;          /* NEON_BENCH was set */
    int        scene;           /* index into the scene table */
    double     scene_time;      /* real seconds spent in this scene */
    double     measure_seconds; /* how long each scene is measured */
    BenchFrame now;             /* the frame being timed: the main loop fills it in piece by piece */
    BenchStats stats;           /* this scene's numbers (reset at each scene) */
} Bench;

/* True if NEON_BENCH is set in the environment (to anything but 0). */
bool bench_requested(void);

/* True for a benchmark asked to stay in a window (NEON_BENCH_WINDOW): its
 * window, like a snapshot run's, should not take the keyboard. */
bool bench_in_window(void);

/* Switches the App to benchmark settings (fullscreen unless
 * NEON_BENCH_WINDOW, native resolution, full speed, vsync off when the window
 * allows), reads NEON_BENCH_SECONDS and sets up the first scene. Call at the
 * end of app_init; 'app' is borrowed. */
void bench_start(struct App *app);

/* Records the finished frame app->bench.now and moves through the scenes;
 * quits the game after the last one. Call once per rendered frame. Does
 * nothing when no benchmark runs. */
void bench_frame(struct App *app);

/* The scenes a benchmark of this game runs (the game's GAME_BENCH_SCENES, or
 * the default list), and how many through '*count' (an OUT parameter). A
 * static table: never free it. */
const BenchScene *bench_scenes(int *count);

/* The arithmetic, apart from the App so the tests can check it: add one
 * frame (and that frame's vertex and draw-run counts) to 's'; the time below
 * which 'pct' percent of the frames fell (the middle of its histogram bin). */
void   bench_stats_add(BenchStats *s, const BenchFrame *f, Uint32 vertices, Uint32 runs);
double bench_stats_percentile(const BenchStats *s, double pct);
