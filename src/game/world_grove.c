/* =============================================================================
 * game/world_grove.c: the grove behind the field, in depth (living groves
 * steps 1 and 2, DESIGN.md 4)
 *
 * Back to front:
 *   FAR   the grove's painted backdrop, alive: it sways on a slow loop and
 *         the flow shader (flow.frag) curls its mist and makes its glow
 *         patches breathe;
 *   MID   giant trees: a big pair at the screen's edges and a smaller,
 *         dimmer pair further in (further away), breathing through the
 *         flow shader too;
 *   NEAR  tendrils hanging from the top at the edges, each swinging on its
 *         own slow pendulum.
 * Each layer shifts a little AGAINST the Pruner's movement (parallax), the
 * nearer the more, which is what makes them read as depth.
 * When a game enters a new grove, its layers fade in over the last grove's
 * during the first wave's intro.
 *
 * Drawing only: nothing here changes the World. The images are streamed
 * (game/art.h); world_art_wanted tells the streamer which ones to keep.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/tuning.h"
#include "game/video.h"
#include "render/neon.h"   /* color_with_alpha */

static const Color WHITE = { 1.0f, 1.0f, 1.0f, 1.0f };

/* Adds grove 'g's layers to 'want' (up to 'max'). */
static int want_grove(ArtId *want, int n, int max, int g)
{
    for (int l = 0; l < GROVE_LAYER_COUNT && n < max; l++) want[n++] = art_grove(g, (GroveLayer)l);
    return n;
}

/* True while a new grove's layers are fading in over the last one's. */
static bool grove_changing(const World *w)
{
    return w->grove != w->grove_from && w->phase == PHASE_WAVE_INTRO;
}

static int waves_per_grove(void)
{
    return SDL_max(tune.wyrm_every, 1);   /* (the same as world_waves.c's) */
}

/* Adds video clip 'video' to 'want' (if there is room). */
static int want_video(ArtId *want, int n, int max, int video)
{
    if (n < max) want[n++] = art_video(video);
    return n;
}

int world_art_wanted(const World *w, ArtId *want, int max)
{
    int n = want_grove(want, 0, max, w->grove);
    if (grove_changing(w)) n = want_grove(want, n, max, w->grove_from);
    /* Before a grove ends (its guardian, then the Harvest Run): the next
     * grove's images, so they're there when it begins. */
    const bool ending = w->guardian || w->phase == PHASE_HARVEST_RUN;
    if (ending) n = want_grove(want, n, max, (w->grove + 1) % GROVE_COUNT);
    /* The video clips come after every image (they are the least urgent):
     * this grove's loop (and the last one's while they crossfade), the
     * intro clip of a grove that is about to begin or has just begun, and
     * the guardian's entrance from the wave before it until it is beaten. */
    n = want_video(want, n, max, VIDEO_BACKDROP(w->grove));
    if (grove_changing(w)) n = want_video(want, n, max, VIDEO_BACKDROP(w->grove_from));
    if (ending) n = want_video(want, n, max, VIDEO_INTRO((w->grove + 1) % GROVE_COUNT));
    else if (world_grove_first_wave(w) && w->phase <= PHASE_PLAYING) n = want_video(want, n, max, VIDEO_INTRO(w->grove));
    if (w->guardian || (w->wave % waves_per_grove()) == waves_per_grove() - 1) n = want_video(want, n, max, VIDEO_BOSS(w->grove));
    return n;
}


/* -1 (the Pruner at the left edge) .. +1 (the right edge), between ticks. */
static float pruner_lean(const World *w, float alpha)
{
    float x = w->pruner.prev_pos.x + (w->pruner.pos.x - w->pruner.prev_pos.x) * alpha;
    return SDL_clamp((x - (float)GAME_WIDTH * 0.5f) / ((float)GAME_WIDTH * 0.5f), -1.0f, 1.0f);
}

static void draw_far(Renderer *r, const Art *art, int grove, float t, float shift, float fade)
{
    ArtId id = art_grove(grove, GROVE_FAR);
    const Texture *bg = art_get(art, id);
    fade *= art_fade_in(art, id);
    if (bg == NULL || fade <= 0.0f) return;
    Vec2  sway  = vec2(tune.grove_drift * SDL_sinf(t * 0.0151f) + shift, tune.grove_drift * 0.65f * SDL_cosf(t * 0.0113f));
    float scale = tune.grove_oversize + 0.01f * SDL_sinf(t * 0.0089f);
    Color tint  = color_scale(WHITE, tune.background_brightness);
    tint.a = fade;   /* the colour is premultiplied by alpha in the shader: this fades it */
    const Vec2 centre = vec2((float)GAME_WIDTH * 0.5f + sway.x, (float)GAME_HEIGHT * 0.5f + sway.y);
    /* With a video loop over it, the painting is drawn PLAIN: the flow shader
     * warps its pixels while the loop (which has its own mist) does not, and
     * the two moving differently read as a double, twitching picture. */
    const bool looped = tune.video_loop_alpha > 0.0f && video_loaded(art, VIDEO_BACKDROP(grove));
    if (looped) {
        renderer_sprite(r, bg, centre, (float)GAME_WIDTH * scale, (float)GAME_HEIGHT * scale, 0.0f, tint);
    } else {
        renderer_flow_sprite(r, bg, centre, (float)GAME_WIDTH * scale, (float)GAME_HEIGHT * scale, tint,
                             t * tune.grove_flow_clock, tune.grove_flow_drift, tune.grove_flow_breathe);
    }
    /* Living groves step 4: the grove's video loop over the painting, in
     * the same place and size so the two stay in register. It is softer
     * than the painting, so it is laid over at a fraction (video_loop_alpha). */
    if (tune.video_loop_alpha > 0.0f) {
        Color loop = color_scale(WHITE, tune.background_brightness * tune.video_loop_brightness);
        loop.a = fade * tune.video_loop_alpha;
        video_draw(r, art, VIDEO_BACKDROP(grove), t, true, centre, (float)GAME_WIDTH * scale, (float)GAME_HEIGHT * scale, loop);
    }
}

/* One giant tree standing on the bottom edge at x, 'scale' of the full
 * height; 'flip' mirrors it (a negative width). */
static void draw_tree(Renderer *r, const Texture *tex, float x, float scale, bool flip, float t, float bright, float fade)
{
    float h = (float)GAME_HEIGHT * tune.grove_tree_height * scale;
    float wd = h * (float)tex->width / (float)tex->height;
    Color tint = color_with_alpha(color_scale(WHITE, bright), fade);   /* fades its shape too, not just its light */
    renderer_flow_sprite(r, tex, vec2(x, (float)GAME_HEIGHT - h * 0.5f + 4.0f), flip ? -wd : wd, h, tint,
                         t * tune.grove_flow_clock, tune.grove_flow_drift * 0.25f, tune.grove_flow_breathe * 1.5f);
}

static void draw_mid(Renderer *r, const Art *art, int grove, float t, float shift, float fade)
{
    const ArtId ids[2] = { art_grove(grove, GROVE_TREE_1), art_grove(grove, GROVE_TREE_2) };
    const Texture *trees[2] = { art_get(art, ids[0]), art_get(art, ids[1]) };
    const float W = (float)GAME_WIDTH, in = tune.grove_tree_inset, b = tune.grove_mid_brightness;
    const float f0 = fade * art_fade_in(art, ids[0]), f1 = fade * art_fade_in(art, ids[1]);
    /* The far pair first: smaller, dimmer, moving less (further away). */
    if (trees[1] != NULL) draw_tree(r, trees[1], in + W * 0.13f + shift * 0.6f, 0.62f, true, t + 40.0f, b * 0.55f, f1);
    if (trees[0] != NULL) draw_tree(r, trees[0], W - in - W * 0.13f + shift * 0.6f, 0.62f, true, t + 70.0f, b * 0.55f, f0);
    if (trees[0] != NULL) draw_tree(r, trees[0], in + shift, 1.0f, false, t, b, f0);
    if (trees[1] != NULL) draw_tree(r, trees[1], W - in + shift, 1.0f, false, t + 20.0f, b, f1);
}

/* Where the tendrils hang (fractions of the width: the edges only, so the
 * middle of the field stays clear), which image, and how long. */
static const struct { float x; int image; float length; } TENDRILS[] = {
    { 0.015f, 0, 1.0f }, { 0.07f, 1, 0.7f }, { 0.13f, 0, 0.55f }, { 0.2f, 1, 0.4f },
    { 0.8f, 0, 0.42f },  { 0.87f, 1, 0.6f }, { 0.93f, 0, 0.75f }, { 0.985f, 1, 0.95f },
};

static void draw_near(Renderer *r, const Art *art, int grove, float t, float shift, float fade)
{
    const ArtId ids[2] = { art_grove(grove, GROVE_TENDRIL_1), art_grove(grove, GROVE_TENDRIL_2) };
    for (int i = 0; i < (int)SDL_arraysize(TENDRILS); i++) {
        int k = TENDRILS[i].image;
        const Texture *tex = art_get(art, ids[k]);
        if (tex == NULL) continue;
        float len = tune.grove_tendril_length * TENDRILS[i].length;
        float wd  = len * (float)tex->width / (float)tex->height;
        /* A pendulum: it swings about its top, so the centre moves on a
         * small arc. Rotating the vector (0, len/2) clockwise by 'a' (the
         * renderer's sense, +y down) gives (-sin a, cos a) * len/2. */
        float a = tune.grove_tendril_sway * SDL_sinf(t * tune.grove_tendril_sway_speed * (0.8f + 0.07f * (float)i) + (float)i * 1.7f);
        Vec2 top = vec2((float)GAME_WIDTH * TENDRILS[i].x + shift, -6.0f);
        Vec2 c = vec2(top.x - SDL_sinf(a) * len * 0.5f, top.y + SDL_cosf(a) * len * 0.5f);
        Color tint = color_with_alpha(color_scale(WHITE, tune.grove_near_brightness), fade * art_fade_in(art, ids[k]));
        renderer_sprite(r, tex, c, (i % 3 == 1) ? -wd : wd, len, a, tint);
    }
}

/* How far into the wave's opening a once-only clip is: during the intro,
 * its phase time; during play, the intro's length plus the wave's time (so
 * the clip carries on into the wave and fades out there). Large when the
 * wave is further on. */
static float clip_time(const World *w)
{
    if (w->phase == PHASE_WAVE_INTRO) return w->phase_time;
    if (w->phase == PHASE_PLAYING) return tune.wave_intro_time + w->wave_time;
    return 1.0e9f;
}

/* A clip that plays once, fading in and out at its ends, over the whole
 * screen (a grove's intro, a guardian's entrance). */
static void draw_once(const World *w, Renderer *r, const Art *art, int video, float strength)
{
    if (!video_loaded(art, video) || strength <= 0.0f) return;
    const float len = video_length(&art->video[video]), s = clip_time(w);
    if (s >= len) return;
    const float f = SDL_max(tune.video_once_fade, 0.05f);
    const float env = SDL_min(SDL_min(s / f, (len - s) / f), 1.0f);
    video_draw(r, art, video, s, false, vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f), (float)GAME_WIDTH, (float)GAME_HEIGHT,
               color_with_alpha(color_scale((Color){ 1.0f, 1.0f, 1.0f, 1.0f }, tune.video_once_brightness), strength * env));
}

/* The clips that mark a moment: a grove's first wave, a guardian's arrival. */
static void draw_moments(const World *w, Renderer *r, const Art *art)
{
    if (w->guardian) {
        draw_once(w, r, art, VIDEO_BOSS(w->grove), tune.video_boss_alpha);
    } else if (world_grove_first_wave(w)) {
        draw_once(w, r, art, VIDEO_INTRO(w->grove), tune.video_intro_alpha);
    }
}

/* One grove's whole picture, back to front, with the life of the forest
 * between the layers (living groves step 3). */
static void draw_grove_all(const World *w, Renderer *r, const Art *art, int grove, float t, float lean, float far_fade, float fade, bool life)
{
    draw_far(r, art, grove, t, -lean * tune.grove_parallax_far, far_fade);
    if (life) world_draw_life_far(w, r, art, t, -lean * tune.grove_parallax_far);
    draw_mid(r, art, grove, t, -lean * tune.grove_parallax_mid, fade);
    draw_near(r, art, grove, t, -lean * tune.grove_parallax_near, fade);
    if (life) world_draw_life_near(w, r, art, t, -lean * tune.grove_parallax_near);
}

void world_draw_grove(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha)
{
    if (art == NULL || !art->background_enabled) return;
    const float t = ((float)ui_tick + alpha) * GAME_TICK_DT;   /* the menu clock: it moves through pauses */
    const float lean = pruner_lean(w, alpha);
    if (grove_changing(w)) {
        float k = SDL_min(1.0f, w->phase_time / tune.grove_fade_time);
        draw_grove_all(w, r, art, w->grove_from, t, lean, 1.0f, 1.0f - k, false);
        draw_grove_all(w, r, art, w->grove, t, lean, k, k, true);
        draw_moments(w, r, art);
        return;
    }
    draw_grove_all(w, r, art, w->grove, t, lean, 1.0f, 1.0f, true);
    draw_moments(w, r, art);
}
