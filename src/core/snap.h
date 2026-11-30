/* =============================================================================
 * core/snap.h: still frames of the game itself, for checking by eye
 *
 * Debug builds (and a Release build configured with -DNEON_MEDIA=ON, which
 * keeps the scenes: core/app.h): start the game with
 *
 *   NEON_SNAP=/some/folder/name  NEON_SNAP_AT=3,8,15   (seconds after start)
 *
 * and it saves the frame it rendered at each of those moments as
 * name_<seconds>.raw (1920 x 1080, 4 bytes a pixel, no header; the log prints
 * the byte order), then quits. Convert with ImageMagick, e.g.
 *   magick -size 1920x1080 -depth 8 bgra:name_3.raw name_3.png
 * Combine with NEON_SCENE=bot to watch the demo bot play.
 *
 *   NEON_SNAP_REC=start,seconds   record every frame instead, into name.raw
 *   NEON_SNAP_FPS=25              the recording's frames per second of game
 *                                 time (default 30, SNAP_REC_FPS; 1..120)
 *
 * WAITING FOR THE GAME'S MOMENT: a game that defines GAME_SNAP_READY(world)
 * in game/game_info.h (true when the moment worth filming has come: a boss
 * on screen, a bonus stage begun) holds the clock of a snapshot run until
 * then: NEON_SNAP_AT and NEON_SNAP_REC's start count from the first frame
 * the hook said yes, and nothing is saved before it. core/app_dev.c hands
 * the hook to snap_wait. A moment that never comes is given up after
 * SNAP_WAIT_MAX_SECONDS (logged), and the run goes on from there.
 *
 * WHY not a desktop screenshot: a screenshot tool grabs whatever window is
 * active, which may be someone else's work. This reads the game's own frame
 * from the GPU (renderer_capture_*), so it can only ever see the game; and
 * the window is created unfocusable, so it never takes the keyboard.
 *
 * A snapshot run is UNATTENDED (App.unattended): it reads no keyboard and no
 * gamepad, and writes no save, score, achievement or stats file. So a
 * gamepad lying on the desk cannot steer it, and it cannot change a
 * player's settings.
 *
 * The Snap lives inside the App (App.snap) for the whole program; it owns
 * only the recording's open file (closed by snap_stop). Environment strings
 * are borrowed while reading them; the prefix is copied in.
 *
 * Example (from src/core/app_dev.c and src/core/app.c):
 *     snap_start(&app->snap, &app->renderer);
 *     snap_wait(&app->snap, game_snap_ready, &app->world);   // only a game with GAME_SNAP_READY
 *     // after every rendered frame:
 *     if (!snap_frame(&app->snap, &app->renderer)) app->running = false;
 *     // in app_shutdown:
 *     snap_stop(&app->snap);
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL.h>
#include "render/renderer.h"

/* Sizes: how many NEON_SNAP_AT moments are kept (sizeof Snap.at), and a
 * recording's frame rate. */
enum {
    SNAP_MAX = 32,
    SNAP_REC_FPS = 30,   /* a recording's DEFAULT frames per second of game time: 30 = exactly two 60 Hz ticks a frame */
    SNAP_FPS_MAX = 120,  /* the most NEON_SNAP_FPS may ask for */
    SNAP_WAIT_MAX_SECONDS = 120,   /* how long a run waits for GAME_SNAP_READY before it starts anyway */
};

/* The question a game's moment is asked (snap_wait): true when it has come.
 * 'ctx' is whatever was handed to snap_wait (the App's World), borrowed. */
typedef bool (*SnapReadyFn)(const void *ctx);

/* The snapshot run's state, embedded in the App. All zero (active false)
 * unless snap_start found NEON_SNAP and could switch the capture on. */
typedef struct Snap {
    bool   active;
    /* RECORDING (NEON_SNAP_REC=start,seconds): every rendered frame from
     * 'rec_start' for 'rec_seconds' of GAME time goes into <prefix>.raw, frame
     * after frame, with the game's clock FIXED at 1/SNAP_REC_FPS per frame
     * (so the footage is smooth and the same every run). */
    bool          rec;
    float         rec_start, rec_seconds;
    int           rec_fps;        /* NEON_SNAP_FPS, or SNAP_REC_FPS (0 in a zeroed Snap: read as SNAP_REC_FPS) */
    int           rec_frame;      /* frames rendered so far (since the moment, when waiting) */
    SDL_IOStream *rec_out;        /* OWNED: closed when the recording is over (or by snap_stop) */
    float  at[SNAP_MAX];      /* seconds after start, in order */
    int    count, next;       /* moments in 'at', and the next one to save */
    char   prefix[512];       /* NEON_SNAP's value, copied: the files are prefix_<seconds>.raw */
    Uint64 start_ns;
    /* WAITING (snap_wait): no frame counts until ready(ready_ctx) is true. */
    bool        waiting;
    SnapReadyFn ready;
    const void *ready_ctx;    /* BORROWED: must outlive the run (the App's World does) */
    int         wait_frames;  /* frames drawn while waiting (a recording's give-up clock) */
    Uint64      wait_start_ns;
} Snap;

/* True if NEON_SNAP is set (the window should then not take the focus). */
bool snap_requested(void);

/* Reads NEON_SNAP, NEON_SNAP_AT, NEON_SNAP_REC and NEON_SNAP_FPS into '*s' (out) and
 * switches the capture of 'r' (borrowed) on. Leaves 'active' false (and
 * logs why) if it can't. Called once, by app_dev_scene. */
void snap_start(Snap *s, Renderer *r);

/* Call after every rendered frame. Saves the frame if a moment has come
 * (or, when recording, appends it to the file). Returns false once every
 * moment has been saved or the recording is over: time to quit. Returns
 * true (and does nothing) when no snapshot run is active. */
bool snap_frame(Snap *s, Renderer *r);

/* NEON_SNAP_FPS's text as a frame rate: a whole number from 1 to
 * SNAP_FPS_MAX, or SNAP_REC_FPS when 'text' is NULL or anything else (a
 * wrong value is logged). Pure apart from the log: tested headless. */
int snap_parse_fps(const char *text);

/* Holds an active run (does nothing to an inactive one) until 'ready(ctx)'
 * returns true, asked after every rendered frame by snap_frame; the frame
 * it first says yes on is the run's first (time 0). 'ctx' is borrowed and
 * must outlive the run. Called once, after snap_start, by app_dev_scene
 * when the game defines GAME_SNAP_READY. */
void snap_wait(Snap *s, SnapReadyFn ready, const void *ctx);

/* True while a run is held by snap_wait and its moment has not come. */
bool snap_waiting(const Snap *s);

/* Seconds of game time one frame lasts while RECORDING (1 / the frame rate),
 * or 0 when not: the main loop then uses real time as usual. */
float snap_fixed_step(const Snap *s);

/* Closes the recording's file (safe if there is none). */
void snap_stop(Snap *s);
