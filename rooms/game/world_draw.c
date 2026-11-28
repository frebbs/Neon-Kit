/* =============================================================================
 * game/world_draw.c: drawing the room and its HUD
 *
 * Drawing only READS the World ('const World *'): nothing here can change
 * the game, so a frame may be drawn any number of times between two ticks.
 * 'alpha' (0..1) says how far we are between the last tick and the next:
 * everything that moves is drawn at prev_pos + (pos - prev_pos) * alpha.
 *
 * Every thing has a sprite OR a vector shape: art_get (render/art.h) returns
 * NULL when the game has no image for it (it ships none) or GRAPHICS is set
 * to VECTOR. The walls are drawn by the engine from the room's cells
 * (physics/tilemap.h).
 * ============================================================================= */

#include "game/world.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "game/backdrop.h"
#include "render/font.h"
#include "render/neon.h"

static const Color SHOT_COLOR  = { 0.3f, 0.95f, 1.0f, 1.0f };
static const Color WALL_LINE   = { 0.55f, 0.6f, 1.0f, 1.0f };
static const Color WALL_FILL   = { 0.05f, 0.06f, 0.16f, 0.92f };
static const Color ENEMY_COLOR = { 1.0f, 0.3f, 0.85f, 1.0f };
static const Color HUD_COLOR   = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color HUD_DIM     = { 0.3f, 0.6f, 0.8f, 0.8f };
static const Color TITLE_COLOR = { 1.0f, 0.3f, 0.85f, 1.0f };

/* A crawler from above: a six-sided body with four legs that wriggle. */
static void draw_enemies(const World *w, Renderer *r, const Art *art, float alpha)
{
    const Texture *tex = art_get(art, ART_CRAWLER);   /* NULL: no picture, the vector shape below */
    const float half = tune.enemy_size * 0.5f, width = tune.vector_line_width;
    const Vec2 body[6] = { { -half * 0.5f, -half * 0.6f }, { half * 0.5f, -half * 0.6f }, { half * 0.75f, 0 },
                           { half * 0.5f, half * 0.6f }, { -half * 0.5f, half * 0.6f }, { -half * 0.75f, 0 } };
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *e = &w->enemies[i];
        if (!e->active) continue;
        const Vec2 pos = vec2_lerp(e->prev_pos, e->pos, alpha);
        if (tex != NULL) {
            renderer_sprite(r, tex, pos, tune.enemy_size, tune.enemy_size, 0.0f, (Color){ 1.0f, 1.0f, 1.0f, 1.0f });
            continue;
        }
        neon_poly(r, body, 6, pos, width, ENEMY_COLOR);
        const float wriggle = SDL_sinf(w->time * 12.0f + e->phase) * half * 0.25f;
        for (int side = -1; side <= 1; side += 2) {   /* -1: the left legs, +1: the right */
            const float x = pos.x + (float)side * half * 0.6f, tip = pos.x + (float)side * half;
            neon_line(r, vec2(x, pos.y - half * 0.3f), vec2(tip, pos.y - half * 0.6f + wriggle), width * 0.8f, ENEMY_COLOR);
            neon_line(r, vec2(x, pos.y + half * 0.3f), vec2(tip, pos.y + half * 0.6f - wriggle), width * 0.8f, ENEMY_COLOR);
        }
        renderer_glow(r, pos, half * 0.4f, color_scale(ENEMY_COLOR, 1.6f));
    }
}

static void draw_player(const World *w, Renderer *r, float alpha)
{
    /* Shots first (under the hero): short bright streaks trailing behind each shot. */
    for (int i = 0; i < SHOT_MAX; i++) {
        const Shot *s = &w->shots[i];
        if (!s->active) continue;
        Vec2 pos = vec2_lerp(s->prev_pos, s->pos, alpha);
        neon_line(r, pos, vec2_sub(pos, vec2_scale(s->dir, tune.shot_length)), tune.shot_width, color_scale(SHOT_COLOR, tune.shot_brightness));
    }
    const Player *p = &w->player;
    if (!p->alive) return;
    /* Invulnerable after a respawn: he blinks (a steady dim glow with Reduce Flashing on). */
    float lit = 1.0f;
    if (p->invuln > 0.0f) {
        lit = r->style.reduce_flashing ? 0.5f : (SDL_fmodf(p->invuln, tune.player_blink_period) < tune.player_blink_period * 0.5f ? 0.25f : 1.0f);
    }
    hero_draw(r, w->ship, vec2_lerp(p->prev_pos, p->pos, alpha), tune.player_size * ship_def(w->ship)->draw_scale, p->aim, lit);
}

/* Screen shake: a small offset from the "trauma" level (squared, so small
 * knocks barely move the screen), scaled by the accessibility setting. */
static Vec2 shake_offset(const World *w)
{
    float amount = w->trauma * w->trauma * tune.shake_max * w->shake_strength;
    if (amount <= 0.0f) return vec2(0.0f, 0.0f);
    return vec2(SDL_sinf(w->time * 91.0f) * amount, SDL_cosf(w->time * 73.0f) * amount);
}

/* The text size, bigger with Settings > Accessibility > HUD SIZE. */
static float hud_size(const Renderer *r, float size)
{
    return r->style.hud_large ? size * tune.hud_large_scale : size;
}

/* A thin translucent strip along the top: score, combo, hi-score, room and lives. */
static void draw_top_strip(const World *w, Renderer *r)
{
    const float y = tune.hud_text_y, m = tune.hud_margin;
    const float size = hud_size(r, tune.hud_text_size);
    renderer_rect(r, vec2((float)GAME_WIDTH * 0.5f, tune.hud_strip_height * 0.5f), (float)GAME_WIDTH,
                  tune.hud_strip_height, (Color){ 0.0f, 0.0f, 0.0f, tune.hud_strip_alpha });

    /* 'text' is a local array: snprintf never writes past 'sizeof text' bytes. */
    char text[64];
    snprintf(text, sizeof text, "%07d", w->score);
    font_draw_text(r, text, vec2(m, y), size, FONT_ALIGN_LEFT, HUD_COLOR);
    if (w->combo > 1) {
        snprintf(text, sizeof text, "X%d", w->combo);
        font_draw_text(r, text, vec2(m + font_text_width("0000000", size) + size * 1.5f, y), size, FONT_ALIGN_LEFT, TITLE_COLOR);
    }
    snprintf(text, sizeof text, "HI %07d", SDL_max(w->hi_score, w->score));
    font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, y), size, FONT_ALIGN_CENTER, HUD_DIM);
    snprintf(text, sizeof text, "ROOM %d   LIVES %d", w->wave, w->lives);
    font_draw_text(r, text, vec2((float)GAME_WIDTH - m, y), size, FONT_ALIGN_RIGHT, HUD_COLOR);

    if (w->cheated && !w->demo) {   /* a cheated run says so */
        font_draw_text(r, "DEV", vec2(m, y + size * 1.6f), size * 0.7f, FONT_ALIGN_LEFT, (Color){ 1.0f, 0.55f, 0.1f, 1.0f });
    }
}

/* The big words, above the middle (where the hero starts): ROOM n, ROOM CLEAR, GAME OVER. */
static void draw_messages(const World *w, Renderer *r)
{
    const float cx = (float)GAME_WIDTH * 0.5f, top = (float)GAME_HEIGHT * 0.5f - tune.hud_message_size * 3.0f, big = tune.hud_message_size;
    char text[64];
    if (w->phase == PHASE_WAVE_INTRO) {
        snprintf(text, sizeof text, "ROOM %d", w->wave);
        font_draw_text(r, text, vec2(cx, top), big, FONT_ALIGN_CENTER, TITLE_COLOR);
        font_draw_text(r, "GET READY", vec2(cx, top + big * 1.4f), big * 0.4f, FONT_ALIGN_CENTER, HUD_COLOR);
    } else if (w->phase == PHASE_WAVE_CLEAR) {
        font_draw_text(r, "ROOM CLEAR", vec2(cx, top), big * 0.8f, FONT_ALIGN_CENTER, HUD_COLOR);
    } else if (w->phase == PHASE_GAME_OVER) {
        font_draw_text(r, "GAME OVER", vec2(cx, top), big, FONT_ALIGN_CENTER, TITLE_COLOR);
        if (w->phase_time >= tune.game_over_input_delay) {
            font_draw_text(r, "FIRE: PLAY AGAIN   ESC: TITLE", vec2(cx, top + big * 1.4f), big * 0.35f, FONT_ALIGN_CENTER, HUD_DIM);
        }
    }
}

void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha)
{
    backdrop_draw(r, art, ui_tick, alpha, tune.backdrop_field_strength, NULL);

    renderer_set_offset(r, shake_offset(w));
    tilemap_draw(&w->room, r, WALL_LINE, WALL_FILL, tune.vector_line_width * 0.8f);
    draw_enemies(w, r, art, alpha);
    draw_player(w, r, alpha);
    particles_draw(&w->particles, r, alpha, art_dot(art));
    renderer_set_offset(r, vec2(0.0f, 0.0f));   /* the HUD never shakes */
    draw_top_strip(w, r);
    draw_messages(w, r);
}
