/* =============================================================================
 * game/world_grove_life.c: life out in the forest, and the forest's reactions
 * (living groves step 3, DESIGN.md 4)
 *
 * Everything here is DRAWING ONLY, and a pure function of the menu clock and
 * of the World it is only allowed to READ (a 'const World *': the compiler
 * itself stops any of this from changing the rules, and nothing here draws
 * from the World's random stream). It has two halves, drawn at two depths:
 *
 *   FAR  (behind the giant trees)
 *     - a SKY-RAY, a great glowing creature that crosses the whole screen
 *       every minute or so, far back, always at its own height;
 *     - SHAFTS of light that swing slowly from the canopy;
 *     - the glow a Coil's HEAD casts on the forest as it winds down.
 *   NEAR (in front of the tendrils, still behind the field)
 *     - falling GLASS LEAVES that tumble as they drift down;
 *     - the forest's REACTIONS, read from the World's phase and its clock:
 *       a ripple of light when a guardian arrives, a sweep of light when a
 *       wave is cleared, a golden sweep over the field at the harvest.
 *
 * Like the backdrop's lights, each leaf and shaft is worked out from a HASH
 * of its own number (see backdrop.c), so nothing is stored.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/tuning.h"
#include "render/neon.h"   /* color_with_alpha, neon_poly */

enum { LEAVES = 12, SHAFTS = 3, RING_POINTS = 56 };

/* The same cheap repeatable "random" number in 0..1 as backdrop.c's. */
static float hash01(Uint32 i, Uint32 k)
{
    Uint32 h = i * 0x9E3779B1u ^ (k + 0x7F4A7C15u) * 0x85EBCA77u;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
    return (float)(h & 0xFFFFFFu) / (float)0x1000000u;
}

static const Color WHITE = { 1.0f, 1.0f, 1.0f, 1.0f };

/* One sky-ray at 'p' (0..1 across the screen) in its slot, scaled by 'size'
 * and held back by 'lag' of the crossing (its companions follow the leader).
 * It is ONE flat image, so the life is all in how it is drawn:
 *   - a slow WING-BEAT: it stretches tall as the wings rise and squashes as
 *     they fall, while its height bobs the other way (as if pushing the air);
 *   - it BANKS: tilts into each beat and climbs and dips on a long wave;
 *   - its glow PULSES, a little out of step with the beat;
 *   - the flow shader ripples its edges;
 *   - it SHEDS sparks that drift down and fade, so it leaves a trail. */
static void draw_one_ray(Renderer *r, const Art *art, const Grove *grove, const Texture *tex, Uint32 slot, float t, float p,
                         float size, float shift, Uint32 who)
{
    if (p <= 0.0f || p >= 1.0f) return;
    const bool  ltr  = hash01(slot, 1) < 0.5f;
    const float wd   = tune.life_ray_width * size, base_h = wd * (float)tex->height / (float)tex->width;
    const float beat = SDL_sinf(t * tune.life_ray_beat + (float)who * 1.3f);          /* -1..1: wings up .. down */
    const float h    = base_h * (1.0f + 0.14f * beat);
    const float wave = SDL_sinf(p * 9.0f + (float)slot);                              /* a long climb-and-dip over the crossing */
    const float x    = (ltr ? p : 1.0f - p) * ((float)GAME_WIDTH + wd) - wd * 0.5f + shift;
    const float y    = (float)GAME_HEIGHT * (0.12f + 0.3f * hash01(slot, 2) + 0.03f * (float)who) + wave * 60.0f - beat * 18.0f;
    const float bank = (ltr ? 1.0f : -1.0f) * (0.05f * beat + 0.07f * SDL_cosf(p * 9.0f + (float)slot));
    const float env  = SDL_sinf(p * SDL_PI_F);
    const float glow = 0.75f + 0.25f * SDL_sinf(t * tune.life_ray_beat * 0.5f + (float)who);
    const Color tint = color_with_alpha(color_scale((Color){ 1.0f, 1.0f, 1.0f, 1.0f }, 0.8f + 0.5f * glow), tune.life_ray_alpha * env * (who == 0 ? 1.0f : 0.6f));
    /* renderer_flow_sprite can't rotate, so the bank is a shear of the beat
     * and the climb in y; the sparks below sell the motion. */
    renderer_flow_sprite(r, tex, vec2(x, y + bank * wd * 0.25f), ltr ? wd : -wd, h, tint, t * 2.5f + (float)who * 7.0f, 0.018f, 0.12f);
    /* The trail: sparks shed from the body, drifting down and back. */
    const Texture *dot = art_dot(art);
    if (dot == NULL || tune.life_ray_trail <= 0.0f) return;
    for (Uint32 k = 0; k < 14; k++) {
        const float age = SDL_fmodf(t * 0.35f + hash01(k + who * 50u, 3), 1.0f);             /* 0 just shed .. 1 gone */
        const float back = (ltr ? -1.0f : 1.0f) * (age * wd * 0.9f + hash01(k + who * 50u, 4) * wd * 0.15f);
        const float fall = age * age * 140.0f + hash01(k + who * 50u, 5) * h * 0.4f;
        const Vec2  sp = vec2(x + back + (hash01(k + who * 50u, 6) - 0.5f) * wd * 0.5f, y + fall - h * 0.1f);
        const float sz = 10.0f + 16.0f * hash01(k + who * 50u, 7);
        renderer_sprite(r, dot, sp, sz, sz, 0.0f, color_with_alpha(grove->lights[k % 3], tune.life_ray_trail * env * (1.0f - age)));
    }
}

/* A great creature crossing far back, with two smaller ones following. Each
 * 'period' seconds a new crossing sets out (its slot number picks height and
 * direction) and takes 'time' seconds over the screen. */
static void draw_sky_ray(Renderer *r, const Art *art, const Grove *grove, float t, float shift)
{
    const Texture *tex = art_get(art, ART_SKY_RAY);
    if (tex == NULL || tune.life_ray_alpha <= 0.0f) return;
    const float period = SDL_max(tune.life_ray_period, tune.life_ray_time);
    const float tt = t + period * 0.75f;              /* the first one comes after a quarter period, not at once */
    const Uint32 slot = (Uint32)(tt / period);
    const float local = tt - (float)slot * period;
    if (local >= tune.life_ray_time) return;          /* between two crossings */
    const float p = local / tune.life_ray_time;
    static const float LAG[3] = { 0.0f, 0.07f, 0.12f }, SIZE[3] = { 1.0f, 0.5f, 0.35f };
    for (int i = 2; i >= 0; i--) {                    /* the small ones first: they are further back */
        draw_one_ray(r, art, grove, tex, slot, t, p - LAG[i], SIZE[i], shift * (0.4f + 0.1f * (float)(2 - i)), (Uint32)i);
    }
}

/* Three shafts of light hang from the canopy and swing slowly. A shaft is
 * the soft dot stretched very long and thin, tilted about its top. */
static void draw_shafts(Renderer *r, const Art *art, const Grove *grove, float t, float shift)
{
    const Texture *dot = art_dot(art);
    if (dot == NULL || tune.life_shaft_alpha <= 0.0f) return;
    static const float X[SHAFTS] = { 0.26f, 0.52f, 0.77f }, BASE[SHAFTS] = { -0.3f, 0.04f, 0.32f };
    const float len = (float)GAME_HEIGHT * 1.5f;
    for (int i = 0; i < SHAFTS; i++) {
        const float a = BASE[i] + tune.life_shaft_swing * SDL_sinf(t * tune.life_shaft_speed * (0.8f + 0.3f * (float)i) + (float)i * 2.1f);
        const float lit = 0.65f + 0.35f * SDL_sinf(t * 0.21f * (1.0f + (float)i) + (float)i);
        const Vec2 top = vec2((float)GAME_WIDTH * X[i] + shift, -40.0f);
        /* The centre of a bar of length 'len' hanging from 'top' and tilted by 'a' (+y down). */
        const Vec2 c = vec2(top.x - SDL_sinf(a) * len * 0.5f, top.y + SDL_cosf(a) * len * 0.5f);
        renderer_sprite(r, dot, c, tune.life_shaft_width, len, a, color_with_alpha(grove->lights[i % 3], tune.life_shaft_alpha * lit));
    }
}

/* The light each Coil's head casts on the forest behind the field. */
static void draw_head_light(const World *w, Renderer *r, const Grove *grove)
{
    if (tune.react_trail_alpha <= 0.0f || w->phase == PHASE_GAME_OVER) return;
    for (int k = 0; k < COIL_MAX; k++) {
        const Coil *c = &w->coils.coils[k];
        if (!c->active || c->count <= 0 || !w->coils.segs[c->first].alive) continue;
        const Vec2 p = coil_segment_pos(&w->coils, c->first, SDL_clamp(c->progress, 0.0f, 1.0f));   /* the Coil's own clock: smooth enough at 60 Hz */
        renderer_glow(r, p, tune.react_trail_size, color_with_alpha(grove->lights[k % 3], tune.react_trail_alpha));
    }
}

void world_draw_life_far(const World *w, Renderer *r, const Art *art, float t, float shift)
{
    const Grove *grove = grove_get(w->grove);
    draw_sky_ray(r, art, grove, t, shift * 0.4f);
    draw_shafts(r, art, grove, t, shift * 0.7f);
    draw_head_light(w, r, grove);
}

/* Glass leaves: each falls on its own lane and tumbles (its width follows a
 * cosine, as if it turned edge-on and back) while drifting side to side. */
static void draw_leaves(Renderer *r, const Art *art, const Grove *grove, float t, float shift)
{
    const Texture *tex = art_get(art, ART_GLASS_LEAF);
    if (tex == NULL || tune.life_leaf_alpha <= 0.0f) return;
    const float span = (float)GAME_HEIGHT + 160.0f;
    for (Uint32 i = 0; i < LEAVES; i++) {
        const float speed = tune.life_leaf_speed * (0.6f + 0.8f * hash01(i, 0));
        const float y = SDL_fmodf(hash01(i, 1) * span + t * speed, span) - 80.0f;
        const float x = hash01(i, 2) * (float)GAME_WIDTH + shift
                      + tune.life_leaf_sway * SDL_sinf(t * (0.25f + 0.4f * hash01(i, 3)) + hash01(i, 4) * 6.283f);
        const float turn = SDL_cosf(t * (0.6f + 0.9f * hash01(i, 5)) + hash01(i, 6) * 6.283f);   /* -1..1: edge-on at 0 */
        const float h  = tune.life_leaf_size * (0.7f + 0.6f * hash01(i, 7));
        const float wd = h * (float)tex->width / (float)tex->height * SDL_max(SDL_fabsf(turn), 0.12f);
        const float a  = 0.5f * SDL_sinf(t * 0.7f + hash01(i, 8) * 6.283f);   /* a slow rocking */
        Color tint = color_scale(WHITE, 0.55f);
        tint.r = 0.55f * (0.5f + 0.5f * grove->lights[i % 3].r);
        tint.g = 0.55f * (0.5f + 0.5f * grove->lights[i % 3].g);
        tint.b = 0.55f * (0.5f + 0.5f * grove->lights[i % 3].b);
        tint.a = tune.life_leaf_alpha * (0.45f + 0.55f * SDL_fabsf(turn));
        renderer_sprite(r, tex, vec2(x, y), wd, h, a, tint);
    }
}

/* A ring of light spreading from the middle of the field. */
static void draw_ripple(Renderer *r, Color colour, float k)
{
    const Vec2 c = vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f);
    const float radius = k * (float)GAME_WIDTH * 0.62f;
    Vec2 pts[RING_POINTS];
    for (int i = 0; i < RING_POINTS; i++) {
        const float a = (float)i / (float)RING_POINTS * 2.0f * SDL_PI_F;
        pts[i] = vec2(SDL_cosf(a) * radius, SDL_sinf(a) * radius * 0.56f);   /* wider than tall, like the screen */
    }
    const float fade = (1.0f - k) * SDL_min(1.0f, k * 8.0f);
    neon_poly(r, pts, RING_POINTS, c, 5.0f + 14.0f * k, color_with_alpha(colour, tune.react_ripple_alpha * fade));
}

/* A band of light moving across the screen from one side to the other
 * (two gradient rectangles: a rising edge, then a falling one). 'k' is how
 * far along it is; 'vertical' sweeps down the screen instead. */
static void draw_sweep(Renderer *r, Color colour, float k, float strength)
{
    const float W = (float)GAME_WIDTH, band = W * 0.2f;
    const float x = -band + k * (W + 2.0f * band);
    const Color clear = color_with_alpha(colour, 0.0f), lit = color_with_alpha(colour, strength * SDL_sinf(k * SDL_PI_F));
    const Color rise[4] = { clear, lit, lit, clear }, fall[4] = { lit, clear, clear, lit };
    renderer_rect_gradient(r, vec2(x - band, 0.0f), vec2(x, (float)GAME_HEIGHT), rise);
    renderer_rect_gradient(r, vec2(x, 0.0f), vec2(x + band, (float)GAME_HEIGHT), fall);
}

/* What the forest does about the game, read from the phase and its clock. */
static void draw_reactions(const World *w, Renderer *r, const Grove *grove)
{
    const float rt = SDL_max(tune.react_ripple_time, 0.05f);
    if (w->phase == PHASE_WAVE_INTRO && w->guardian && w->phase_time < rt) {
        draw_ripple(r, grove->lights[0], w->phase_time / rt);              /* a guardian is here */
    } else if (w->phase == PHASE_WAVE_CLEAR && w->phase_time < rt) {
        const bool harvest = w->harvest > 0;                                 /* lumens were harvested: gold */
        draw_sweep(r, harvest ? (Color){ 1.0f, 0.82f, 0.3f, 1.0f } : grove->lights[1], w->phase_time / rt,
                   harvest ? tune.react_sweep_alpha : tune.react_ripple_alpha);
    } else if (w->phase == PHASE_HARVEST_RUN && w->phase_time < rt) {
        draw_ripple(r, (Color){ 1.0f, 0.82f, 0.3f, 1.0f }, w->phase_time / rt);
    }
}

void world_draw_life_near(const World *w, Renderer *r, const Art *art, float t, float shift)
{
    const Grove *grove = grove_get(w->grove);
    draw_leaves(r, art, grove, t, shift);
    draw_reactions(w, r, grove);
}
