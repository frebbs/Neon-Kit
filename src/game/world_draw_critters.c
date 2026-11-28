/* =============================================================================
 * game/world_draw_critters.c: drawing the Sower and its seeds, the Blight
 * Wisp and blighted crystals, the Weaver and its threads (the other half of
 * world_sower.c, world_blight.c and world_weaver.c)
 *
 * Each has a sprite and a vector shape (Settings > Graphics). Things that
 * should never be still go through the FLOW shader (living groves step 1):
 * the Wisp's flame and the rot in a blighted crystal curl and breathe.
 * Nothing here changes the World.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "game/tuning.h"
#include "render/neon.h"

static const Color SOWER_COLOR  = { 0.75f, 1.0f, 0.6f, 1.0f };    /* pale green and gold */
static const Color SEED_COLOR   = { 0.6f, 1.0f, 0.3f, 1.0f };     /* lime */
static const Color WISP_COLOR   = { 0.45f, 1.0f, 0.4f, 1.0f };    /* toxic green */
static const Color WISP_DARK    = { 0.55f, 0.2f, 0.9f, 1.0f };    /* ...and dark violet */
static const Color WEAVER_COLOR = { 0.75f, 1.0f, 1.0f, 1.0f };    /* silver-teal */
static const Color WHITE        = { 1.0f, 1.0f, 1.0f, 1.0f };

/* How much bigger an Elite is drawn (1 for the others). */
static float elite_scale(bool elite)
{
    return elite ? tune.elite_scale : 1.0f;
}

static Vec2 between(Vec2 prev, Vec2 pos, float alpha)
{
    return vec2_lerp(prev, pos, alpha);
}

/* A sprite fitted so its longer side is 'size'; 'angle' turns it. */
static void fit(Renderer *r, const Texture *tex, Vec2 p, float size, float angle, Color tint)
{
    float k = size / (float)SDL_max(tex->width, tex->height);
    renderer_sprite(r, tex, p, (float)tex->width * k, (float)tex->height * k, angle, tint);
}

static void draw_seeds(const World *w, Renderer *r, const Art *art)
{
    const Texture *tex = art_get(art, ART_SEED);
    for (int i = 0; i < SEED_MAX; i++) {
        const Seed *s = &w->critters.seeds[i];
        if (!s->active) continue;
        /* It swells as it nears sprouting, and pulses faster: a warning. */
        float grown = 1.0f - SDL_clamp(s->timer / SDL_max(tune.seed_sprout_time, 0.01f), 0.0f, 1.0f);
        float pulse = 0.6f + 0.4f * SDL_sinf(w->time * (6.0f + grown * 14.0f));
        float size  = tune.seed_size * (0.55f + 0.45f * grown);
        Vec2  at    = grid_cell_center(s->col, s->row);
        renderer_glow(r, at, size * 1.3f, color_with_alpha(SEED_COLOR, 0.25f * pulse));
        if (tex != NULL) {
            fit(r, tex, at, size, 0.0f, color_scale(WHITE, 0.7f + 0.5f * pulse));
        } else {
            const Vec2 drop[4] = { { 0, -size * 0.5f }, { size * 0.3f, size * 0.15f }, { 0, size * 0.4f }, { -size * 0.3f, size * 0.15f } };
            neon_poly(r, drop, 4, at, tune.vector_line_width, color_scale(SEED_COLOR, 0.7f + 0.5f * pulse));
        }
    }
}

static void draw_sowers(const World *w, Renderer *r, const Art *art, float alpha)
{
    const Texture *tex = art_get(art, ART_SOWER);
    for (int i = 0; i < SOWER_MAX; i++) {
        const Sower *o = &w->critters.sowers[i];
        if (!o->alive) continue;
        Vec2 p = between(o->prev_pos, o->pos, alpha);
        float spin = w->time * 0.6f + (float)i;   /* a slow turn, like a seed head on the wind */
        const float size = tune.sower_size * elite_scale(o->elite);
        if (o->elite) world_draw_elite_ring(r, p, size, w->time, o->hp);
        renderer_glow(r, p, size * 0.9f, color_with_alpha(SOWER_COLOR, 0.18f));
        if (tex != NULL) {
            fit(r, tex, p, size, spin, WHITE);
        } else {
            for (int k = 0; k < 8; k++) {
                float a = spin + (float)k * SDL_PI_F / 4.0f;
                renderer_line(r, p, vec2_add(p, vec2(SDL_cosf(a) * size * 0.45f, SDL_sinf(a) * size * 0.45f)),
                              tune.vector_line_width * 0.7f, SOWER_COLOR);
            }
            renderer_glow(r, p, size * 0.25f, SEED_COLOR);
        }
    }
}

static void draw_wisps(const World *w, Renderer *r, const Art *art, float alpha)
{
    const Texture *tex = art_get(art, ART_WISP);
    for (int i = 0; i < WISP_MAX; i++) {
        const Wisp *o = &w->critters.wisps[i];
        if (!o->alive) continue;
        Vec2 p = between(o->prev_pos, o->pos, alpha);
        const float size = tune.wisp_size * elite_scale(o->elite);
        if (o->elite) world_draw_elite_ring(r, p, size, w->time, o->hp);
        renderer_glow(r, p, size * 1.1f, color_with_alpha(WISP_DARK, 0.25f));
        if (tex != NULL) {
            /* Its flame never sits still: the flow shader curls it. */
            float k = size / (float)SDL_max(tex->width, tex->height);
            renderer_flow_sprite(r, tex, p, (float)tex->width * k * (o->dir > 0.0f ? 1.0f : -1.0f), (float)tex->height * k,
                                 WHITE, w->time * 6.0f + (float)i * 9.0f, 0.03f, 0.25f);
        } else {
            float s = size * 0.5f, wob = SDL_sinf(w->time * 9.0f) * s * 0.15f;
            const Vec2 flame[5] = { { 0, -s }, { s * 0.55f, 0 }, { s * 0.25f + wob, s }, { -s * 0.25f - wob, s }, { -s * 0.55f, 0 } };
            neon_poly(r, flame, 5, p, tune.vector_line_width, WISP_COLOR);
        }
    }
}

static void draw_threads(const World *w, Renderer *r)
{
    for (int i = 0; i < THREAD_MAX; i++) {
        const Thread *t = &w->critters.threads[i];
        if (!t->active) continue;
        Vec2 a = grid_cell_center(t->col_a, t->row), b = grid_cell_center(t->col_b, t->row);
        /* A taut line of light with a glimmer running along it. */
        float shimmer = 0.75f + 0.25f * SDL_sinf(w->time * 5.0f + (float)i);
        renderer_line(r, a, b, tune.vector_line_width * 2.2f, color_with_alpha(WEAVER_COLOR, 0.25f));
        renderer_line(r, a, b, tune.vector_line_width * 0.8f, color_scale(WEAVER_COLOR, 1.2f * shimmer));
        float run = SDL_fmodf(w->time * 0.7f + (float)i * 0.3f, 1.0f);
        renderer_glow(r, vec2_lerp(a, b, run), GRID_CELL * 0.4f, color_with_alpha(WEAVER_COLOR, 0.6f));
    }
}

static void draw_weavers(const World *w, Renderer *r, const Art *art, float alpha)
{
    const Texture *tex = art_get(art, ART_WEAVER);
    for (int i = 0; i < WEAVER_MAX; i++) {
        const Weaver *o = &w->critters.weavers[i];
        if (!o->alive) continue;
        Vec2 p = between(o->prev_pos, o->pos, alpha);
        bool spinning = o->state == WEAVER_SPINNING;
        float turn = w->time * (spinning ? 9.0f : 1.5f);   /* it spins fast while it weaves */
        if (spinning) {   /* the thread it is making: a faint line growing across the gap */
            float k = 1.0f - SDL_clamp(o->timer / SDL_max(tune.weaver_spin_time, 0.01f), 0.0f, 1.0f);
            Vec2 a = grid_cell_center(o->col_a, o->row), b = grid_cell_center(o->col_b, o->row);
            renderer_line(r, vec2_lerp(p, a, k), vec2_lerp(p, b, k), tune.vector_line_width * 0.6f, color_with_alpha(WEAVER_COLOR, 0.5f));
        }
        const float size = tune.weaver_size * elite_scale(o->elite);
        if (o->elite) world_draw_elite_ring(r, p, size, w->time, o->hp);
        renderer_glow(r, p, size * 0.9f, color_with_alpha(WEAVER_COLOR, 0.18f));
        if (tex != NULL) {
            fit(r, tex, p, size, SDL_sinf(turn) * 0.35f, WHITE);
        } else {
            float s = size * 0.5f;
            const Vec2 spindle[4] = { { 0, -s }, { s * 0.25f, 0 }, { 0, s }, { -s * 0.25f, 0 } };
            neon_poly(r, spindle, 4, p, tune.vector_line_width, WEAVER_COLOR);
            renderer_line(r, vec2(p.x - SDL_cosf(turn) * s, p.y), vec2(p.x + SDL_cosf(turn) * s, p.y), tune.vector_line_width * 0.6f, WEAVER_COLOR);
        }
    }
}

void world_draw_blight(Renderer *r, const Art *art, Vec2 c, float s, float lit, float time, int cell)
{
    const Texture *tex = art_get(art, ART_CRYSTAL_BLIGHT);
    float pulse = 0.5f + 0.5f * SDL_sinf(time * 3.0f + (float)cell);
    renderer_glow(r, c, s * 0.9f, color_with_alpha(WISP_COLOR, (0.12f + 0.1f * pulse) * lit));
    if (tex != NULL) {
        /* The rot oozes: the flow shader, each crystal on its own clock. */
        renderer_flow_sprite(r, tex, c, s, s * (float)tex->height / (float)tex->width, color_scale(WHITE, lit),
                             time * 3.0f + (float)cell * 0.37f, 0.02f, 0.3f);
        return;
    }
    float h = s * 0.5f, k = h * 0.45f;
    const Vec2 outer[4] = { { 0, -h }, { h, 0 }, { 0, h }, { -h, 0 } };
    const Vec2 inner[4] = { { 0, -k }, { k, 0 }, { 0, k }, { -k, 0 } };
    neon_poly(r, outer, 4, c, tune.vector_line_width, color_scale(WISP_DARK, lit));
    neon_poly(r, inner, 4, c, tune.vector_line_width * 0.7f, color_scale(WISP_COLOR, lit * (0.6f + 0.4f * pulse)));
}

void world_draw_critters_under(const World *w, Renderer *r)
{
    draw_threads(w, r);
}

void world_draw_critters(const World *w, Renderer *r, const Art *art, float alpha)
{
    draw_seeds(w, r, art);
    draw_sowers(w, r, art, alpha);
    draw_wisps(w, r, art, alpha);
    draw_weavers(w, r, art, alpha);
}
