/* =============================================================================
 * game/video.c: playing a video atlas (see video.h)
 * ============================================================================= */

#include "game/video.h"

#include <SDL3/SDL.h>
#include "game/art.h"
#include "game/grove.h"

bool video_info_parse(VideoInfo *out, const char *text)
{
    SDL_memset(out, 0, sizeof *out);
    int v[6] = { 0 };
    const char *p = text;
    for (int i = 0; i < 6; i++) {
        char *end = NULL;
        long n = SDL_strtol(p, &end, 10);   // 'end' is where the number stopped
        if (end == p || n <= 0 || n > 8192) return false;   /* (small enough that cols * frame_w can not overflow an int) */
        v[i] = (int)n;
        p = end;
    }
    if (v[2] > v[0] * v[1]) return false;   /* more frames than cells */
    *out = (VideoInfo){ v[0], v[1], v[2], v[3], v[4], v[5] };
    return true;
}

const char *video_name(int id)
{
    static const char *const BOSS[5] = { "boss_wyrm", "boss_matriarch", "boss_abyss_lantern", "boss_tanglewood", "boss_blight_heart" };
    static char names[VIDEO_COUNT][40];   /* filled once: the stems built from the groves' file names */
    static bool made = false;
    if (id < 0 || id >= VIDEO_COUNT) return NULL;
    if (!made) {
        SDL_strlcpy(names[VIDEO_TITLE], "title", sizeof names[0]);
        for (int g = 0; g < 5; g++) {
            SDL_snprintf(names[VIDEO_BACKDROP(g)], sizeof names[0], "backdrop_%s", grove_get(g)->file);
            SDL_snprintf(names[VIDEO_INTRO(g)], sizeof names[0], "intro_%s", grove_get(g)->file);
            SDL_strlcpy(names[VIDEO_BOSS(g)], BOSS[g], sizeof names[0]);
        }
        made = true;
    }
    return names[id];
}

float video_length(const VideoInfo *info)
{
    return info->fps > 0 ? (float)info->frames / (float)info->fps : 0.0f;
}

int video_frame_at(const VideoInfo *info, float seconds, bool loop, float *blend)
{
    *blend = 0.0f;
    if (info->frames <= 0 || info->fps <= 0) return 0;
    float pos = SDL_max(seconds, 0.0f) * (float)info->fps;   /* frames in, with a fraction */
    if (loop) {
        pos = SDL_fmodf(pos, (float)info->frames);
        int i = (int)pos;
        *blend = pos - (float)i;
        return SDL_min(i, info->frames - 1);
    }
    if (pos >= (float)(info->frames - 1)) return info->frames - 1;   /* held on the last frame */
    int i = (int)pos;
    *blend = pos - (float)i;
    return i;
}

/* One cell of the atlas, over the rectangle (centre, w, h). The cell's UVs
 * are pulled in by half a texel so the sampler's smoothing never blends in
 * the neighbouring cell's edge. */
static void draw_cell(Renderer *r, const Texture *tex, const VideoInfo *info, int frame, Vec2 centre, float w, float h, Color tint)
{
    const float aw = (float)(info->cols * info->frame_w), ah = (float)(info->rows * info->frame_h);
    const int col = frame % info->cols, row = frame / info->cols;   /* whole-number cell position */
    const float u0 = ((float)(col * info->frame_w) + 0.5f) / aw;
    const float v0 = ((float)(row * info->frame_h) + 0.5f) / ah;
    const float u1 = ((float)((col + 1) * info->frame_w) - 0.5f) / aw;
    const float v1 = ((float)((row + 1) * info->frame_h) - 0.5f) / ah;
    renderer_sprite_region(r, tex, centre, w, h, u0, v0, u1, v1, tint);
}

void video_draw(Renderer *r, const Art *art, int id, float seconds, bool loop, Vec2 centre, float w, float h, Color tint)
{
    if (id < 0 || id >= VIDEO_COUNT || tint.a <= 0.0f) return;
    const ArtId aid = art_video(id);
    const Texture *tex = art_get(art, aid);
    const VideoInfo *info = &art->video[id];
    if (tex == NULL || info->frames <= 0) return;
    tint.a *= art_fade_in(art, aid);   /* a clip that has just arrived fades in */
    float blend;
    int frame = video_frame_at(info, seconds, loop, &blend);
    int next  = (frame + 1) % info->frames;
    /* This frame at full strength, the next one over it by 'blend': a
     * crossfade (premultiplied colours: scaling alpha scales the whole colour). */
    draw_cell(r, tex, info, frame, centre, w, h, tint);
    if (blend > 0.0f) { tint.a *= blend; draw_cell(r, tex, info, next, centre, w, h, tint); }
}

bool video_loaded(const Art *art, int id)
{
    return id >= 0 && id < VIDEO_COUNT && art_get(art, art_video(id)) != NULL && art->video[id].frames > 0;
}
