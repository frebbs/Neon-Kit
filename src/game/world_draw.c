/* =============================================================================
 * game/world_draw.c: drawing a World (the other half of world.h)
 *
 * Nothing here changes the World: it only reads it. Everything that moves
 * is drawn BETWEEN its last and current position ('alpha', 0..1), so the
 * picture is smooth on any monitor although the rules tick 60 times a second.
 *
 * Each thing has two looks: a generated sprite (Settings > Graphics:
 * SPRITES) and a hand-made vector shape, used when sprites are off or a
 * file is missing. The rules never know which is on screen.
 * ============================================================================= */

#include "game/world.h"
#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/backdrop.h"
#include "game/hud.h"
#include "game/grove.h"
#include "game/layout.h"
#include "game/tuning.h"
#include "render/neon.h"

static const Color COIL_COLOR    = { 1.0f, 0.3f, 0.85f, 1.0f };
static const Color HEAD_COLOR    = { 1.0f, 0.55f, 0.25f, 1.0f };
static const Color PLATE_COLOR   = { 0.4f, 0.95f, 1.0f, 1.0f };   /* the Wyrm's armour edges */
static const Color MOTH_COLOR    = { 0.8f, 0.6f, 1.0f, 1.0f };    /* the Lantern Moth's wings */
static const Color MOTH_GLOW     = { 1.0f, 0.75f, 0.35f, 1.0f };   /* ...and its lantern */
static const Color PRUNER_COLOR  = { 0.3f, 0.95f, 1.0f, 1.0f };
static const Color SHOT_COLOR    = { 0.8f, 1.0f, 1.0f, 1.0f };
static const Color WHITE         = { 1.0f, 1.0f, 1.0f, 1.0f };

/* How each kind of crystal looks: its sprite, and its vector colours. */
typedef struct CrystalLook {
    ArtId art;
    Color outer, inner;   /* the vector diamond and its core */
    Color halo;           /* a soft glow under it (alpha 0 = none) */
} CrystalLook;

static const CrystalLook CRYSTAL_LOOKS[CELL_KIND_COUNT] = {
    [CELL_CRYSTAL] = { ART_CRYSTAL,       { 0.3f, 0.9f, 1.0f, 1.0f },   { 0.7f, 0.6f, 1.0f, 1.0f },  { 0, 0, 0, 0 } },
    [CELL_LUMEN]   = { ART_CRYSTAL_LUMEN, { 1.0f, 0.85f, 0.3f, 1.0f },  { 1.0f, 1.0f, 0.8f, 1.0f },  { 1.0f, 0.8f, 0.25f, 0.30f } },
    [CELL_BLOOM]   = { ART_CRYSTAL_BLOOM, { 1.0f, 0.45f, 0.15f, 1.0f }, { 1.0f, 0.2f, 0.3f, 1.0f },  { 1.0f, 0.35f, 0.1f, 0.18f } },
    /* Mirror: silver, the same in every palette, so "this one turns shots" reads at a glance. Thorn: a dark
     * crimson no palette uses. (Their vector shapes are in world_draw_types.c.) */
    [CELL_MIRROR]  = { ART_CRYSTAL_MIRROR, { 0.85f, 0.95f, 1.0f, 1.0f },  { 0.6f, 0.8f, 1.0f, 1.0f },  { 0.7f, 0.9f, 1.0f, 0.14f } },
    [CELL_THORN]   = { ART_CRYSTAL_THORN,  { 0.85f, 0.2f, 0.5f, 1.0f },   { 0.45f, 0.1f, 0.3f, 1.0f }, { 0, 0, 0, 0 } },
};

/* A crystal dims and shrinks as it loses hit points and flashes white when
 * hit. Lumen crystals glow with a slow pulse; blooms throb faster. */
/* How far the field's colours have crossfaded into this wave's palette:
 * 0 at the start of the wave intro, 1 after tune.palette_fade_time. */
static float palette_blend(const World *w)
{
    if (w->phase != PHASE_WAVE_INTRO) return 1.0f;
    return SDL_min(1.0f, w->phase_time / tune.palette_fade_time);
}

/* A plain crystal's sprite while the palette crossfades: the tinted grey
 * one and Glasswood's own (drawn as painted) can't blend by colour, so when
 * one palette uses each, both are drawn, weighted by 'original_share'. */
static void plain_crystal_sprite(Renderer *r, const Art *art, Vec2 c, float s, Color mono_tint, Color orig_tint,
                                 float original_share)
{
    const Texture *mono = art_get(art, ART_CRYSTAL_MONO), *orig = art_get(art, ART_CRYSTAL);
    if (mono == NULL) mono = orig;   /* (a missing file: the cyan one) */
    /* An array of an unnamed struct type: two "layers", each a texture, its
     * tint and how much of it shows. */
    const struct { const Texture *tex; Color tint; float weight; } layers[2] = {
        { mono, mono_tint, 1.0f - original_share },
        { orig, orig_tint, original_share },
    };
    for (int i = 0; i < 2; i++) {
        const Texture *tex = layers[i].tex;
        if (tex == NULL || layers[i].weight <= 0.001f) continue;
        renderer_sprite(r, tex, c, s, s * (float)tex->height / (float)tex->width, 0.0f,
                        color_with_alpha(layers[i].tint, layers[i].tint.a * layers[i].weight));
    }
}

static void draw_crystals(const World *w, Renderer *r, const Art *art, float dim)
{
    const float blend = palette_blend(w);
    const Palette mixed = palette_mix(w->palette_from, w->palette, blend);
    const Palette *pal = &mixed;
    const float original_share = palette_original_share(w->palette_from, w->palette, blend);
    const float size = GRID_CELL * tune.crystal_draw_scale;
    for (int row = 0; row < GRID_ROWS; row++) {
        for (int col = 0; col < GRID_COLS; col++) {
            int kind = w->grid.cells[row][col];
            if (kind == CELL_EMPTY) continue;
            CrystalLook look = CRYSTAL_LOOKS[kind];   /* a copy: plain crystals take the wave's palette */
            if (kind == CELL_CRYSTAL) {
                look.outer = pal->crystal;          /* (Glasswood's palette holds the crystal's own colours) */
                look.inner = pal->inner;
            }
            const Texture *tex = art_get(art, look.art);
            if (tex == NULL && look.art == ART_CRYSTAL_MONO) tex = art_get(art, ART_CRYSTAL);   /* (a missing file: the cyan one) */
            Vec2 c = grid_cell_center(col, row);
            float health = (float)w->grid.hp[row][col] / (float)grid_full_hp((CellKind)kind);   /* 1 = fresh (a thorn's 8 hits show too) */
            float lit = (tune.crystal_dim_min + (1.0f - tune.crystal_dim_min) * health) * dim;
            bool dimmed = w->grid.dimmed[row][col];   /* a lumen a Coil touched: no glow, no harvest */
            if (dimmed) lit *= tune.lumen_dimmed_bright;
            float s = size * (tune.crystal_small_min + (1.0f - tune.crystal_small_min) * health);
            bool flash = w->grid.flash[row][col] > 0;
            if (w->grid.blight[row][col]) {   /* blighted: its own rotten look (world_draw_critters.c) */
                world_draw_blight(r, art, c, s, flash ? tune.crystal_flash_bright : lit, w->time, row * GRID_COLS + col);
                continue;
            }
            /* Each crystal pulses a little out of step with its neighbours
             * (the cell's position sets its phase), so the field shimmers. */
            float pulse = 0.5f + 0.5f * SDL_sinf(w->time * (kind == CELL_BLOOM ? tune.bloom_pulse_speed : tune.lumen_pulse_speed) + (float)(col * 7 + row * 13));
            if (look.halo.a > 0.0f && !dimmed) {
                renderer_glow(r, c, s * tune.crystal_halo_scale, color_with_alpha(look.halo, look.halo.a * (0.5f + 0.5f * pulse) * lit));
            }
            if (tex != NULL && kind == CELL_CRYSTAL) {
                /* Grey and tinted to the palette, or Glasswood's as painted; both while they crossfade. */
                Color flash_tint = color_scale(WHITE, tune.crystal_flash_bright);
                plain_crystal_sprite(r, art, c, s, flash ? flash_tint : color_scale(pal->crystal, lit),
                                     flash ? flash_tint : color_scale(WHITE, lit), original_share);
            } else if (tex != NULL) {
                Color tint = flash ? color_scale(WHITE, tune.crystal_flash_bright) : color_scale(WHITE, lit);
                renderer_sprite(r, tex, c, s, s * (float)tex->height / (float)tex->width, 0.0f, tint);
            } else if (kind == CELL_MIRROR || kind == CELL_THORN) {
                world_draw_special_crystal(r, (CellKind)kind, c, s, lit, flash);
            } else {
                /* Vector: a diamond with a smaller one inside. */
                float h = s * 0.5f, k = h * 0.45f;
                const Vec2 outer[4] = { { 0, -h }, { h, 0 }, { 0, h }, { -h, 0 } };
                const Vec2 inner[4] = { { 0, -k }, { k, 0 }, { 0, k }, { -k, 0 } };
                neon_poly(r, outer, 4, c, tune.vector_line_width, color_scale(flash ? WHITE : look.outer, lit));
                neon_poly(r, inner, 4, c, tune.vector_line_width * 0.7f, color_scale(look.inner, lit * 0.8f));
            }
            if (kind == CELL_MIRROR) world_draw_mirror_glint(r, c, s, lit, w->time, col * 7 + row * 13);
        }
    }
}

/* A regular polygon outline with 'n' corners (a vector "bead"). */
void world_draw_ngon(Renderer *r, Vec2 c, float radius, int n, float turn, float width, Color color)
{
    Vec2 pts[12];
    n = SDL_clamp(n, 3, 12);
    for (int i = 0; i < n; i++) {
        float a = turn + (float)i * 2.0f * SDL_PI_F / (float)n;
        pts[i] = vec2(SDL_cosf(a) * radius, SDL_sinf(a) * radius);
    }
    neon_poly(r, pts, n, c, width, color);
}

/* What makes a head stand out from the body: a wide soft glow under it, and
 * a bright spark on its LEADING edge, so the way it is going reads at a glance. */
void world_draw_head_glow(Renderer *r, const CoilField *f, int index, Vec2 p, float s)
{
    const CoilSegment *h = &f->segs[index];
    Vec2 dir = vec2_sub(grid_cell_center(h->col, h->row), grid_cell_center(h->prev_col, h->prev_row));
    float len = vec2_length(dir);
    dir = len > 0.5f ? vec2_scale(dir, 1.0f / len) : vec2((float)h->dir_x, 0.0f);
    renderer_glow(r, p, s * tune.head_halo_scale * 0.5f, color_with_alpha(HEAD_COLOR, tune.head_halo_alpha));
    renderer_glow(r, vec2_add(p, vec2_scale(dir, s * 0.42f)), tune.head_eye_size, color_scale(WHITE, 1.6f));
}

/* A Coil about to enter: its entry cell at the edge pulses, with an arrow
 * pointing in, for the last tune.entry_warning_time seconds before it comes. */
static void draw_entry_warning(const World *w, Renderer *r)
{
    if (w->spawn_next >= w->spawn_count || (w->phase != PHASE_PLAYING && w->phase != PHASE_WAVE_INTRO)) return;
    const WaveSpawn *s = &w->spawns[w->spawn_next];
    float wave_time = w->phase == PHASE_PLAYING ? w->wave_time : 0.0f;
    float until = s->delay - wave_time + (w->phase == PHASE_WAVE_INTRO ? tune.wave_intro_time - w->phase_time : 0.0f);
    if (until > tune.entry_warning_time || until < 0.0f) return;
    float pulse = 0.5f + 0.5f * SDL_sinf(w->time * 18.0f);
    float k = 1.0f - until / SDL_max(tune.entry_warning_time, 0.01f);      /* 0 -> 1 as it comes closer */
    float x = s->side > 0 ? GRID_CELL * 0.5f : (float)GAME_WIDTH - GRID_CELL * 0.5f;
    Vec2 c = vec2(x, grid_cell_center(0, tune.coil_entry_row).y);
    float a = tune.entry_warning_size * 0.5f, d = (float)s->side;
    /* An Armoured, Phase or Root Coil warns in its own colour, so its type reads before it arrives. */
    const Color warn = (s->wyrm || s->type == COIL_PLAIN) ? HEAD_COLOR : world_coil_type_color(s->type);
    renderer_glow(r, c, tune.entry_warning_size * (0.6f + 0.4f * k), color_with_alpha(warn, (0.25f + 0.45f * pulse) * k));
    const Vec2 arrow[3] = { { -d * a * 0.4f, -a * 0.5f }, { d * a * 0.4f, 0.0f }, { -d * a * 0.4f, a * 0.5f } };
    neon_line(r, vec2_add(c, arrow[0]), vec2_add(c, arrow[1]), tune.vector_line_width, color_scale(warn, 0.6f + pulse));
    neon_line(r, vec2_add(c, arrow[1]), vec2_add(c, arrow[2]), tune.vector_line_width, color_scale(warn, 0.6f + pulse));
}

/* The lance's beam: bright and wide when it fires, narrowing as it fades. */
static void draw_lance(const World *w, Renderer *r)
{
    if (w->lance_flash <= 0.0f) return;
    float k = w->lance_flash / SDL_max(tune.lance_flash_time, 0.01f);
    float width = world_lance_half_width(w) * 2.0f * k;
    neon_line(r, vec2(w->lance_x, w->lance_y), vec2(w->lance_x, 0.0f), width, color_scale(SHOT_COLOR, 1.0f * k));
    neon_line(r, vec2(w->lance_x, w->lance_y), vec2(w->lance_x, 0.0f), width * 0.25f, color_scale(WHITE, 1.3f * k));
}

/* Under the Pruner: the lance's charge as a thin bar; full, it glows on the
 * prow and pulses, meaning "tap FIRE". */
static void draw_lance_meter(const World *w, Renderer *r, Vec2 pos, float lit)
{
    const float h = tune.pruner_size * tune.pruner_draw_scale;
    float k = SDL_min(1.0f, (float)w->lance_charge / (float)SDL_max(world_lance_need(w), 1));
    const float bar = tune.lance_meter_height;
    /* Under the craft, but never off the bottom of the screen. */
    Vec2 c = vec2(pos.x, SDL_min(pos.y + h * 0.62f, (float)GAME_HEIGHT - bar * 2.0f));
    renderer_rect(r, c, h, bar, color_with_alpha(PRUNER_COLOR, tune.lance_meter_track_alpha * lit));
    if (k < 1.0f) {
        renderer_rect(r, vec2(c.x - h * 0.5f + h * k * 0.5f, c.y), h * k, bar, color_scale(PRUNER_COLOR, 1.2f * lit));
        return;
    }
    float pulse = r->style.reduce_flashing ? 0.7f : 0.5f + 0.5f * SDL_sinf(w->time * 10.0f);
    renderer_rect(r, c, h, bar, color_scale(WHITE, (1.0f + pulse) * lit));
    renderer_glow(r, vec2(pos.x, pos.y - h * 0.5f), h * 0.35f, color_with_alpha(SHOT_COLOR, (0.3f + 0.4f * pulse) * lit));
}

/* A sprite with its LONGER side fitted to 'size'. */
void world_draw_sprite_fit(Renderer *r, const Texture *tex, Vec2 p, float size, float turn, Color tint)
{
    float fit = size / (float)SDL_max(tex->width, tex->height);
    renderer_sprite(r, tex, p, (float)tex->width * fit, (float)tex->height * fit, turn, tint);
}

/* A segment of the Lattice Wyrm: its armoured head, a plate or a core. */
static void draw_wyrm_segment(const World *w, Renderer *r, const Art *art, int index, Vec2 p, bool head, float pulse)
{
    const CoilSegment *s = &w->coils.segs[index];
    if (head) {
        float size = GRID_CELL * tune.wyrm_head_draw_scale;
        world_draw_head_glow(r, &w->coils, index, p, size * 0.7f);
        const Texture *tex = art_get(art, ART_WYRM_HEAD);
        if (tex != NULL) {
            world_draw_sprite_fit(r, tex, p, size, 0.0f, color_scale(WHITE, pulse));
        } else {
            world_draw_ngon(r, p, size * 0.42f, 6, SDL_PI_F / 6.0f, tune.vector_line_width * 1.4f, color_scale(COIL_COLOR, pulse));
            world_draw_ngon(r, p, size * 0.24f, 3, SDL_PI_F / 2.0f, tune.vector_line_width, color_scale(HEAD_COLOR, pulse));
        }
        return;
    }
    if (s->kind == SEG_CORE) {
        float size = GRID_CELL * tune.wyrm_core_draw_scale;
        float throb = 0.75f + 0.25f * SDL_sinf(w->time * 9.0f + (float)index);
        renderer_glow(r, p, size * 0.45f, color_with_alpha(HEAD_COLOR, 0.85f * throb));   /* the weak point should catch the eye */
        const Texture *tex = art_get(art, ART_WYRM_CORE);
        if (tex != NULL) {
            world_draw_sprite_fit(r, tex, p, size, 0.0f, color_scale(WHITE, throb + 0.2f));
        } else {
            world_draw_ngon(r, p, size * 0.32f, 10, 0.0f, tune.vector_line_width, color_scale(COIL_COLOR, pulse));
            renderer_glow(r, p, size * 0.14f, color_scale(HEAD_COLOR, 2.0f * throb));
        }
        return;
    }
    float size = GRID_CELL * tune.wyrm_draw_scale;   /* a plate */
    const Texture *tex = art_get(art, ART_WYRM_PLATE);
    if (tex != NULL) {
        world_draw_sprite_fit(r, tex, p, size, w->time * tune.coil_spin_speed * 0.5f + (float)index, color_scale(WHITE, pulse));
    } else {
        world_draw_ngon(r, p, size * 0.45f, 6, w->time * tune.coil_spin_speed * 0.5f, tune.vector_line_width * 1.3f, color_scale(PLATE_COLOR, pulse));
        world_draw_ngon(r, p, size * 0.25f, 6, 0.0f, tune.vector_line_width, color_scale(COIL_COLOR, pulse));
    }
}

static void draw_coils(const World *w, Renderer *r, const Art *art, float alpha)
{
    const CoilField *f = &w->coils;
    const Texture *seg_tex = art_get(art, ART_COIL_SEGMENT), *head_tex = art_get(art, ART_COIL_HEAD);
    const float size = GRID_CELL * tune.coil_draw_scale;
    for (int k = 0; k < COIL_MAX; k++) {
        const Coil *c = &f->coils[k];
        if (!c->active) continue;
        /* Where between two steps this frame is: the Coil's own progress,
         * moved on by the part of a tick that has passed since the last update. */
        float pace = c->frenzy > 0.0f ? c->speed * tune.frenzy_speed : c->speed;
        if (w->rewards.stasis > 0.0f) pace = 0.0f;   /* STASIS: frozen, so it must not be drawn creeping on between ticks */
        float progress = c->progress + alpha * GAME_TICK_DT * f->steps_per_second * pace;
        /* Tail first, so the head is drawn on top of its neck. */
        for (int i = c->first + c->count - 1; i >= c->first; i--) {
            Vec2 p = coil_segment_pos(f, i, progress);
            bool head = i == c->first;
            /* A slow pulse runs down the body, each bead a little behind the last. */
            float pulse = 1.0f + tune.coil_pulse_amp * SDL_sinf(w->time * tune.coil_pulse_speed - (float)(i - c->first) * 0.7f);
            if (f->segs[i].kind != SEG_PLAIN) {
                draw_wyrm_segment(w, r, art, i, p, head, pulse);
                continue;
            }
            if (c->type != COIL_PLAIN) {   /* Armoured, Phase, Root: world_draw_types.c */
                world_draw_typed_segment(w, r, art, c, i, p, pulse);
                continue;
            }
            if (head) {
                float s = size * tune.coil_head_scale;
                world_draw_head_glow(r, f, i, p, s);
                if (head_tex != NULL) {
                    /* Fit the LONGER side to s (the head art is taller than wide). */
                    float fit = s / (float)SDL_max(head_tex->width, head_tex->height);
                    renderer_sprite(r, head_tex, p, (float)head_tex->width * fit, (float)head_tex->height * fit, 0.0f, color_scale(WHITE, pulse));
                } else {
                    world_draw_ngon(r, p, s * 0.5f, 6, 0.0f, tune.vector_line_width, color_scale(HEAD_COLOR, pulse));
                    float e = s * 0.16f;
                    renderer_glow(r, vec2(p.x - e, p.y), e, color_scale(HEAD_COLOR, 2.0f));
                    renderer_glow(r, vec2(p.x + e, p.y), e, color_scale(HEAD_COLOR, 2.0f));
                }
            } else if (seg_tex != NULL) {
                renderer_sprite(r, seg_tex, p, size, size, w->time * tune.coil_spin_speed + (float)i, color_scale(WHITE, pulse));
            } else {
                world_draw_ngon(r, p, size * 0.5f, 8, w->time * tune.coil_spin_speed + (float)i, tune.vector_line_width, color_scale(COIL_COLOR, pulse));
                renderer_glow(r, p, size * 0.2f, COIL_COLOR);
            }
        }
    }
}

/* The Lantern Moths. The sprite is still, so the wings BEAT in code: it is
 * squeezed sideways in time (a flap seen from above). Each lumen it has
 * eaten makes its amber glow bigger and brighter. Harvest Run moths are
 * paler (they're harmless). */
static void draw_moths(const World *w, Renderer *r, const Art *art, float alpha)
{
    const Texture *tex = art_get(art, ART_MOTH);
    for (int i = 0; i < MOTH_MAX; i++) {
        const Moth *m = &w->moths.moths[i];
        if (!m->alive) continue;
        Vec2 p = vec2_lerp(m->prev_pos, m->pos, alpha);
        const float size = GRID_CELL * tune.moth_draw_scale * (m->elite ? tune.elite_scale : 1.0f);
        if (m->elite) world_draw_elite_ring(r, p, size, w->time, m->hp);
        float flap = 0.45f + 0.55f * SDL_fabsf(SDL_cosf(w->time * tune.moth_flap_speed + (float)i));
        float glow = SDL_min(1.0f, 0.35f + 0.15f * (float)m->lumens);
        Color tint = m->harmless ? color_scale(WHITE, 0.6f) : color_scale(WHITE, 0.9f + 0.1f * (float)SDL_min(m->lumens, 5));
        renderer_glow(r, p, size * (0.35f + 0.08f * (float)SDL_min(m->lumens, 6)), color_with_alpha(MOTH_GLOW, glow));
        if (tex != NULL) {
            float fit = size / (float)SDL_max(tex->width, tex->height);
            renderer_sprite(r, tex, p, (float)tex->width * fit * flap, (float)tex->height * fit, 0.0f, tint);
        } else {
            /* Vector: two wings a side (triangles from the body), and the body. */
            float wx = size * 0.5f * flap, h = size * 0.45f;
            const Vec2 left[3]  = { { 0, -h * 0.2f }, { -wx, -h }, { -wx * 0.7f, h * 0.6f } };
            const Vec2 right[3] = { { 0, -h * 0.2f }, { wx, -h }, { wx * 0.7f, h * 0.6f } };
            neon_poly(r, left, 3, p, tune.vector_line_width, color_scale(MOTH_COLOR, tint.r));
            neon_poly(r, right, 3, p, tune.vector_line_width, color_scale(MOTH_COLOR, tint.r));
            neon_line(r, vec2(p.x, p.y - h * 0.5f), vec2(p.x, p.y + h * 0.6f), tune.vector_line_width, color_scale(MOTH_GLOW, 1.5f));
        }
    }
}

static void draw_pruner(const World *w, Renderer *r, const Art *art, float alpha)
{
    const Pruner *p = &w->pruner;
    /* Shots first (under the craft): short bright streaks. */
    for (int i = 0; i < PRUNER_SHOT_MAX; i++) {
        const Shot *s = &p->shots[i];
        if (!s->active) continue;
        Vec2 pos = vec2_lerp(s->prev_pos, s->pos, alpha);
        /* The streak trails BEHIND the shot, along its own direction (a mirror may have turned it). */
        neon_line(r, pos, vec2_sub(pos, vec2_scale(s->dir, tune.shot_length)), tune.shot_width, color_scale(SHOT_COLOR, tune.shot_brightness));
    }
    if (!p->alive) return;
    /* Invulnerable after a respawn: it blinks (a steady dim glow with
     * Reduce Flashing on). */
    float lit = 1.0f;
    if (p->invuln > 0.0f) {
        lit = r->style.reduce_flashing ? 0.5f : (SDL_fmodf(p->invuln, tune.pruner_blink_period) < tune.pruner_blink_period * 0.5f ? 0.25f : 1.0f);
    }
    Vec2 pos = vec2_lerp(p->prev_pos, p->pos, alpha);
    if (p->dash_time > 0.0f) lit = 1.6f;   /* dashing: it flares (and can't be hit) */
    if (w->rewards.surge == SURGE_GHOST) lit = 0.55f + 0.15f * SDL_sinf(w->time * 8.0f);   /* GHOST FORM: translucent, steady (not the respawn blink) */
    draw_lance_meter(w, r, pos, SDL_min(lit, 1.0f));
    /* The craft chosen on the launch screen: its sprite or its vector hull (game/ship.c). */
    ship_draw(r, art, w->ship, pos, tune.pruner_size * tune.pruner_draw_scale, p->tilt, lit);
}

/* Screen shake: a small offset from the "trauma" level (squared, so small
 * knocks barely move the screen), scaled by the accessibility setting. */
static Vec2 shake_offset(const World *w)
{
    float amount = w->trauma * w->trauma * tune.shake_max * w->shake_strength;
    if (amount <= 0.0f) return vec2(0.0f, 0.0f);
    return vec2(SDL_sinf(w->time * 91.0f) * amount, SDL_cosf(w->time * 73.0f) * amount);
}

void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha)
{
    /* Each wave's new field fades up during its intro. */
    float dim = (w->phase == PHASE_WAVE_INTRO)
              ? SDL_min(1.0f, 0.35f + w->phase_time / SDL_max(tune.wave_intro_time, 0.01f)) : 1.0f;

    world_draw_grove(w, r, art, ui_tick, alpha);
    backdrop_draw(r, art, ui_tick, alpha, tune.backdrop_field_strength, grove_get(w->grove)->lights);

    renderer_set_offset(r, shake_offset(w));
    const Palette pal = palette_mix(w->palette_from, w->palette, palette_blend(w));
    grid_draw(&w->grid, r, w->time, dim, w->root_alarm, pal.lattice, pal.root);
    world_draw_critters_under(w, r);
    world_draw_barren(w, r, dim);
    draw_crystals(w, r, art, dim);
    draw_entry_warning(w, r);
    world_draw_bosses(w, r, art, alpha);    /* a guardian that isn't a Coil: over the crystals, under its Coils */
    draw_coils(w, r, art, alpha);
    draw_lance(w, r);
    draw_moths(w, r, art, alpha);
    world_draw_critters(w, r, art, alpha);
    world_draw_rewards(w, r, art, alpha);   /* capsules, mines, the drone, frost and flashes */
    world_draw_boss_dark(w, r, art, alpha); /* the Abyss Lantern's darkness, or a DARK GROVE's: the Pruner, its shots and the sparks shine over it */
    draw_pruner(w, r, art, alpha);
    particles_draw(&w->particles, r, alpha, art_dot(art));
    renderer_set_offset(r, vec2(0.0f, 0.0f));   /* the HUD never shakes */
    hud_draw(w, r);
    world_draw_rewards_hud(w, r, art);      /* the weapon, the special slots, CHOOSE 1 OF 3 */
}
