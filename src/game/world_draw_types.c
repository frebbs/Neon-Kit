/* =============================================================================
 * game/world_draw_types.c: how M6 / M7's new things look (drawing only)
 *
 * The mirror and thorn crystals' vector shapes, the mark a broken thorn
 * leaves, and the three Coil types. Like the rest of world_draw*.c, nothing
 * here changes the World, and everything has two looks: a generated sprite
 * if its file is there (art_get returns NULL otherwise) and a hand-made
 * vector shape, so the game looks right with no asset files at all.
 *
 * How each Coil type tells you what it is:
 *   ARMOURED  bronze; its head wears a plate (its own sprite, or a ring),
 *             and every hit the plate has taken is a bright CRACK across it.
 *   PHASE     ice blue; the segments under its wave of light are drawn
 *             faint (tune.phase_ghost_alpha) with a thin outline: "a shot
 *             goes through this one".
 *   ROOT      blight green, with a sickly glow under every segment.
 * Every typed segment also has a glow and a thin ring in its type's colour.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "game/tuning.h"
#include "render/neon.h"

/* Art direction: colours stay in code. Indexed by CoilType. TINTS multiply
 * the (pink) Coil sprites; LINES are the vector shapes' own colours. */
static const Color TYPE_TINT[COIL_TYPE_COUNT] = {
    [COIL_PLAIN]    = { 1.0f, 1.0f, 1.0f, 1.0f },
    [COIL_ARMOURED] = { 1.0f, 0.78f, 0.5f, 1.0f },
    [COIL_PHASE]    = { 0.55f, 0.85f, 1.0f, 1.0f },
    [COIL_ROOT]     = { 0.6f, 1.0f, 0.45f, 1.0f },
};
static const Color TYPE_LINE[COIL_TYPE_COUNT] = {
    [COIL_PLAIN]    = { 1.0f, 0.3f, 0.85f, 1.0f },
    [COIL_ARMOURED] = { 1.0f, 0.62f, 0.25f, 1.0f },
    [COIL_PHASE]    = { 0.4f, 0.85f, 1.0f, 1.0f },
    [COIL_ROOT]     = { 0.5f, 1.0f, 0.3f, 1.0f },
};
static const Color MIRROR_COLOR = { 0.85f, 0.95f, 1.0f, 1.0f };
static const Color THORN_COLOR  = { 0.85f, 0.2f, 0.5f, 1.0f };
static const Color THORN_INNER  = { 0.45f, 0.1f, 0.3f, 1.0f };
static const Color WHITE        = { 1.0f, 1.0f, 1.0f, 1.0f };

Color world_coil_type_color(int type)
{
    return TYPE_LINE[SDL_clamp(type, 0, COIL_TYPE_COUNT - 1)];
}

void world_draw_special_crystal(Renderer *r, CellKind kind, Vec2 c, float s, float lit, bool flash)
{
    const float h = s * 0.5f;
    if (kind == CELL_MIRROR) {
        /* A diamond with a chevron inside: its two arms point the two ways a shot can leave. */
        const Vec2 outer[4] = { { 0, -h }, { h, 0 }, { 0, h }, { -h, 0 } };
        const Color col = color_scale(flash ? WHITE : MIRROR_COLOR, lit);
        neon_poly(r, outer, 4, c, tune.vector_line_width, col);
        neon_line(r, vec2(c.x, c.y + h * 0.3f), vec2(c.x - h * 0.45f, c.y - h * 0.15f), tune.vector_line_width * 0.7f, col);
        neon_line(r, vec2(c.x, c.y + h * 0.3f), vec2(c.x + h * 0.45f, c.y - h * 0.15f), tune.vector_line_width * 0.7f, col);
        return;
    }
    /* A thorn: a six-pointed spiky star (long and short corners in turn) round a dark core. */
    enum { POINTS = 12 };
    Vec2 star[POINTS];
    for (int i = 0; i < POINTS; i++) {
        float a = (float)i * 2.0f * SDL_PI_F / (float)POINTS - SDL_PI_F * 0.5f;
        float radius = (i % 2 == 0) ? h : h * 0.45f;
        star[i] = vec2(SDL_cosf(a) * radius, SDL_sinf(a) * radius);
    }
    neon_poly(r, star, POINTS, c, tune.vector_line_width, color_scale(flash ? WHITE : THORN_COLOR, lit));
    world_draw_ngon(r, c, h * 0.22f, 6, 0.0f, tune.vector_line_width * 0.7f, color_scale(THORN_INNER, lit));
}

void world_draw_mirror_glint(Renderer *r, Vec2 c, float s, float lit, float time, int cell)
{
    /* A short slanted stroke of light sliding from side to side; each
     * mirror a little out of step with its neighbours ('cell'). */
    float slide = SDL_sinf(time * tune.mirror_glint_speed + (float)cell) * s * 0.22f;
    Vec2 a = vec2(c.x + slide - s * 0.08f, c.y + s * 0.16f), b = vec2(c.x + slide + s * 0.08f, c.y - s * 0.16f);
    neon_line(r, a, b, tune.vector_line_width * 0.6f, color_scale(WHITE, 0.8f * lit));
}

void world_draw_barren(const World *w, Renderer *r, float dim)
{
    const float k = GRID_CELL * 0.18f;
    const Color scar = color_with_alpha(THORN_COLOR, 0.28f * dim);
    for (int row = 0; row < GRID_ROWS; row++) {
        for (int col = 0; col < GRID_COLS; col++) {
            if (!w->grid.barren[row][col]) continue;
            Vec2 c = grid_cell_center(col, row);
            /* A small cross: plain lines, not neon (it should barely be there). */
            renderer_line(r, vec2(c.x - k, c.y - k), vec2(c.x + k, c.y + k), tune.vector_line_width * 0.6f, scar);
            renderer_line(r, vec2(c.x - k, c.y + k), vec2(c.x + k, c.y - k), tune.vector_line_width * 0.6f, scar);
        }
    }
}

/* The cracks on an Armoured head's plate: one more for every hit it has
 * taken. Drawn over the sprite too, so the damage shows either way. */
static void draw_plate_cracks(Renderer *r, Vec2 p, float s, int hits_taken)
{
    /* Each crack is a bent line: three points, given as shares of the head's size. */
    static const Vec2 CRACKS[3][3] = {
        { { -0.30f, -0.34f }, { -0.06f, -0.04f }, { -0.22f, 0.26f } },
        { { 0.34f, -0.22f },  { 0.08f, 0.02f },   { 0.26f, 0.32f } },
        { { -0.04f, -0.40f }, { 0.10f, -0.14f },  { -0.02f, 0.10f } },
    };
    for (int i = 0; i < SDL_min(hits_taken, 3); i++) {
        for (int k = 0; k < 2; k++) {
            neon_line(r, vec2(p.x + CRACKS[i][k].x * s, p.y + CRACKS[i][k].y * s),
                      vec2(p.x + CRACKS[i][k + 1].x * s, p.y + CRACKS[i][k + 1].y * s), tune.vector_line_width * 0.6f, color_scale(WHITE, 1.5f));
        }
    }
}

/* The head of a typed Coil. 'tint' already carries the pulse and a ghost's faintness. */
static void draw_typed_head(const World *w, Renderer *r, const Art *art, const Coil *c, int index, Vec2 p, Color tint, float solid)
{
    const CoilSegment *h = &w->coils.segs[index];
    const float s = GRID_CELL * tune.coil_draw_scale * tune.coil_head_scale;
    const Color line = color_scale(TYPE_LINE[c->type], solid);
    /* 'armour' counts the head itself as its last point (world_coils.c): more than 1 = a plate is on. */
    const bool plated = c->type == COIL_ARMOURED && h->armour > 1;
    const bool ghost = solid < 1.0f;
    if (!ghost) world_draw_head_glow(r, &w->coils, index, p, s);   /* a ghost head has no bright spot: it is not really there */
    const Texture *plain = art_get(art, ART_COIL_HEAD);
    const Texture *tex = plated ? art_get(art, ART_COIL_HEAD_ARMOURED) : plain;
    bool own_plate_art = plated && tex != NULL;
    if (tex == NULL) tex = plain;   /* no armoured sprite: the ordinary head, with a vector plate round it */
    if (tex != NULL) {
        world_draw_sprite_fit(r, tex, p, own_plate_art ? s * 1.15f : s, 0.0f, tint);
    } else {
        world_draw_ngon(r, p, s * 0.5f, 6, 0.0f, tune.vector_line_width, line);
        renderer_glow(r, p, s * 0.16f, color_scale(line, 1.6f));
    }
    if (ghost) {   /* a clear, steady ring: "this is a ghost, shots pass through" */
        world_draw_ngon(r, p, s * 0.5f, 8, w->time * tune.coil_spin_speed, tune.vector_line_width * 0.6f, color_scale(TYPE_LINE[COIL_PHASE], 0.8f));
    }
    if (!plated) return;
    if (!own_plate_art) world_draw_ngon(r, p, s * 0.62f, 8, SDL_PI_F / 8.0f, tune.vector_line_width * 1.5f, line);
    /* A plate grown after a cut starts thinner than the first one, so the
     * hits taken are counted from the larger of the two tuning values. */
    int full = SDL_max(tune.armoured_plate_hits, tune.armoured_split_plate_hits);
    draw_plate_cracks(r, p, s, full - (h->armour - 1));
}

void world_draw_typed_segment(const World *w, Renderer *r, const Art *art, const Coil *c, int index, Vec2 p, float pulse)
{
    const CoilField *f = &w->coils;
    const bool ghost = coil_segment_ghost(f, index);
    const float solid = ghost ? tune.phase_ghost_alpha : 1.0f;
    const float size = GRID_CELL * tune.coil_draw_scale;
    const float turn = w->time * tune.coil_spin_speed + (float)index;
    /* The sprite's tint: the type's colour, brightened by the pulse running
     * down the Coil, and faded (alpha) for a ghost. */
    Color tint = color_scale(TYPE_TINT[c->type], pulse);
    tint = color_with_alpha(tint, solid);
    /* A glow in the type's colour under every segment: the sprites are pink,
     * and a tint alone can't turn pink into green or ice blue. */
    renderer_glow(r, p, size * 0.6f, color_with_alpha(TYPE_LINE[c->type], (c->type == COIL_ROOT ? 0.4f : 0.28f) * solid));
    if (index == c->first) {
        draw_typed_head(w, r, art, c, index, p, tint, solid);
        return;
    }
    const Texture *tex = art_get(art, ART_COIL_SEGMENT);
    if (tex != NULL) {
        renderer_sprite(r, tex, p, size, size, turn, tint);
        /* ...and a thin ring of it round the bead, so the type reads on every segment. */
        if (!ghost) world_draw_ngon(r, p, size * 0.5f, 8, turn, tune.vector_line_width * 0.45f, color_scale(TYPE_LINE[c->type], 0.9f));
    } else {
        world_draw_ngon(r, p, size * 0.5f, 8, turn, tune.vector_line_width, color_scale(TYPE_LINE[c->type], pulse * solid));
        if (!ghost) renderer_glow(r, p, size * 0.2f, TYPE_LINE[c->type]);
    }
    /* A ghost keeps a thin outline, so you can see a segment IS there (it still kills on touch). */
    if (ghost) world_draw_ngon(r, p, size * 0.46f, 8, turn, tune.vector_line_width * 0.4f, color_scale(TYPE_LINE[COIL_PHASE], 0.5f));
}
