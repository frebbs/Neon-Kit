/* =============================================================================
 * ui/perf_overlay.h: the performance overlay (F12, or SETTINGS: PERFORMANCE)
 *
 * A small panel in the top-left corner, over everything, in every build:
 *   FPS, the frame's average and 99th-percentile time over the last second;
 *   the CPU's own time a frame (update + draw + submit, less the waits), the
 *   wait for a swapchain image and the pacer's sleep (core/pacing.h);
 *   the GPU's own time a frame, when NEON_PERF_GPU=1 asks for it (below);
 *   the cap and how it is kept (present mode, timer), the display's rate;
 *   the lit depth pass's vertices, mesh instances and lights, when one ran
 *   (RendererStats, render/renderer.h);
 *   the GPU memory line (filled by the GPU memory ledger once it is wired in:
 *   see perf_gpu_memory_line in perf_overlay.c);
 *   up to PERF_GAME_LINES lines of the game's own (the optional hook below);
 *   and a graph of the last PERF_GRAPH_FRAMES frame times, with 16.7 ms and
 *   the cap's period marked.
 *
 * COST: recording a frame is a few stores into a ring; the numbers and the
 * text are worked out twice a second, not every frame; drawing is the text
 * and one bar a frame through the 2D batch. Nothing is allocated: the
 * PerfOverlay is a plain struct inside the App.
 *
 * THE GAME'S LINES (optional hook, game/game_info.h):
 *     #define GAME_PERF_LINES my_perf_lines
 *     int my_perf_lines(const World *w, char lines[][PERF_LINE_LEN], int max);
 * writes up to 'max' lines ('lines' is the overlay's own array, BORROWED for
 * the call; each line at most PERF_LINE_LEN - 1 characters: snprintf cuts)
 * and returns how many; about 46 characters fit the panel's width. Called
 * twice a second while the overlay shows, never otherwise. The font has capitals, digits and - + . : / % !; other
 * characters are drawn as spaces.
 *
 * Environment: NEON_PERF=1 shows the overlay from the start (any build, a
 * snapshot run too: to look at it in a saved frame); NEON_PERF_LOG=1 also
 * writes the summary line to the log once a second; NEON_PERF_GPU=1 times
 * the GPU: each frame waits for its GPU work to finish right after it is
 * submitted (a fence: render/renderer.h, RendererTiming, "serial"), because
 * SDL3's GPU API has no timestamp queries. CPU and GPU then no longer
 * overlap, so the fps is lower than in normal play: a measuring mode, not
 * the default. Without it the GPU line says it is not timed, and the
 * swapchain wait is the hint (a long wait: the GPU or the display is the
 * slower one).
 *
 * Example (from src/core/app.c):
 *     perf_overlay_record(&app->perf, f->frame_ms, cpu_ms, wait, app->pacer.wait_ms, app->renderer.timing.gpu_ms);
 *     ...
 *     if (app->perf.shown) perf_overlay_draw(&app->perf, &app->renderer, &app->pacer, &app->world);
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/pacing.h"
#include "render/renderer.h"
#include "game/world.h"   /* World: handed to the game's GAME_PERF_LINES */

enum {
    PERF_HISTORY      = 1024,   /* frames kept: a second of them up to 1024 fps */
    PERF_GRAPH_FRAMES = 240,    /* frames drawn in the graph */
    PERF_LINE_LEN     = 96,     /* one line of text, with its '\0' */
    PERF_GAME_LINES   = 3,      /* lines a game may add */
    PERF_LINES        = 7 + PERF_GAME_LINES,
};

/* One frame, as the App measured it (milliseconds). */
typedef struct PerfSample {
    float frame_ms;   /* start of the frame before to the start of this one */
    float cpu_ms;     /* update + draw + submit, less the swapchain wait */
    float wait_ms;    /* waiting for a swapchain image (the GPU or the display) */
    float pace_ms;    /* the pacer's sleep for the cap */
    float gpu_ms;     /* the GPU's time, submit to done (NEON_PERF_GPU); below 0: not measured */
} PerfSample;

/* What the last second came to. */
typedef struct PerfSummary {
    int   frames;     /* frames in the window (at most PERF_HISTORY) */
    float fps;
    float avg_ms, p99_ms, max_ms;
    float cpu_ms, wait_ms, pace_ms;   /* averages */
    float gpu_ms;     /* average of the frames whose GPU time was measured; -1: none was */
} PerfSummary;

typedef struct PerfOverlay {
    bool        shown;        /* drawn this frame (the setting, F12, or NEON_PERF) */
    bool        forced;       /* NEON_PERF: shown whatever the setting says */
    bool        log;          /* NEON_PERF_LOG: the summary in the log every second */
    bool        gpu_timed;    /* NEON_PERF_GPU: the App times the GPU (serial fences) */
    PerfSample  ring[PERF_HISTORY];   /* a RING: 'head' is where the next one goes */
    int         head, count;
    double      since_summary_ms;     /* time since the numbers were last worked out */
    double      since_log_ms;
    bool        text_stale;           /* the summary changed: the lines are formatted again when drawn */
    PerfSummary summary;
    char        lines[PERF_LINES][PERF_LINE_LEN];
    int         line_count;
} PerfOverlay;

/* Starts an empty overlay (hidden unless NEON_PERF is set). */
void perf_overlay_init(PerfOverlay *p);

/* Records one frame; works the summary out again twice a second. 'gpu_ms'
 * below 0: the GPU was not timed this frame. */
void perf_overlay_record(PerfOverlay *p, double frame_ms, double cpu_ms, double wait_ms, double pace_ms, double gpu_ms);

/* The summary of the newest frames covering 'window_ms' (or all 'count'
 * of them if they cover less), from a ring of 'capacity' samples whose next
 * free place is 'head'. Pure (the tests call it). p99 is the frame time
 * that 99 % of those frames were at or under. */
PerfSummary perf_overlay_summarise(const PerfSample *ring, int capacity, int head, int count, double window_ms);

/* Draws the panel over everything drawn so far this frame (call it last,
 * after the screens and the toast). 'pacer' and 'world' are only read. */
void perf_overlay_draw(PerfOverlay *p, Renderer *r, const Pacer *pacer, const World *world);
