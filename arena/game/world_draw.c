/* =============================================================================
 * game/world_draw.c: drawing the arena and its HUD
 *
 * Drawing only READS the World ('const World *'): nothing here can change
 * the game, so a frame may be drawn any number of times between two ticks.
 * 'alpha' (0..1) says how far we are between the last tick and the next:
 * everything that moves is drawn at prev_pos + (pos - prev_pos) * alpha, so
 * motion is smooth at any frame rate.
 *
 * Every thing has a sprite OR a vector shape: art_get (render/art.h) returns
 * NULL when the game has no image for it (it ships none) or GRAPHICS is set
 * to VECTOR, and the vector shape is drawn instead. The land is drawn by the
 * engine from its height map (physics/ground.h).
 * ============================================================================= */

#include "game/world.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "game/backdrop.h"
#include "render/font.h"
#include "render/neon.h"

static const Color SHOT_COLOR   = { 0.3f, 0.95f, 1.0f, 1.0f };
static const Color LAND_LINE    = { 0.35f, 1.0f, 0.6f, 1.0f };
static const Color LAND_FILL    = { 0.02f, 0.10f, 0.07f, 0.92f };
static const Color WALKER_COLOR = { 1.0f, 0.3f, 0.85f, 1.0f };
static const Color FLYER_COLOR  = { 1.0f, 0.6f, 0.2f, 1.0f };
static const Color PICKUP_COLOR = { 1.0f, 0.85f, 0.3f, 1.0f };
static const Color HUD_COLOR    = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color HUD_DIM      = { 0.3f, 0.6f, 0.8f, 0.8f };
static const Color TITLE_COLOR  = { 1.0f, 0.3f, 0.85f, 1.0f };

/* A walker: a six-sided body on two short legs that step as it goes. */
static void draw_walker(const World *w, Renderer *r, const Enemy *e, Vec2 pos)
{
    const float half = tune.walker_size * 0.5f, width = tune.vector_line_width;
    const Vec2 body[6] = { { -half * 0.7f, -half }, { half * 0.7f, -half }, { half, -half * 0.2f },
                           { half * 0.6f, half * 0.45f }, { -half * 0.6f, half * 0.45f }, { -half, -half * 0.2f } };
    neon_poly(r, body, 6, pos, width, WALKER_COLOR);
    const float step = SDL_sinf(pos.x * 0.12f + e->phase) * half * 0.35f;   /* legs swing with the ground covered */
    neon_line(r, vec2(pos.x - half * 0.35f, pos.y + half * 0.45f), vec2(pos.x - half * 0.35f + step, pos.y + half), width, WALKER_COLOR);
    neon_line(r, vec2(pos.x + half * 0.35f, pos.y + half * 0.45f), vec2(pos.x + half * 0.35f - step, pos.y + half), width, WALKER_COLOR);
    /* One eye, on the side the figure is on. */
    const float look = w->player.body.pos.x >= pos.x ? 1.0f : -1.0f;
    renderer_glow(r, vec2(pos.x + look * half * 0.3f, pos.y - half * 0.4f), half * 0.3f, color_scale(WALKER_COLOR, 1.8f));
}

/* A flyer: a diamond with two wings that beat. */
static void draw_flyer(const World *w, Renderer *r, const Enemy *e, Vec2 pos)
{
    const float half = tune.flyer_size * 0.5f, width = tune.vector_line_width;
    const Vec2 body[4] = { { 0, -half * 0.6f }, { half * 0.6f, 0 }, { 0, half * 0.6f }, { -half * 0.6f, 0 } };
    neon_poly(r, body, 4, pos, width, FLYER_COLOR);
    const float beat = SDL_sinf(w->time * 14.0f + e->phase) * half * 0.6f;
    neon_line(r, vec2(pos.x - half * 0.6f, pos.y), vec2(pos.x - half * 1.3f, pos.y - beat), width, FLYER_COLOR);
    neon_line(r, vec2(pos.x + half * 0.6f, pos.y), vec2(pos.x + half * 1.3f, pos.y - beat), width, FLYER_COLOR);
    renderer_glow(r, pos, half * 0.5f, color_with_alpha(FLYER_COLOR, 0.5f));
}

/* How many frames the flyer's picture has, side by side, and how fast they play. */
enum { FLYER_FRAMES = 4, FLYER_FPS = 12 };

static void draw_enemies(const World *w, Renderer *r, const Art *art, float alpha)
{
    const Color white = { 1.0f, 1.0f, 1.0f, 1.0f };
    /* Asked once, not once per enemy. NULL: no picture, draw the vector shape. */
    const Texture *walker = art_get(art, ART_WALKER), *flyer = art_get(art, ART_FLYER);
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *e = &w->enemies[i];
        if (!e->active) continue;
        const Vec2 pos = vec2_lerp(e->body.prev_pos, e->body.pos, alpha);
        if (e->kind == ENEMY_WALKER) {
            /* A still picture, as wide as its own shape makes it at the walker's height. */
            if (walker != NULL) renderer_sprite(r, walker, pos, tune.walker_size * (float)walker->width / (float)walker->height, tune.walker_size, 0.0f, white);
            else draw_walker(w, r, e, pos);
        } else if (flyer != NULL) {
            /* An animated one: a strip of frames; each flyer starts at its own frame (its phase). */
            const int frame = art_strip_frame(w->time + e->phase, FLYER_FRAMES, (float)FLYER_FPS, true);
            const float frame_w = (float)flyer->width / (float)FLYER_FRAMES;
            art_strip_draw(r, flyer, FLYER_FRAMES, frame, pos, tune.flyer_size * frame_w / (float)flyer->height, tune.flyer_size, white);
        } else {
            draw_flyer(w, r, e, pos);
        }
    }
}

/* A pickup: a ring with a letter in it (S, R or + for points). It blinks
 * in its last two seconds (a steady dim with Reduce Flashing on). */
static void draw_pickups(const World *w, Renderer *r, const Art *art, float alpha)
{
    static const char *const LETTERS[PICKUP_KIND_COUNT] = { [PICKUP_SPREAD] = "S", [PICKUP_RAPID] = "R", [PICKUP_POINTS] = "+" };
    static const ArtId PICTURES[PICKUP_KIND_COUNT] = { [PICKUP_SPREAD] = ART_PICKUP_SPREAD, [PICKUP_RAPID] = ART_PICKUP_RAPID, [PICKUP_POINTS] = ART_PICKUP_POINTS };
    enum { RING_POINTS = 10 };
    const float half = tune.pickup_size * 0.5f;
    Vec2 ring[RING_POINTS];
    for (int i = 0; i < RING_POINTS; i++) {
        const float a = (float)i / (float)RING_POINTS * 2.0f * SDL_PI_F;
        ring[i] = vec2(SDL_cosf(a) * half, SDL_sinf(a) * half);
    }
    for (int i = 0; i < PICKUP_MAX; i++) {
        const Pickup *k = &w->pickups[i];
        if (!k->active) continue;
        float lit = 1.0f;
        if (k->life < 2.0f) lit = r->style.reduce_flashing ? 0.5f : (SDL_fmodf(k->life, 0.25f) < 0.125f ? 0.3f : 1.0f);
        const Vec2 pos = vec2_lerp(k->body.prev_pos, k->body.pos, alpha);
        const Texture *tex = art_get(art, PICTURES[k->kind]);
        if (tex != NULL) {   /* its picture, dimmed the same way when it blinks */
            renderer_sprite(r, tex, pos, tune.pickup_size, tune.pickup_size, 0.0f, (Color){ lit, lit, lit, 1.0f });
            continue;
        }
        const Color c = color_scale(PICKUP_COLOR, lit);
        neon_poly(r, ring, RING_POINTS, pos, tune.vector_line_width * 0.8f, c);
        font_draw_text(r, LETTERS[k->kind], vec2(pos.x, pos.y - half * 0.5f), half, FONT_ALIGN_CENTER, c);
    }
}

static void draw_player(const World *w, Renderer *r, float alpha)
{
    /* Shots first (under the figure): short bright streaks trailing BEHIND
     * each shot, along its own direction. */
    for (int i = 0; i < SHOT_MAX; i++) {
        const Shot *s = &w->shots[i];
        if (!s->active) continue;
        Vec2 pos = vec2_lerp(s->prev_pos, s->pos, alpha);
        neon_line(r, pos, vec2_sub(pos, vec2_scale(s->dir, tune.shot_length)), tune.shot_width, color_scale(SHOT_COLOR, tune.shot_brightness));
    }
    const Player *p = &w->player;
    if (!p->alive) return;
    /* Invulnerable after a respawn: he blinks (a steady dim glow with
     * Reduce Flashing on). */
    float lit = 1.0f;
    if (p->invuln > 0.0f) {
        lit = r->style.reduce_flashing ? 0.5f : (SDL_fmodf(p->invuln, tune.player_blink_period) < tune.player_blink_period * 0.5f ? 0.25f : 1.0f);
    }
    /* In the air his legs hang in a fixed half-stride. */
    const float stride = p->body.on_ground ? p->stride : 0.9f;
    stickman_draw(r, w->ship, vec2_lerp(p->body.prev_pos, p->body.pos, alpha), world_player_height(w), p->aim, stride, lit);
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

/* A thin translucent strip along the top: score, hi-score, wave and lives;
 * beside the score the combo and the timed weapon, while there is one. */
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
    float x = m + font_text_width("0000000", size) + size * 1.5f;   /* where the next thing on this row goes */
    if (w->combo > 1) {
        snprintf(text, sizeof text, "X%d", w->combo);
        font_draw_text(r, text, vec2(x, y), size, FONT_ALIGN_LEFT, TITLE_COLOR);
        x += font_text_width("X00", size) + size;
    }
    if (w->player.alive && w->player.weapon != WEAPON_PLAIN) {
        snprintf(text, sizeof text, "%s %d", weapon_name(w->player.weapon), (int)SDL_ceilf(w->player.weapon_time));
        font_draw_text(r, text, vec2(x, y), size, FONT_ALIGN_LEFT, PICKUP_COLOR);
    }
    snprintf(text, sizeof text, "HI %07d", SDL_max(w->hi_score, w->score));
    font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, y), size, FONT_ALIGN_CENTER, HUD_DIM);
    snprintf(text, sizeof text, "WAVE %d   LIVES %d", w->wave, w->lives);
    font_draw_text(r, text, vec2((float)GAME_WIDTH - m, y), size, FONT_ALIGN_RIGHT, HUD_COLOR);

    if (w->mode != MODE_CLASSIC && !w->demo) {   /* under WAVE / LIVES: the mode, where it isn't the plain one */
        font_draw_text(r, game_mode_name(w->mode), vec2((float)GAME_WIDTH - m, y + size * 1.6f), size * 0.7f, FONT_ALIGN_RIGHT, HUD_DIM);
    }
    if (w->cheated && !w->demo) {   /* a cheated run says so */
        font_draw_text(r, "DEV", vec2(m, y + size * 1.6f), size * 0.7f, FONT_ALIGN_LEFT, (Color){ 1.0f, 0.55f, 0.1f, 1.0f });
    }
}

/* The big words, above the middle (where the figure drops in): WAVE n,
 * WAVE CLEAR, GAME OVER. */
static void draw_messages(const World *w, Renderer *r)
{
    const float cx = (float)GAME_WIDTH * 0.5f, top = (float)GAME_HEIGHT * 0.5f - tune.hud_message_size * 3.0f, big = tune.hud_message_size;
    char text[64];
    if (w->phase == PHASE_WAVE_INTRO) {
        snprintf(text, sizeof text, "WAVE %d", w->wave);
        font_draw_text(r, text, vec2(cx, top), big, FONT_ALIGN_CENTER, TITLE_COLOR);
        font_draw_text(r, "GET READY", vec2(cx, top + big * 1.4f), big * 0.4f, FONT_ALIGN_CENTER, HUD_COLOR);
    } else if (w->phase == PHASE_WAVE_CLEAR) {
        font_draw_text(r, "WAVE CLEAR", vec2(cx, top), big * 0.8f, FONT_ALIGN_CENTER, HUD_COLOR);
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
    ground_draw(&w->ground, r, (float)GAME_HEIGHT + 40.0f, LAND_LINE, LAND_FILL, tune.vector_line_width);   /* (+40: the fill still covers the bottom when the screen shakes) */
    draw_pickups(w, r, art, alpha);
    draw_enemies(w, r, art, alpha);
    draw_player(w, r, alpha);
    particles_draw(&w->particles, r, alpha, art_dot(art));
    renderer_set_offset(r, vec2(0.0f, 0.0f));   /* the HUD never shakes */
    draw_top_strip(w, r);
    draw_messages(w, r);
}
