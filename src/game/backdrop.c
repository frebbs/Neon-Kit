/* =============================================================================
 * game/backdrop.c: the forest's air (see backdrop.h)
 *
 * Four kinds of light, all pure functions of the clock (no state):
 *   - MOTES:     the first backdrop's spores, rising slowly and twinkling.
 *   - FIREFLIES: wander around a home spot on slow loops and BLINK: dark
 *                most of the time, then a short bright flash.
 *   - SPORES:    fall in a few slow streams that sway across the screen,
 *                each spore swirling around its stream's centre line.
 *   - ROOT SPARKS: rise from the root zone and fade out as they climb, as
 *                if the roots were breathing out light.
 * (Living groves step 1, DESIGN.md 4, 2026-11-28.)
 * ============================================================================= */

#include "game/backdrop.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/grid.h"
#include "game/tuning.h"
#include "game/video.h"
#include "render/neon.h"   /* color_with_alpha */

/* How many of each: array sizes, so structural (not tuning values). */
enum {
    BACKDROP_MOTES  = 90,
    FIREFLIES       = 26,
    SPORE_STREAMS   = 4,
    SPORES_PER_STREAM = 14,
    ROOT_SPARKS     = 18,
};

/* Glasswood's palette: cyan, magenta and a pale violet (art direction,
 * kept in code like every colour; TD-002 / Neon Bulwark TD-038). */
static const Color MOTE_COLORS[] = {
    { 0.25f, 0.9f, 1.0f, 1.0f },
    { 1.0f, 0.3f, 0.85f, 1.0f },
    { 0.7f, 0.6f, 1.0f, 1.0f },
};
enum { MOTE_COLOR_COUNT = sizeof MOTE_COLORS / sizeof MOTE_COLORS[0] };

/* Fireflies are warm (lime and amber), so they read as living things and
 * not as more of the cold glass; spores are a pale pink, the root sparks
 * the root line's magenta. */
static const Color FIREFLY_COLORS[] = {
    { 0.75f, 1.0f, 0.35f, 1.0f },
    { 1.0f, 0.8f, 0.3f, 1.0f },
};
static const Color SPORE_COLOR = { 1.0f, 0.75f, 0.9f, 1.0f };
static const Color ROOT_COLOR  = { 1.0f, 0.35f, 0.85f, 1.0f };

/* A cheap, repeatable "random" number in 0..1 for light 'i' and channel 'k'
 * (an integer hash). The same i and k always give the same value, so each
 * light keeps its own lane, speed and colour without storing anything. */
static float hash01(Uint32 i, Uint32 k)
{
    Uint32 h = i * 0x9E3779B1u ^ (k + 0x7F4A7C15u) * 0x85EBCA77u;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
    return (float)(h & 0xFFFFFFu) / (float)0x1000000u;   /* the low 24 bits: exact in a float */
}

/* Each kind uses its own range of hash indices, so a firefly and a mote
 * with the same number don't share their "random" values. */
enum { SEED_FIREFLY = 1000, SEED_STREAM = 2000, SEED_SPORE = 3000, SEED_ROOT = 4000 };

static void draw_motes(Renderer *r, const Texture *dot, float t, float strength, const Color *colors)
{
    const float h = (float)GAME_HEIGHT + 2.0f * tune.backdrop_mote_margin;
    for (Uint32 i = 0; i < BACKDROP_MOTES; i++) {
        float speed = tune.backdrop_mote_speed * (0.4f + hash01(i, 1));        /* units per second, upwards */
        float y0    = hash01(i, 2) * h;
        float y     = (float)GAME_HEIGHT + tune.backdrop_mote_margin - SDL_fmodf(y0 + t * speed, h);
        float sway  = tune.backdrop_mote_sway * SDL_sinf(t * (0.2f + hash01(i, 3) * 0.3f) + hash01(i, 4) * 6.283f);
        float x     = hash01(i, 0) * (float)GAME_WIDTH + sway;
        float size  = tune.backdrop_mote_size * (0.5f + hash01(i, 5));
        /* Each mote twinkles slowly, out of step with the others. */
        float lit   = 0.5f + 0.5f * SDL_sinf(t * (0.5f + hash01(i, 6)) + hash01(i, 7) * 6.283f);
        Color c     = colors[i % MOTE_COLOR_COUNT];
        c.a         = tune.backdrop_mote_alpha * (0.35f + 0.65f * lit) * strength;
        renderer_sprite(r, dot, vec2(x, y), size, size, 0.0f, c);
    }
}

/* A firefly's blink: 0 most of the time, a quick rise and fall to 1 once
 * per cycle. sin^16 of half a turn is a narrow bump; each firefly has its
 * own rate and phase, so they never blink together. */
static float blink(float t, Uint32 i)
{
    float rate = tune.firefly_blink_rate * (0.6f + 0.8f * hash01(i, 6));
    float s = SDL_sinf((t * rate + hash01(i, 7)) * SDL_PI_F);
    float s2 = s * s, s4 = s2 * s2, s8 = s4 * s4;
    return s8 * s8;
}

static void draw_fireflies(Renderer *r, const Texture *dot, float t, float strength)
{
    for (Uint32 n = 0; n < FIREFLIES; n++) {
        Uint32 i = SEED_FIREFLY + n;
        /* Home spot, then a wander: two loops at unrelated speeds per axis,
         * so the path never quite repeats and looks like searching. */
        float sp = tune.firefly_wander_speed * (0.6f + 0.8f * hash01(i, 2));
        float wx = SDL_sinf(t * sp + hash01(i, 3) * 6.283f) * 0.7f + SDL_sinf(t * sp * 2.3f + 1.3f) * 0.3f;
        float wy = SDL_cosf(t * sp * 0.8f + hash01(i, 4) * 6.283f) * 0.7f + SDL_sinf(t * sp * 1.7f + 4.1f) * 0.3f;
        Vec2  p  = vec2(hash01(i, 0) * (float)GAME_WIDTH + wx * tune.firefly_wander,
                        hash01(i, 1) * (float)GAME_HEIGHT + wy * tune.firefly_wander);
        float lit  = 0.08f + 0.92f * blink(t, i);   /* a faint ember between blinks */
        Color c    = FIREFLY_COLORS[n % 2];
        float size = tune.firefly_size * (0.7f + 0.6f * hash01(i, 5));
        renderer_glow(r, p, size * (0.6f + 0.6f * lit), color_with_alpha(c, tune.firefly_alpha * lit * 0.5f * strength));
        renderer_sprite(r, dot, p, size * 0.35f, size * 0.35f, 0.0f, color_with_alpha(c, tune.firefly_alpha * lit * strength));
    }
}

static void draw_spores(Renderer *r, const Texture *dot, float t, float strength)
{
    const float h = (float)GAME_HEIGHT + 2.0f * tune.backdrop_mote_margin;
    for (Uint32 s = 0; s < SPORE_STREAMS; s++) {
        Uint32 si = SEED_STREAM + s;
        /* The stream's centre sways slowly across its own share of the width. */
        float lane   = ((float)s + 0.5f) / (float)SPORE_STREAMS * (float)GAME_WIDTH;
        float centre = lane + SDL_sinf(t * 0.05f * (0.7f + hash01(si, 0)) + hash01(si, 1) * 6.283f) * (float)GAME_WIDTH * 0.12f;
        for (Uint32 n = 0; n < SPORES_PER_STREAM; n++) {
            Uint32 i = SEED_SPORE + s * SPORES_PER_STREAM + n;
            float speed = tune.spore_fall_speed * (0.7f + 0.6f * hash01(i, 0));
            float y = SDL_fmodf(hash01(i, 1) * h + t * speed, h) - tune.backdrop_mote_margin;
            /* Swirl around the centre line as it falls (a slow helix seen from the side). */
            float swirl = SDL_sinf(t * (0.6f + hash01(i, 2)) + hash01(i, 3) * 6.283f);
            float x = centre + (hash01(i, 4) - 0.5f) * tune.spore_stream_width + swirl * tune.spore_stream_width * 0.3f;
            float size = tune.spore_size * (0.6f + 0.8f * hash01(i, 5));
            float lit  = 0.6f + 0.4f * swirl;   /* brighter on the "near" side of the swirl */
            renderer_sprite(r, dot, vec2(x, y), size, size, 0.0f, color_with_alpha(SPORE_COLOR, tune.spore_alpha * lit * strength));
        }
    }
}

static void draw_root_sparks(Renderer *r, const Texture *dot, float t, float strength)
{
    const float top = (float)grid_root_row() * (float)GRID_CELL;   /* where the root zone starts */
    const float span = SDL_max(tune.root_rise_height, 1.0f);
    for (Uint32 n = 0; n < ROOT_SPARKS; n++) {
        Uint32 i = SEED_ROOT + n;
        float speed = tune.root_rise_speed * (0.6f + 0.8f * hash01(i, 0));
        /* 0 at the start of its climb, 1 where it fades out; then again from the bottom. */
        float k = SDL_fmodf(hash01(i, 1) * span + t * speed, span) / span;
        float y = top + hash01(i, 2) * ((float)GAME_HEIGHT - top) - k * span;
        float x = hash01(i, 3) * (float)GAME_WIDTH + SDL_sinf(t * 0.7f + hash01(i, 4) * 6.283f) * 14.0f;
        float fade = (1.0f - k) * SDL_min(1.0f, k * 8.0f);   /* a quick fade in, a long fade out */
        float size = tune.backdrop_mote_size * (0.4f + 0.5f * hash01(i, 5));
        renderer_sprite(r, dot, vec2(x, y), size, size, 0.0f, color_with_alpha(ROOT_COLOR, tune.root_rise_alpha * fade * strength));
    }
}

void backdrop_draw_title(Renderer *r, const Art *art, Uint64 tick, float alpha)
{
    const float t = ((float)tick + alpha) * GAME_TICK_DT;
    const Vec2 centre = vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f);
    /* Glasswood's sharp painted backdrop (1080p or 4K, streamed) underneath:
     * the clip's frames are much smaller than the screen, so it is laid over
     * the painting (at video_title_alpha) instead of standing alone. */
    const ArtId still = art_grove(0, GROVE_FAR);
    const Texture *bg = art_get(art, still);
    if (bg != NULL) {
        Color base = color_scale((Color){ 1.0f, 1.0f, 1.0f, 1.0f }, tune.video_title_brightness);
        base.a = art_fade_in(art, still);
        renderer_sprite(r, bg, centre, (float)GAME_WIDTH, (float)GAME_HEIGHT, 0.0f, base);
    }
    Color tint = color_scale((Color){ 1.0f, 1.0f, 1.0f, 1.0f }, tune.video_title_brightness);
    tint.a = tune.video_title_alpha;
    video_draw(r, art, VIDEO_TITLE, t, true, centre, (float)GAME_WIDTH, (float)GAME_HEIGHT, tint);
}

void backdrop_draw(Renderer *r, const Art *art, Uint64 tick, float alpha, float strength, const Color *lights)
{
    const Texture *dot = art_dot(art);
    if (dot == NULL || strength <= 0.0f) return;
    /* Time between this tick and the next, so the lights glide smoothly on
     * a fast monitor instead of stepping at 60 Hz. */
    const float t = ((float)tick + alpha) * GAME_TICK_DT;
    draw_motes(r, dot, t, strength, lights != NULL ? lights : MOTE_COLORS);
    draw_spores(r, dot, t, strength);
    draw_root_sparks(r, dot, t, strength);
    draw_fireflies(r, dot, t, strength);
}
