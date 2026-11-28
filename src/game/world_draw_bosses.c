/* =============================================================================
 * game/world_draw_bosses.c: drawing the four guardians that aren't Coils
 * (the other half of world_bosses.c and the world_boss_*.c files), and the
 * Abyss Lantern's DARKNESS
 *
 * Each guardian has its sprites and a vector shape for when they are
 * missing or GRAPHICS = VECTORS. What the player must be able to READ comes
 * first: is the weak point open (bright, glowing) or closed (dim)? Which
 * rows will the Lantern pull, which ring does the Heart want healed, how
 * near is a vine?
 *
 * THE DARKNESS is a black sheet over the field with holes of light in it.
 * The renderer has no "erase" blend, so the sheet is drawn as a GRID of
 * rectangles, one per cell, each corner as opaque as that spot is far from
 * every light (renderer_rect_gradient blends between the corners). Lights:
 * the lit lure, the Pruner, shots, bright lumens, Coils, capsules, and any
 * crystal that has just been hit.
 * It is drawn after the field and before the Pruner, the lure and the HUD.
 * Nothing here changes the World.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/tuning.h"
#include "render/neon.h"

static const Color WHITE       = { 1.0f, 1.0f, 1.0f, 1.0f };
static const Color PETAL_COLOR = { 1.0f, 0.3f, 0.4f, 1.0f };     /* ember rose */
static const Color HEART_GLOW  = { 1.0f, 0.75f, 0.45f, 1.0f };   /* an open weak point glows warm, whoever it is */
static const Color SEED_COLOR  = { 1.0f, 0.6f, 0.25f, 1.0f };
static const Color REEF_COLOR  = { 0.35f, 0.9f, 1.0f, 1.0f };    /* the Lantern's body */
static const Color LURE_COLOR  = { 0.75f, 1.0f, 0.95f, 1.0f };
static const Color VINE_COLOR  = { 0.5f, 1.0f, 0.35f, 1.0f };    /* circuit green */
static const Color BLIGHT_COLOR = { 0.6f, 0.95f, 0.35f, 1.0f };  /* the Heart's sick green */
static const Color HEALED_COLOR = { 0.6f, 0.95f, 1.0f, 1.0f };   /* a ring made clean */

enum { PETALS = 8 };

/* How much of the guardian shows: it fades in on the intro card. */
static float presence(const World *w)
{
    if (w->phase != PHASE_WAVE_INTRO) return 1.0f;
    return SDL_clamp(w->phase_time / SDL_max(tune.boss_intro_fade, 0.01f), 0.0f, 1.0f);
}

/* x the brightness: a flash for a moment after a hit (gentler with Reduce
 * Flashing on). */
static float hurt(const World *w, const Renderer *r)
{
    if (w->boss.flash <= 0.0f) return 1.0f;
    return r->style.reduce_flashing ? 1.15f : 1.5f;
}

/* --- the Bloom Matriarch --------------------------------------------------- */

static void draw_matriarch(const World *w, Renderer *r, const Art *art, Vec2 at, float show)
{
    const Boss *b = &w->boss;
    const float size = tune.matriarch_draw_size;
    /* 0 folded shut .. 1 spread: the petals move over a third of a second. */
    const float total = b->open ? tune.matriarch_open_time[b->phase] : tune.matriarch_closed_time[b->phase];
    const float moved = SDL_clamp((total - b->state_time) / 0.33f, 0.0f, 1.0f);
    const float spread = w->phase != PHASE_PLAYING ? 0.0f : b->open ? moved : 1.0f - moved;
    const float beat = 0.5f + 0.5f * SDL_sinf(w->time * 5.0f);
    const float lit = show * hurt(w, r);
    if (spread > 0.0f) renderer_glow(r, at, size * 0.55f, color_with_alpha(HEART_GLOW, 0.5f * spread * (0.6f + 0.4f * beat) * show));
    const Texture *core = art_get(art, ART_MATRIARCH_CORE), *petal = art_get(art, ART_MATRIARCH_PETAL);
    Color core_tint = color_with_alpha(color_scale(WHITE, (0.45f + 0.75f * spread) * lit), show);
    if (core != NULL) {
        world_draw_sprite_fit(r, core, at, size * 0.6f, w->time * 0.15f, core_tint);
    } else {
        world_draw_ngon(r, at, size * 0.2f, 8, w->time * 0.15f, tune.vector_line_width * 1.4f, color_scale(HEART_GLOW, (0.4f + 0.9f * spread) * lit));
        renderer_glow(r, at, size * 0.1f, color_scale(HEART_GLOW, (0.3f + 1.5f * spread) * lit));
    }
    /* Eight petals round it. Shut, they lie over the heart; open, they
     * stand out from it and turn aside, and the heart shows between them. */
    for (int i = 0; i < PETALS; i++) {
        const float a = (float)i * 2.0f * SDL_PI_F / (float)PETALS + 0.1f * SDL_sinf(w->time * 0.7f);
        const Vec2 dir = vec2(SDL_cosf(a), SDL_sinf(a));
        const Vec2 p = vec2_add(at, vec2_scale(dir, size * (0.2f + 0.3f * spread)));
        const float turn = a + SDL_PI_F * 0.5f + spread * 0.5f;   /* the sprite's tip points up: turn it outwards */
        const float len = size * (0.5f - 0.1f * spread);
        Color tint = color_with_alpha(color_scale(WHITE, (1.0f - 0.35f * spread) * lit), show);
        if (petal != NULL) {
            world_draw_sprite_fit(r, petal, p, len, turn, tint);
        } else {
            const Vec2 side = vec2(-dir.y, dir.x);
            const Vec2 tip = vec2_add(p, vec2_scale(dir, len * 0.5f)), base = vec2_sub(p, vec2_scale(dir, len * 0.5f));
            const Vec2 l = vec2_add(p, vec2_scale(side, len * 0.16f)), rr = vec2_sub(p, vec2_scale(side, len * 0.16f));
            const Color c = color_scale(PETAL_COLOR, (1.0f - 0.35f * spread) * lit);
            neon_line(r, base, l, tune.vector_line_width, c);
            neon_line(r, l, tip, tune.vector_line_width, c);
            neon_line(r, tip, rr, tune.vector_line_width, c);
            neon_line(r, rr, base, tune.vector_line_width, c);
        }
    }
}

static void draw_boss_seeds(const World *w, Renderer *r, const Art *art, float alpha)
{
    const Texture *tex = art_get(art, ART_SEED);
    for (int i = 0; i < BOSS_SEED_MAX; i++) {
        const BossSeed *s = &w->boss.seeds[i];
        if (!s->active) continue;
        Vec2 p = vec2_lerp(s->prev_pos, s->pos, alpha);
        float pulse = 0.7f + 0.3f * SDL_sinf(w->time * 14.0f + (float)i);
        renderer_glow(r, p, tune.matriarch_seed_radius * 1.4f, color_with_alpha(SEED_COLOR, 0.45f * pulse));
        renderer_glow(r, s->target, GRID_CELL * 0.45f, color_with_alpha(SEED_COLOR, 0.12f * pulse));   /* where it will land */
        if (tex != NULL) world_draw_sprite_fit(r, tex, p, tune.matriarch_seed_radius * 1.5f, w->time * 3.0f, color_scale(SEED_COLOR, 1.2f));
        else world_draw_ngon(r, p, tune.matriarch_seed_radius * 0.55f, 4, w->time * 3.0f, tune.vector_line_width, color_scale(SEED_COLOR, 1.3f * pulse));
    }
}

/* --- the Abyss Lantern ----------------------------------------------------- */

static void draw_lantern_body(const World *w, Renderer *r, const Art *art, Vec2 at, Vec2 lure, float show)
{
    const Boss *b = &w->boss;
    const float size = tune.lantern_draw_size;
    const float lit = (b->open ? 0.9f : 0.4f) * show * hurt(w, r);   /* hidden: a dim shape, if any light finds it */
    const Texture *tex = art_get(art, ART_ABYSS_LANTERN);
    neon_line(r, vec2(at.x, at.y + size * 0.1f), lure, tune.vector_line_width * 0.7f, color_scale(REEF_COLOR, 0.5f * lit));   /* the lure's stalk */
    if (tex != NULL) {
        world_draw_sprite_fit(r, tex, at, size, 0.05f * SDL_sinf(w->time * 0.9f), color_with_alpha(color_scale(WHITE, lit), show));
        return;
    }
    /* Vector: a dome (half a ring of straight pieces) and trailing tentacles. */
    enum { PIECES = 10 };
    Vec2 last = vec2(at.x - size * 0.45f, at.y);
    for (int i = 1; i <= PIECES; i++) {
        float a = SDL_PI_F + (float)i / (float)PIECES * SDL_PI_F;
        Vec2 next = vec2(at.x + SDL_cosf(a) * size * 0.45f, at.y + SDL_sinf(a) * size * 0.3f);
        neon_line(r, last, next, tune.vector_line_width * 1.3f, color_scale(REEF_COLOR, lit));
        last = next;
    }
    neon_line(r, vec2(at.x - size * 0.45f, at.y), vec2(at.x + size * 0.45f, at.y), tune.vector_line_width, color_scale(REEF_COLOR, lit));
    for (int i = -2; i <= 2; i++) {
        float x = at.x + (float)i * size * 0.14f, sway = SDL_sinf(w->time * 1.7f + (float)i) * size * 0.05f;
        neon_line(r, vec2(x, at.y), vec2(x + sway, at.y + size * 0.3f), tune.vector_line_width * 0.7f, color_scale(REEF_COLOR, 0.6f * lit));
    }
}

static void draw_lure(const World *w, Renderer *r, const Art *art, Vec2 lure, float show)
{
    const Boss *b = &w->boss;
    const float radius = tune.lantern_lure_radius;
    const float pulse = 0.7f + 0.3f * SDL_sinf(w->time * 6.0f);
    const float lit = (b->open ? 1.0f + 0.4f * pulse : 0.12f) * show * hurt(w, r);
    if (b->open) renderer_glow(r, lure, radius * 3.0f, color_with_alpha(LURE_COLOR, 0.5f * pulse * show));
    const Texture *tex = art_get(art, ART_ABYSS_LURE);
    if (tex != NULL) {
        world_draw_sprite_fit(r, tex, lure, radius * 2.6f, 0.0f, color_with_alpha(color_scale(WHITE, lit), show));
    } else {
        world_draw_ngon(r, lure, radius, 6, SDL_PI_F / 6.0f, tune.vector_line_width * 1.3f, color_scale(REEF_COLOR, lit));
        renderer_glow(r, lure, radius * 0.6f, color_scale(LURE_COLOR, lit));
    }
}

/* The rows about to be pulled: bands of light with arrows running the way
 * they will go, brighter as the moment comes. */
static void draw_pull_warning(const World *w, Renderer *r)
{
    const Boss *b = &w->boss;
    if (b->pull_warn <= 0.0f) return;
    const float k = 1.0f - b->pull_warn / SDL_max(tune.lantern_pull_warn, 0.01f);
    const float pulse = r->style.reduce_flashing ? 0.7f : 0.5f + 0.5f * SDL_sinf(w->time * 16.0f);
    const float d = (float)b->pull_dir;
    for (int i = 0; i < tune.lantern_pull_rows; i++) {
        const float y = grid_cell_center(0, b->pull_row + i).y;
        renderer_rect(r, vec2((float)GAME_WIDTH * 0.5f, y), (float)GAME_WIDTH, GRID_CELL * 0.9f, color_with_alpha(REEF_COLOR, (0.06f + 0.14f * k) * (0.6f + 0.4f * pulse)));
        for (int n = 0; n < 12; n++) {
            float x = SDL_fmodf((float)n * 160.0f + d * w->time * 240.0f + 4.0f * (float)GAME_WIDTH, (float)GAME_WIDTH);
            const Color c = color_scale(REEF_COLOR, 0.5f + k + 0.4f * pulse);
            neon_line(r, vec2(x - d * 12.0f, y - 10.0f), vec2(x + d * 6.0f, y), tune.vector_line_width, c);
            neon_line(r, vec2(x + d * 6.0f, y), vec2(x - d * 12.0f, y + 10.0f), tune.vector_line_width, c);
        }
    }
}

/* --- Tanglewood ------------------------------------------------------------ */

static void draw_vines(const World *w, Renderer *r, const Art *art, float show)
{
    const Boss *b = &w->boss;
    const Texture *tex = art_get(art, ART_TANGLEWOOD_VINE);
    const int top = tune.coil_entry_row + 1, root = grid_root_row();
    for (int i = 0; i < BOSS_VINE_MAX; i++) {
        const BossVine *v = &b->vines[i];
        if (!v->active) continue;
        const Vec2 node = grid_cell_center(v->col, top);
        /* The nearer the root zone, the faster its tip pulses. */
        const float near = (float)v->length / (float)SDL_max(root - top, 1);
        const float pulse = 0.6f + 0.4f * SDL_sinf(w->time * (4.0f + 14.0f * near) + (float)i);
        for (int n = 1; n <= v->length; n++) {
            const Vec2 c = grid_cell_center(v->col, top + n);
            const bool tip = n == v->length;
            const Color tint = color_with_alpha(color_scale(tip ? WHITE : VINE_COLOR, tip ? 1.0f + pulse : 0.75f), show * 0.85f);
            if (tex != NULL) {
                world_draw_sprite_fit(r, tex, c, GRID_CELL * 1.15f, (n % 2 == 0) ? 0.0f : SDL_PI_F, tint);
            } else {
                const float bend = (n % 2 == 0 ? 1.0f : -1.0f) * GRID_CELL * 0.18f;
                neon_line(r, vec2(c.x, c.y - GRID_CELL * 0.5f), vec2(c.x + bend, c.y), tune.vector_line_width, tint);
                neon_line(r, vec2(c.x + bend, c.y), vec2(c.x, c.y + GRID_CELL * 0.5f), tune.vector_line_width, tint);
            }
            if (tip) renderer_glow(r, c, GRID_CELL * 0.7f, color_with_alpha(VINE_COLOR, 0.5f * pulse * show));
        }
        /* The root: the thing to shoot. A bright node with a pip for each hit it still takes. */
        renderer_glow(r, node, tune.tangle_root_radius * 1.5f, color_with_alpha(HEART_GLOW, 0.55f * show));
        world_draw_ngon(r, node, tune.tangle_root_radius * 0.6f, 6, w->time * 1.5f, tune.vector_line_width * 1.3f, color_scale(HEART_GLOW, 1.4f * show));
        for (int h = 0; h < v->hits; h++) {
            renderer_glow(r, vec2(node.x + ((float)h - (float)(v->hits - 1) * 0.5f) * 12.0f, node.y - tune.tangle_root_radius), 5.0f, color_scale(WHITE, 1.5f * show));
        }
    }
}

static void draw_tanglewood(const World *w, Renderer *r, const Art *art, Vec2 at, float show)
{
    const Boss *b = &w->boss;
    const float size = tune.tangle_draw_size;
    const float beat = 0.5f + 0.5f * SDL_sinf(w->time * 7.0f);
    const float lit = (b->open ? 1.0f + 0.2f * beat : 0.5f) * show * hurt(w, r);
    if (b->open) renderer_glow(r, at, size * 0.6f, color_with_alpha(HEART_GLOW, 0.28f * (0.6f + 0.4f * beat) * show));
    const Texture *tex = art_get(art, ART_TANGLEWOOD_CORE);
    const float turn = w->time * (b->open ? 0.9f : 0.2f);   /* wound tight it barely turns; recoiling, it spins */
    if (tex != NULL) {
        world_draw_sprite_fit(r, tex, at, size, turn, color_with_alpha(color_scale(WHITE, lit), show));
    } else {
        for (int i = 0; i < 3; i++) world_draw_ngon(r, at, size * (0.42f - 0.1f * (float)i), 7, turn * (i % 2 == 0 ? 1.0f : -1.3f), tune.vector_line_width * 1.2f, color_scale(VINE_COLOR, lit));
        renderer_glow(r, at, size * 0.12f, color_scale(b->open ? HEART_GLOW : VINE_COLOR, lit));
    }
}

/* --- the Blight Heart ------------------------------------------------------ */

/* The lower half of a circle of 'cells' cells round 'at', as short lines. */
static void draw_half_ring(Renderer *r, Vec2 at, float cells, float width, Color color)
{
    enum { PIECES = 28 };
    const float radius = cells * GRID_CELL;
    Vec2 last = vec2(at.x + radius, at.y);
    for (int i = 1; i <= PIECES; i++) {
        float a = (float)i / (float)PIECES * SDL_PI_F;
        Vec2 next = vec2(at.x + SDL_cosf(a) * radius, at.y + SDL_sinf(a) * radius);
        if (i % 2 == 1) neon_line(r, last, next, width, color);   /* dashed: every other piece */
        last = next;
    }
}

static void draw_heart(const World *w, Renderer *r, const Art *art, Vec2 at, float show)
{
    const Boss *b = &w->boss;
    const float size = tune.heart_draw_size;
    const float beat = SDL_powf(0.5f + 0.5f * SDL_sinf(w->time * (b->open ? 9.0f : 4.0f)), 3.0f);   /* a sharp thump, not a sine */
    const float lit = (b->open ? 1.0f + 0.25f * beat : 0.55f + 0.15f * beat) * show * hurt(w, r);
    /* The rings, from the outside in: healed ones clean and faint, the
     * active one in the blight's colour, pulsing, with its count as pips. */
    for (int ring = 0; ring < tune.heart_rings && !b->open && w->phase == PHASE_PLAYING; ring++) {
        const float inner = tune.heart_ring_first + (float)(tune.heart_rings - 1 - ring) * tune.heart_ring_width;
        const bool active = ring == b->ring, healed = ring < b->ring;
        const Color c = healed ? color_with_alpha(HEALED_COLOR, 0.25f) : color_with_alpha(BLIGHT_COLOR, active ? 0.5f + 0.4f * beat : 0.12f);
        draw_half_ring(r, at, inner + tune.heart_ring_width, tune.vector_line_width * (active ? 1.4f : 0.8f), c);
        if (active) draw_half_ring(r, at, inner, tune.vector_line_width, color_with_alpha(BLIGHT_COLOR, 0.3f));
    }
    if (b->open) renderer_glow(r, at, size * 0.7f, color_with_alpha(HEART_GLOW, 0.3f * (0.6f + 0.4f * beat) * show));
    const Texture *tex = art_get(art, ART_BLIGHT_HEART);
    const float s = size * (1.0f + 0.06f * beat);
    if (tex != NULL) {
        world_draw_sprite_fit(r, tex, at, s, 0.0f, color_with_alpha(color_scale(WHITE, lit), show));
    } else {
        world_draw_ngon(r, at, s * 0.38f, 6, SDL_PI_F / 6.0f, tune.vector_line_width * 1.5f, color_scale(b->open ? HEART_GLOW : BLIGHT_COLOR, lit));
        world_draw_ngon(r, at, s * 0.22f, 6, 0.0f, tune.vector_line_width, color_scale(BLIGHT_COLOR, lit));
        renderer_glow(r, at, s * 0.14f, color_scale(b->open ? HEART_GLOW : BLIGHT_COLOR, lit * 1.5f));
    }
    /* What is left to cleanse in the active ring: pips under the heart. */
    const int need = tune.heart_cleanse_need[b->phase];
    for (int i = 0; i < need && !b->open && w->phase == PHASE_PLAYING; i++) {
        const Vec2 p = vec2(at.x + ((float)i - (float)(need - 1) * 0.5f) * 18.0f, at.y + size * 0.5f);
        renderer_glow(r, p, 7.0f, i < b->ring_cleansed ? color_scale(HEALED_COLOR, 1.6f) : color_with_alpha(BLIGHT_COLOR, 0.5f));
    }
}

/* --- all of them ----------------------------------------------------------- */

void world_draw_bosses(const World *w, Renderer *r, const Art *art, float alpha)
{
    const Boss *b = &w->boss;
    if (!w->guardian || !b->alive || b->kind == GUARDIAN_WYRM) return;
    const Vec2 at = vec2_lerp(b->prev_pos, b->pos, alpha), weak = vec2_lerp(b->weak_prev, b->weak, alpha);
    const float show = presence(w);
    switch ((GuardianKind)b->kind) {
    case GUARDIAN_MATRIARCH:
        draw_matriarch(w, r, art, at, show);
        draw_boss_seeds(w, r, art, alpha);
        break;
    case GUARDIAN_LANTERN:
        draw_lantern_body(w, r, art, at, weak, show);   /* (its lure is drawn over the darkness) */
        break;
    case GUARDIAN_TANGLEWOOD:
        draw_vines(w, r, art, show);
        draw_tanglewood(w, r, art, at, show);
        break;
    case GUARDIAN_HEART:
        draw_heart(w, r, art, at, show);
        break;
    case GUARDIAN_WYRM:
    case GUARDIAN_COUNT:
    default: break;
    }
}

/* --- the darkness ---------------------------------------------------------- */

typedef struct Light {
    Vec2  pos;
    float radius;
} Light;

enum { LIGHT_MAX = 96 };

static void add_light(Light *lights, int *count, Vec2 pos, float radius)
{
    if (*count < LIGHT_MAX) lights[(*count)++] = (Light){ pos, radius };
}

/* Everything that glows in the dark, into lights[]; returns how many. */
static int gather_lights(const World *w, Light *lights, float alpha, bool lantern)
{
    const Boss *b = &w->boss;
    int n = 0;
    if (lantern && b->open) add_light(lights, &n, vec2_lerp(b->weak_prev, b->weak, alpha), tune.lantern_light_lure);
    /* The Pruner's own light: the Lantern's fight and a DARK GROVE each have their radius. */
    const float own = lantern ? tune.lantern_light_pruner : tune.mod_dark_light;
    if (w->pruner.alive) add_light(lights, &n, vec2_lerp(w->pruner.prev_pos, w->pruner.pos, alpha), own);
    const float small = tune.lantern_light_small;
    for (int i = 0; i < PRUNER_SHOT_MAX; i++) {
        const Shot *s = &w->pruner.shots[i];
        if (s->active) add_light(lights, &n, vec2_lerp(s->prev_pos, s->pos, alpha), small);
    }
    for (int i = 0; i < CAPSULE_MAX; i++) {
        if (w->rewards.capsules[i].active) add_light(lights, &n, w->rewards.capsules[i].pos, small);
    }
    for (int k = 0; k < COIL_MAX; k++) {
        const Coil *c = &w->coils.coils[k];
        if (!c->active) continue;
        /* Every segment glows a little (a body you can't see would be an unfair death), the head more. */
        for (int s = c->first; s < c->first + c->count; s++) {
            if (w->coils.segs[s].alive) add_light(lights, &n, coil_segment_pos(&w->coils, s, c->progress), s == c->first ? small : small * 0.7f);
        }
    }
    for (int row = 0; row < GRID_ROWS; row++) {
        for (int col = 0; col < GRID_COLS; col++) {
            const bool glows = w->grid.cells[row][col] == CELL_LUMEN && !w->grid.dimmed[row][col] && !w->grid.blight[row][col];
            if (glows || w->grid.flash[row][col] > 0) add_light(lights, &n, grid_cell_center(col, row), small * (glows ? 0.7f : 1.0f));
        }
    }
    return n;
}

/* How dark point p is: 'dark' away from every light, less inside one
 * (smoothly: 0 at a light's middle, full at its edge). */
static float dark_at(Vec2 p, const Light *lights, int count, float dark)
{
    float lit = 0.0f;
    for (int i = 0; i < count; i++) {
        Vec2 d = vec2_sub(p, lights[i].pos);
        float k = 1.0f - SDL_sqrtf(d.x * d.x + d.y * d.y) / lights[i].radius;
        if (k > lit) lit = k;
    }
    lit = SDL_clamp(lit * 1.6f, 0.0f, 1.0f);
    return dark * (1.0f - lit * lit * (3.0f - 2.0f * lit));   /* "smoothstep": an S-curve, soft at both ends */
}

void world_draw_boss_dark(const World *w, Renderer *r, const Art *art, float alpha)
{
    const Boss *b = &w->boss;
    const bool lantern = w->guardian && b->alive && b->kind == GUARDIAN_LANTERN;
    /* Two things darken the field: the Abyss Lantern's fight, and the DARK
     * GROVE modifier (World.dark, world_waves.c). The darker one wins. */
    const float dark = SDL_max(lantern ? b->dark : 0.0f, w->dark);
    if (dark > 0.01f) {
        Light lights[LIGHT_MAX];
        const int count = gather_lights(w, lights, alpha, lantern);
        /* One row of corner values at a time: 'above' is the row of corners
         * over the cells being drawn, 'below' the row under them. Static:
         * two small arrays reused every frame instead of 49 x 28 on the stack. */
        static float above[GRID_COLS + 1], below[GRID_COLS + 1];
        for (int col = 0; col <= GRID_COLS; col++) above[col] = dark_at(vec2((float)col * GRID_CELL, 0.0f), lights, count, dark);
        for (int row = 0; row < GRID_ROWS; row++) {
            const float y0 = (float)row * GRID_CELL, y1 = y0 + GRID_CELL;
            for (int col = 0; col <= GRID_COLS; col++) below[col] = dark_at(vec2((float)col * GRID_CELL, y1), lights, count, dark);
            for (int col = 0; col < GRID_COLS; col++) {
                const Color corners[4] = { { 0, 0, 0, above[col] }, { 0, 0, 0, above[col + 1] }, { 0, 0, 0, below[col + 1] }, { 0, 0, 0, below[col] } };
                if (above[col] + above[col + 1] + below[col] + below[col + 1] < 0.01f) continue;   /* fully lit: nothing to draw */
                renderer_rect_gradient(r, vec2((float)col * GRID_CELL, y0), vec2((float)(col + 1) * GRID_CELL, y1), corners);
            }
            SDL_memcpy(above, below, sizeof above);
        }
    }
    if (!lantern) return;
    draw_pull_warning(w, r);
    draw_lure(w, r, art, vec2_lerp(b->weak_prev, b->weak, alpha), presence(w));
}
