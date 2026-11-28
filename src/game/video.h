/* =============================================================================
 * game/video.h: the video loops (living groves step 4)
 *
 * The game ships NO video decoder. A short clip made with ComfyUI's video
 * model is cut into frames at asset time (tools/video_to_atlas.py) and the
 * frames are packed into ONE image, an ATLAS: a grid of equal cells, frame 0
 * top-left, then along the row, then the next row. Next to it is a one-line
 * text file with the grid: "<cols> <rows> <frames> <fps> <frame_w> <frame_h>".
 * Playing a clip is then just drawing one cell of the picture at a time, and
 * the cell is chosen from a clock, so (like the backdrop's lights) a clip
 * needs no state of its own and the rules never see it.
 *
 * There are 16 clips: the title's loop, a LOOP over each grove's painted
 * backdrop, a short INTRO played once when a grove begins, and a short
 * ENTRANCE played once when its guardian arrives. They are STREAMED like the
 * grove's images (game/art.h): an atlas is about 16 MB on the GPU, so only
 * the ones needed now are kept.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/math.h"
#include "render/renderer.h"

/* The clips, in this order. A grove's clips are found with the helpers
 * below (grove and guardian numbers are the same: grove 0 is Glasswood and
 * the Lattice Wyrm, grove 4 Duskheart and the Blight Heart). */
enum {
    VIDEO_TITLE,
    VIDEO_BACKDROP_FIRST,                          /* five loops, one per grove */
    VIDEO_INTRO_FIRST = VIDEO_BACKDROP_FIRST + 5,  /* five intros */
    VIDEO_BOSS_FIRST  = VIDEO_INTRO_FIRST + 5,     /* five entrances */
    VIDEO_COUNT       = VIDEO_BOSS_FIRST + 5
};

#define VIDEO_BACKDROP(grove) (VIDEO_BACKDROP_FIRST + (grove))
#define VIDEO_INTRO(grove)    (VIDEO_INTRO_FIRST + (grove))
#define VIDEO_BOSS(grove)     (VIDEO_BOSS_FIRST + (grove))

/* The contents of a clip's text file. 'frames' may be fewer than cols x rows
 * (the last row can have empty cells). Zero everywhere = not loaded. */
typedef struct VideoInfo {
    int cols, rows, frames;
    int fps;
    int frame_w, frame_h;
} VideoInfo;

/* "6 8 48 12 384 216" -> *out. False (and *out zeroed) if it is not six
 * positive numbers, or the frames don't fit the grid. Pure: tested. */
bool video_info_parse(VideoInfo *out, const char *text);

/* The file stem of clip 'id' ("backdrop_glasswood"): the atlas is
 * assets/video/<stem>.png and its grid assets/video/<stem>.txt. NULL if out of range. */
const char *video_name(int id);

/* Which frame to show 'seconds' into a clip, and how far (0..1) it has
 * moved on towards the next one, so the picture can be blended between the
 * 12 fps frames and move smoothly at 60 Hz. A LOOP wraps round; a clip that
 * plays once stops on its last frame. Pure: tested. */
int video_frame_at(const VideoInfo *info, float seconds, bool loop, float *blend);

/* How long a clip lasts, seconds (0 if not loaded). */
float video_length(const VideoInfo *info);

typedef struct Art Art;   /* game/art.h */

/* Draws clip 'id' 'seconds' into it over the rectangle (centre, w x h),
 * blending between frames. 'tint' scales its colour and alpha, so
 * color_with_alpha(WHITE, 0.4f) lays it over what is there at 40 %.
 * Draws nothing until the atlas has streamed in (it then fades in). */
void video_draw(Renderer *r, const Art *art, int id, float seconds, bool loop, Vec2 centre, float w, float h, Color tint);

/* True once clip 'id' has arrived on the GPU and can be drawn. */
bool video_loaded(const Art *art, int id);
