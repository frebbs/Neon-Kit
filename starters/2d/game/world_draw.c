/* =============================================================================
 * game/world_draw.c: drawing this game's room and its HUD
 *
 * Drawing only READS the World ('const World *'): nothing here can change
 * the game, so a frame may be drawn any number of times between two ticks.
 * 'alpha' (0..1) says how far the frame is between the last tick and the
 * next: everything that moves is drawn at vec2_lerp(prev_pos, pos, alpha),
 * so motion is smooth at any frame rate.
 *
 * The order: the backdrop (screen coordinates), then the room between
 * camera_begin and camera_end (world coordinates, shaken), then the HUD
 * (screen coordinates again, never shaken).
 * ============================================================================= */

#include "game/world.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "game/backdrop.h"
#include "render/font.h"
#include "render/neon.h"
#include "render/shape.h"
#include "ui/hud.h"   /* hud_text: words at the screen's corners; hud_size: the large HUD */

static const Color WALL_LINE  = { 0.35f, 0.5f, 1.0f, 1.0f };
static const Color WALL_FILL  = { 0.03f, 0.04f, 0.12f, 1.0f };
static const Color FLOOR_LINE = { 0.2f, 0.3f, 0.6f, 0.18f };
static const Color ENEMY      = { 1.0f, 0.3f, 0.6f, 1.0f };
static const Color ENEMY_DARK = { 0.12f, 0.02f, 0.06f, 1.0f };
static const Color HUD_COLOR  = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color HUD_DIM    = { 0.3f, 0.6f, 0.8f, 0.8f };
static const Color TITLE      = { 1.0f, 0.3f, 0.85f, 1.0f };

/* YOUR GAME: your enemy's look, a picture made of parts (render/shape.h).
 * Units: half its size is 1, the origin its middle. */
static const ShapePart ENEMY_PARTS[] = {
    { SHAPE_FILL,     -0.6f, -0.6f,  0.6f,  0.6f, ENEMY_DARK },
    { SHAPE_RING,      0.0f,  0.0f,  0.7f,  0.0f, ENEMY },
    { SHAPE_TRIANGLE, -0.5f, -0.6f,  0.5f, -1.0f, ENEMY },   /* four spikes, one each way */
    { SHAPE_TRIANGLE, -0.5f,  0.6f,  0.5f,  1.0f, ENEMY },
    { SHAPE_LINE,     -1.0f,  0.0f,  1.0f,  0.0f, ENEMY },
    { SHAPE_LINE,      0.0f, -0.3f,  0.0f,  0.3f, ENEMY },
};
static const Shape ENEMY_SHAPE = { ENEMY_PARTS, (int)(sizeof ENEMY_PARTS / sizeof ENEMY_PARTS[0]) };

/* Faint lines on the floor, one a cell, only those in view: they show the
 * room sliding past as the camera moves. */
static void draw_floor(const World *w, Renderer *r, Vec2 view_min, Vec2 view_max)
{
    const float cell = w->room.cell;
    const float right = (float)w->room.cols * cell, bottom = (float)w->room.rows * cell;
    const Vec2 lo = vec2(SDL_max(view_min.x, 0.0f), SDL_max(view_min.y, 0.0f));
    const Vec2 hi = vec2(SDL_min(view_max.x, right), SDL_min(view_max.y, bottom));
    /* Whole-number counters (a float one could gather rounding errors): the first and last line in view. */
    for (int col = (int)(lo.x / cell); col <= (int)(hi.x / cell); col++) {
        renderer_line(r, vec2((float)col * cell, lo.y), vec2((float)col * cell, hi.y), 1.0f, FLOOR_LINE);
    }
    for (int row = (int)(lo.y / cell); row <= (int)(hi.y / cell); row++) {
        renderer_line(r, vec2(lo.x, (float)row * cell), vec2(hi.x, (float)row * cell), 1.0f, FLOOR_LINE);
    }
}

static void draw_enemies(const World *w, Renderer *r, float alpha)
{
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *e = &w->enemies[i];
        if (!e->active) continue;
        const Vec2 pos = vec2_lerp(e->prev_pos, e->pos, alpha);
        const float lit = e->flash > 0.0f ? tune.enemy_flash_brightness : 1.0f;   /* just hit: brighter */
        shape_draw(r, &ENEMY_SHAPE, pos, tune.enemy_size * 0.5f, lit, tune.vector_line_width);
    }
}

static void draw_player(const World *w, Renderer *r, float alpha)
{
    const Shot2DLook look = {
        .scale = 1.0f, .width = tune.shot_width, .length = tune.shot_length,
        .color = color_scale(HUD_COLOR, tune.shot_brightness),
    };
    shots2d_draw(&w->shots, r, alpha, &look, r->style.colour_aid ? SHOT2D_ARROW : SHOT2D_STREAK);
    const Player *p = &w->player;
    if (p->mouse_aim && w->phase != PHASE_GAME_OVER) {   /* where the mouse points */
        neon_ring(r, p->cursor, tune.cursor_size, 12, tune.vector_line_width * 0.6f, color_with_alpha(HUD_COLOR, 0.6f));
    }
    if (!p->alive) return;
    /* Invulnerable after a respawn: he blinks (a steady dim glow with
     * Reduce Flashing on). */
    float lit = 1.0f;
    if (p->invuln > 0.0f) {
        lit = r->style.reduce_flashing ? 0.5f : (SDL_fmodf(p->invuln, tune.player_blink_period) < tune.player_blink_period * 0.5f ? 0.25f : 1.0f);
    }
    player_draw(r, vec2_lerp(p->prev_pos, p->pos, alpha), p->aim, 1.0f, lit);
}

/* Score, hi-score, wave and lives at the screen's top corners (ui/hud.h). */
static void draw_hud(const World *w, Renderer *r)
{
    const float size = hud_size(r, tune.hud_text_size, tune.hud_large_scale), m = tune.hud_margin, top = tune.hud_text_y;
    char text[64];   /* a local array: snprintf never writes past 'sizeof text' bytes */
    snprintf(text, sizeof text, "%07d", w->score);
    hud_text(r, HUD_TOP_LEFT, m, top, 0, text, size, HUD_COLOR);
    if (w->combo.level > 1) {
        snprintf(text, sizeof text, "X%d", w->combo.level);
        hud_text(r, HUD_TOP_LEFT, m, top, 1, text, size, TITLE);
    }
    snprintf(text, sizeof text, "HI %07d", SDL_max(w->hi_score, w->score));
    hud_text(r, HUD_TOP_CENTRE, m, top, 0, text, size, HUD_DIM);
    snprintf(text, sizeof text, "WAVE %d   LIVES %d", w->wave, w->lives);
    hud_text(r, HUD_TOP_RIGHT, m, top, 0, text, size, HUD_COLOR);
    if (w->mode != MODE_CLASSIC && !w->demo) hud_text(r, HUD_TOP_RIGHT, m, top, 1, game_mode_name(w->mode), size * 0.7f, HUD_DIM);
    if (w->cheated && !w->demo) hud_text(r, HUD_BOTTOM_LEFT, m, m, 0, "DEV", size * 0.7f, (Color){ 1.0f, 0.55f, 0.1f, 1.0f });
}

/* The big words in the middle: WAVE n, WAVE CLEAR, GAME OVER. */
static void draw_messages(const World *w, Renderer *r)
{
    const float cx = (float)GAME_WIDTH * 0.5f, cy = (float)GAME_HEIGHT * 0.5f, big = tune.hud_message_size;
    char text[64];
    if (w->phase == PHASE_WAVE_INTRO) {
        snprintf(text, sizeof text, "WAVE %d", w->wave);
        font_draw_text(r, text, vec2(cx, cy - big), big, FONT_ALIGN_CENTER, TITLE);
        font_draw_text(r, "GET READY", vec2(cx, cy + big * 0.4f), big * 0.4f, FONT_ALIGN_CENTER, HUD_COLOR);
    } else if (w->phase == PHASE_WAVE_CLEAR) {
        font_draw_text(r, "WAVE CLEAR", vec2(cx, cy - big * 0.5f), big * 0.8f, FONT_ALIGN_CENTER, HUD_COLOR);
    } else if (w->phase == PHASE_GAME_OVER) {
        font_draw_text(r, "GAME OVER", vec2(cx, cy - big * 0.5f), big, FONT_ALIGN_CENTER, TITLE);
        if (w->phase_time >= tune.game_over_input_delay) {
            font_draw_text(r, "FIRE: PLAY AGAIN   ESC: TITLE", vec2(cx, cy + big * 0.9f), big * 0.35f, FONT_ALIGN_CENTER, HUD_DIM);
        }
    }
}

void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha)
{
    backdrop_draw(r, art, ui_tick, alpha, tune.backdrop_field_strength, NULL);

    /* The room, in world coordinates, moved by the screen shake (render/shake.h). */
    camera_begin(&w->camera, r, alpha, shake_offset(&w->shake, tune.shake_max, w->shake_strength, w->time));
    Vec2 view_min, view_max;
    camera_view(&w->camera, &view_min, &view_max);
    const Vec2 pad = vec2(w->room.cell, w->room.cell);   /* the camera moves between ticks: a cell more each way */
    view_min = vec2_sub(view_min, pad);
    view_max = vec2_add(view_max, pad);
    draw_floor(w, r, view_min, view_max);
    tilemap_draw_view(&w->room, r, WALL_LINE, WALL_FILL, tune.vector_line_width, view_min, view_max);
    draw_enemies(w, r, alpha);
    draw_player(w, r, alpha);
    particles_draw(&w->particles, r, alpha, art_dot(art));
    camera_end(r);

    draw_hud(w, r);
    draw_messages(w, r);
}
