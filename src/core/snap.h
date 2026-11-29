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
 * WHY not a desktop screenshot: a screenshot tool grabs whatever window is
 * active, which may be someone else's work. This reads the game's own frame
 * from the GPU (renderer_capture_*), so it can only ever see the game; and
 * the window is created unfocusable, so it never takes the keyboard.
 *
 * A snapshot run is UNATTENDED (App.unattended): it reads no keyboard and no
 * gamepad, and writes no save, score, achievement or stats file. So a
 * gamepad lying on the desk cannot steer it, and it cannot change a
 * player's settings.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL.h>
#include "render/renderer.h"

enum {
    SNAP_MAX = 32,
    SNAP_REC_FPS = 30,   /* a recording's frames per second of game time: 30 = exactly two 60 Hz ticks a frame */
};

typedef struct Snap {
    bool   active;
    /* RECORDING (NEON_SNAP_REC=start,seconds): every rendered frame from
     * 'rec_start' for 'rec_seconds' of GAME time goes into <prefix>.raw, frame
     * after frame, with the game's clock FIXED at 1/SNAP_REC_FPS per frame
     * (so the footage is smooth and the same every run). */
    bool          rec;
    float         rec_start, rec_seconds;
    int           rec_frame;      /* frames rendered so far */
    SDL_IOStream *rec_out;        /* OWNED: closed when the recording is over (or by snap_stop) */
    float  at[SNAP_MAX];      /* seconds after start, in order */
    int    count, next;
    char   prefix[512];
    Uint64 start_ns;
} Snap;

/* True if NEON_SNAP is set (the window should then not take the focus). */
bool snap_requested(void);

/* Reads the environment and switches the renderer's capture on. Leaves
 * 'active' false (and logs why) if it can't. */
void snap_start(Snap *s, Renderer *r);

/* Call after every rendered frame. Saves the frame if a moment has come.
 * Returns false once every moment has been saved: time to quit. */
bool snap_frame(Snap *s, Renderer *r);

/* Seconds of game time one frame lasts while RECORDING (1 / SNAP_REC_FPS),
 * or 0 when not: the main loop then uses real time as usual. */
float snap_fixed_step(const Snap *s);

/* Closes the recording's file (safe if there is none). */
void snap_stop(Snap *s);
