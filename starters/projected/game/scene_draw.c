/* =============================================================================
 * game/scene_draw.c: the 3D scene and the HUD (world_draw, see world.h)
 *
 * PROJECTED 3D: the renderer draws flat triangles and lines with no depth
 * buffer, so whatever is drawn last covers what was drawn before. A frame:
 *   1. a camera (View3, render3d/view3d.h) at the eye, turned as the view;
 *   2. the stars (render3d/sky3d.h), the dark ground and its grid: always
 *      behind everything else, so drawn first;
 *   3. every pillar, drone, shot and spark goes into a Painter3
 *      (render3d/painter3d.h) with its depth; painter3_sort puts the
 *      farthest first, and each is drawn in that order (the painter's
 *      algorithm), dimmed by fog with distance (render3d/fog3d.h);
 *   4. the HUD on top, in screen units.
 * Lines and faces that may reach behind the eye (the ground, a pillar the
 * player stands against) go through render3d/clip3d.h, which keeps the
 * part in front of the near plane.
 *
 * Drawing only READS the World ('const World *'): a frame may be drawn any
 * number of times between two ticks. Things that move are drawn at
 * prev_pos + (pos - prev_pos) * alpha, so motion is smooth at any rate.
 * ============================================================================= */

#include "game/world.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "render/font.h"
#include "render3d/clip3d.h"
#include "render3d/fog3d.h"
#include "render3d/mesh3d.h"
#include "render3d/painter3d.h"
#include "render3d/sky3d.h"
#include "ui/hud.h"

/* Colours: art direction, so they stay in code. */
static const Color GROUND_FILL = { 0.01f, 0.015f, 0.03f, 1.0f };
static const Color GRID_COLOR  = { 0.15f, 0.45f, 0.9f, 1.0f };
static const Color EDGE_COLOR  = { 1.0f, 0.3f, 0.85f, 1.0f };
static const Color PILLAR_FILL = { 0.02f, 0.03f, 0.07f, 1.0f };
static const Color PILLAR_LINE = { 0.3f, 0.75f, 1.0f, 1.0f };
static const Color SHOT_COLOR  = { 0.5f, 1.0f, 1.0f, 1.0f };
static const Color HUD_COLOR   = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color HUD_DIM     = { 0.3f, 0.6f, 0.8f, 0.8f };
static const Color HOT         = { 1.0f, 0.3f, 0.85f, 1.0f };

/* YOUR GAME: its 3D shapes. A drone: an octahedron, its corners in units of
 * its radius round its middle (render3d/mesh3d.h). 'static const': built
 * into the program; the Mesh3 only points at these tables. */
static const Vec3 DRONE_POINTS[6] = { { 0, 1, 0 }, { 1, 0, 0 }, { 0, 0, 1 }, { -1, 0, 0 }, { 0, 0, -1 }, { 0, -1, 0 } };
static const Mesh3Face DRONE_FACES[8] = {
    { 0, 1, 2, 0, 1, MESH3_EDGES_ALL }, { 0, 2, 3, 0, 1, MESH3_EDGES_ALL }, { 0, 3, 4, 0, 1, MESH3_EDGES_ALL }, { 0, 4, 1, 0, 1, MESH3_EDGES_ALL },
    { 5, 2, 1, 0, 1, MESH3_EDGES_ALL }, { 5, 3, 2, 0, 1, MESH3_EDGES_ALL }, { 5, 4, 3, 0, 1, MESH3_EDGES_ALL }, { 5, 1, 4, 0, 1, MESH3_EDGES_ALL },
};
static const Mesh3 DRONE_MESH = { DRONE_POINTS, 6, NULL, 0, DRONE_FACES, 8 };
static const Color DRONE_PALETTE[2] = { { 0.25f, 0.03f, 0.2f, 1.0f }, { 1.0f, 0.3f, 0.85f, 1.0f } };   /* 0 fill, 1 outline */
static const Vec3 LIGHT = { 0.48f, 0.8f, -0.36f };   /* where light comes FROM (length 1) */

/* The painter's kinds: what an item of the far-to-near list is. */
enum { DRAW_PILLAR, DRAW_DRONE, DRAW_SHOT, DRAW_FX };

/* 1 near, falling to tune.fog_floor far: one function of the depth, as particle3d.h wants. */
static float scene_fog(float depth)
{
    return fog3_linear(depth, tune.fog_start, tune.fog_end, tune.fog_floor);
}

/* The grid, one cell long piece at a time so each piece fades with its own distance. */
static void draw_grid(Renderer *r, const View3 *v, float strength)
{
    const float h = tune.arena_half, step = tune.grid_step;
    const int cells = (int)(2.0f * h / step + 0.5f);
    for (int i = 0; i <= cells; i++) {
        const float a = -h + (float)i * step;
        const bool edge = i == 0 || i == cells;
        for (int j = 0; j < cells; j++) {
            const float b0 = -h + (float)j * step, b1 = b0 + step;
            const Vec3 pieces[2][2] = { { vec3(a, 0, b0), vec3(a, 0, b1) }, { vec3(b0, 0, a), vec3(b1, 0, a) } };
            for (int k = 0; k < 2; k++) {
                const float f = scene_fog(view3_depth(v, vec3_lerp(pieces[k][0], pieces[k][1], 0.5f))) * strength;
                if (f <= 0.01f) continue;
                view3_line(r, v, pieces[k][0], pieces[k][1], edge ? tune.line_width * 1.5f : tune.line_width,
                           color_scale(edge ? EDGE_COLOR : GRID_COLOR, f));
            }
        }
    }
}

void scene_draw_ground(Renderer *r, const View3 *v, float strength, float time)
{
    View3R sky;   /* the stars want a camera that can roll: the same one, with no roll */
    view3r_from_view3(&sky, v);
    const Sky3Stars stars = sky3_stars_default(tune.sky_distance);
    sky3_draw_stars(r, &sky, &stars, strength, time);
    /* A dark ground out to the sky's distance hides the stars below the horizon. */
    const float g = tune.sky_distance;
    const Vec3 c0 = vec3(-g, 0, -g), c1 = vec3(g, 0, -g), c2 = vec3(g, 0, g), c3 = vec3(-g, 0, g);
    view3_triangle(r, v, c0, c1, c2, GROUND_FILL);
    view3_triangle(r, v, c0, c2, c3, GROUND_FILL);
    draw_grid(r, v, strength);
}

/* One side of a pillar: two filled triangles and its four edges in neon. */
static void pillar_side(Renderer *r, const View3 *v, Vec3 a, Vec3 b, Vec3 c, Vec3 d, float fog)
{
    view3_triangle(r, v, a, b, c, PILLAR_FILL);
    view3_triangle(r, v, a, c, d, PILLAR_FILL);
    const Color line = color_scale(PILLAR_LINE, fog);
    view3_line(r, v, a, b, tune.line_width, line);
    view3_line(r, v, b, c, tune.line_width, line);
    view3_line(r, v, c, d, tune.line_width, line);
    view3_line(r, v, d, a, tune.line_width, line);
}

/* A box seen from outside shows only the sides facing the eye: those are
 * drawn, and as a box is convex they never cover each other. */
static void draw_pillar(Renderer *r, const View3 *v, const Aabb3 *b)
{
    const Vec3 e = v->eye, lo = b->min, hi = b->max;
    const float fog = scene_fog(view3_depth(v, vec3_lerp(lo, hi, 0.5f)));
    if (e.x < lo.x) pillar_side(r, v, vec3(lo.x, lo.y, lo.z), vec3(lo.x, hi.y, lo.z), vec3(lo.x, hi.y, hi.z), vec3(lo.x, lo.y, hi.z), fog);
    if (e.x > hi.x) pillar_side(r, v, vec3(hi.x, lo.y, lo.z), vec3(hi.x, hi.y, lo.z), vec3(hi.x, hi.y, hi.z), vec3(hi.x, lo.y, hi.z), fog);
    if (e.z < lo.z) pillar_side(r, v, vec3(lo.x, lo.y, lo.z), vec3(lo.x, hi.y, lo.z), vec3(hi.x, hi.y, lo.z), vec3(hi.x, lo.y, lo.z), fog);
    if (e.z > hi.z) pillar_side(r, v, vec3(lo.x, lo.y, hi.z), vec3(lo.x, hi.y, hi.z), vec3(hi.x, hi.y, hi.z), vec3(hi.x, lo.y, hi.z), fog);
    if (e.y > hi.y) pillar_side(r, v, vec3(lo.x, hi.y, lo.z), vec3(hi.x, hi.y, lo.z), vec3(hi.x, hi.y, hi.z), vec3(lo.x, hi.y, hi.z), fog);
}

static void draw_drone(const World *w, Renderer *r, const View3 *v, const Drone *d, float alpha)
{
    const Vec3 pos = vec3_lerp(d->prev_pos, d->pos, alpha);
    const Mesh3Style style = { .palette = DRONE_PALETTE, .line_width = tune.line_width * 1.5f, .light = &LIGHT,
                               .ambient = 0.5f, .brightness = scene_fog(view3_depth(v, pos)) };
    mesh3_draw_clipped(r, v, &DRONE_MESH, pos, tune.drone_radius, w->time * tune.drone_bob_speed + d->phase, &style);
}

static void draw_shot(Renderer *r, const View3 *v, const Shot *s, float alpha)
{
    const Vec3 head = vec3_lerp(s->prev_pos, s->pos, alpha);
    const Vec3 tail = vec3_sub(head, vec3_scale(vec3_normalise(s->vel, vec3(0, 0, 1)), tune.shot_length));
    const float depth = SDL_max(view3_depth(v, head), v->near);
    const float width = clampf(tune.shot_width * v->focal / depth, 1.0f, tune.line_width * 2.0f);   /* thinner far off, never a slab */
    view3_line(r, v, tail, head, width, color_scale(SHOT_COLOR, 2.0f * scene_fog(depth)));
}

/* Step 3 of the frame: the far-to-near list. */
static void draw_things(const World *w, Renderer *r, const View3 *v, float alpha)
{
    static Painter3 painter;   /* 'static': too big for the stack (PAINTER3_MAX items), kept between frames */
    painter3_clear(&painter);
    const float far = tune.fog_end;
    for (int i = 0; i < w->pillar_count; i++) {
        const Aabb3 *b = &w->pillars[i].box;
        const Vec3 mid = vec3_lerp(b->min, b->max, 0.5f);
        if (view3_sphere_visible(v, mid, vec3_length(vec3_sub(b->max, mid)), far)) painter3_add(&painter, view3_depth(v, mid), DRAW_PILLAR, (Uint32)i);
    }
    for (int i = 0; i < DRONE_MAX; i++) {
        const Drone *d = &w->drones[i];
        if (d->active && view3_sphere_visible(v, d->pos, tune.drone_radius * 2.0f, far)) painter3_add(&painter, view3_depth(v, d->pos), DRAW_DRONE, (Uint32)i);
    }
    for (int i = 0; i < SHOT_MAX; i++) {
        if (w->shots[i].active) painter3_add(&painter, view3_depth(v, w->shots[i].pos), DRAW_SHOT, (Uint32)i);
    }
    particles3_add_to_painter(&w->fx, &painter, v, DRAW_FX, 0.0f, alpha);
    painter3_sort(&painter);
    for (int k = 0; k < painter.count; k++) {
        const Painter3Item *it = &painter.items[k];
        switch (it->kind) {
        case DRAW_PILLAR: draw_pillar(r, v, &w->pillars[it->index].box); break;
        case DRAW_DRONE:  draw_drone(w, r, v, &w->drones[it->index], alpha); break;
        case DRAW_SHOT:   draw_shot(r, v, &w->shots[it->index], alpha); break;
        default:          particle3_draw(&w->fx, (int)it->index, r, v, alpha, scene_fog); break;
        }
    }
}

/* YOUR GAME: its HUD. Here a crosshair, a strip along the top and the big words. */
static void draw_hud(const World *w, Renderer *r)
{
    const float cx = (float)GAME_WIDTH * 0.5f, cy = (float)GAME_HEIGHT * 0.5f, s = tune.crosshair_size;
    renderer_line(r, vec2(cx - s, cy), vec2(cx + s, cy), 2.0f, HUD_COLOR);
    renderer_line(r, vec2(cx, cy - s), vec2(cx, cy + s), 2.0f, HUD_COLOR);

    const float y = tune.hud_text_y, m = tune.hud_margin, size = hud_size(r, tune.hud_text_size, tune.hud_large_scale);
    renderer_rect(r, vec2(cx, tune.hud_strip_height * 0.5f), (float)GAME_WIDTH, tune.hud_strip_height, (Color){ 0, 0, 0, tune.hud_strip_alpha });
    char text[64];   /* a local array: snprintf never writes past 'sizeof text' bytes */
    snprintf(text, sizeof text, "%07d", w->score);
    font_draw_text(r, text, vec2(m, y), size, FONT_ALIGN_LEFT, HUD_COLOR);
    if (w->combo.level > 1) {   /* the combo, beside the score */
        snprintf(text, sizeof text, "X%d", w->combo.level);
        font_draw_text(r, text, vec2(m + font_text_width("0000000", size) + size * 1.5f, y), size, FONT_ALIGN_LEFT, HOT);
    }
    snprintf(text, sizeof text, "HI %07d", SDL_max(w->hi_score, w->score));
    font_draw_text(r, text, vec2(cx, y), size, FONT_ALIGN_CENTER, HUD_DIM);
    snprintf(text, sizeof text, "WAVE %d   LIVES %d", w->wave, w->lives);
    font_draw_text(r, text, vec2((float)GAME_WIDTH - m, y), size, FONT_ALIGN_RIGHT, HUD_COLOR);
    if (w->cheated && !w->demo) font_draw_text(r, "DEV", vec2(m, y + size * 1.6f), size * 0.7f, FONT_ALIGN_LEFT, HOT);

    const float big = tune.hud_message_size;
    if (w->phase == PHASE_WAVE_INTRO) {
        snprintf(text, sizeof text, "WAVE %d", w->wave);
        font_draw_text(r, text, vec2(cx, cy - big * 2.0f), big, FONT_ALIGN_CENTER, HOT);
    } else if (w->phase == PHASE_WAVE_CLEAR) {
        font_draw_text(r, "WAVE CLEAR", vec2(cx, cy - big * 2.0f), big * 0.8f, FONT_ALIGN_CENTER, HUD_COLOR);
    } else if (w->phase == PHASE_GAME_OVER) {
        font_draw_text(r, "GAME OVER", vec2(cx, cy - big * 2.0f), big, FONT_ALIGN_CENTER, HOT);
        if (w->phase_time >= tune.game_over_input_delay) {
            font_draw_text(r, "FIRE: PLAY AGAIN   ESC: TITLE", vec2(cx, cy + big), big * 0.35f, FONT_ALIGN_CENTER, HUD_DIM);
        }
    } else if (!w->player.alive) {
        font_draw_text(r, "HIT", vec2(cx, cy - big * 2.0f), big * 0.8f, FONT_ALIGN_CENTER, HOT);
    }
}

void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha)
{
    (void)art;       /* vectors only: a game with pictures passes 'art' to art_get */
    (void)ui_tick;
    View3 v;
    world_view(&v, world_eye(w, alpha), world_view_yaw(w, alpha), world_view_pitch(w, alpha));
    /* Screen shake (render/shake.h) moves the whole scene, never the HUD. */
    renderer_set_offset(r, shake_offset(&w->shake, tune.shake_max, w->shake_strength, w->time));
    scene_draw_ground(r, &v, 1.0f, w->time);
    draw_things(w, r, &v, alpha);
    renderer_set_offset(r, vec2(0.0f, 0.0f));
    draw_hud(w, r);
}
