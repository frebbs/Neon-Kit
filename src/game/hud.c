/* =============================================================================
 * game/hud.c: the in-game overlay (see hud.h)
 * ============================================================================= */

#include "game/hud.h"

#include <stdio.h>
#include "core/config.h"
#include "game/world.h"
#include "game/grove.h"
#include "game/tuning.h"
#include "render/font.h"
#include "render/neon.h"

static const Color HUD_COLOR   = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color HUD_DIM     = { 0.3f, 0.6f, 0.8f, 0.8f };
static const Color TITLE_COLOR = { 1.0f, 0.3f, 0.85f, 1.0f };
static const Color MODIFIER_COLOR = { 1.0f, 0.6f, 0.2f, 1.0f };   /* a grove's modifier: a warning orange */
static const Color GOLD_COLOR  = { 1.0f, 0.85f, 0.3f, 1.0f };

/* The text size, bigger with Settings > Accessibility > HUD SIZE. */
static float hud_size(const Renderer *r, float size)
{
    return r->style.hud_large ? size * tune.hud_large_scale : size;
}

/* An arc of a circle, from the top clockwise, 'fraction' (0..1) of the way
 * round: a timer that drains. Short straight pieces, like the root vine. */
static void draw_ring(Renderer *r, Vec2 c, float radius, float fraction, Color color)
{
    enum { PIECES = 40 };
    int n = (int)((float)PIECES * SDL_clamp(fraction, 0.0f, 1.0f) + 0.5f);
    Vec2 last = vec2(c.x, c.y - radius);
    for (int i = 1; i <= n; i++) {
        float a = (float)i / (float)PIECES * 2.0f * SDL_PI_F;
        Vec2 next = vec2(c.x + SDL_sinf(a) * radius, c.y - SDL_cosf(a) * radius);
        neon_line(r, last, next, 2.5f, color);
        last = next;
    }
}

static void draw_top_strip(const World *w, Renderer *r)
{
    const float y = tune.hud_text_y, m = tune.hud_margin;
    const float size = hud_size(r, tune.hud_text_size);
    renderer_rect(r, vec2((float)GAME_WIDTH * 0.5f, tune.hud_strip_height * 0.5f), (float)GAME_WIDTH,
                  tune.hud_strip_height, (Color){ 0.0f, 0.0f, 0.0f, tune.hud_strip_alpha });

    char text[64];
    snprintf(text, sizeof text, "%07d", w->score);
    font_draw_text(r, text, vec2(m, y), size, FONT_ALIGN_LEFT, HUD_COLOR);

    if (!(w->guardian && w->phase == PHASE_PLAYING)) {   /* (the guardian's health bar goes here) */
        snprintf(text, sizeof text, "HI %07d", SDL_max(w->hi_score, w->score));
        font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, y), size, FONT_ALIGN_CENTER, HUD_DIM);
    }

    snprintf(text, sizeof text, "WAVE %d   LIVES %d", w->wave, w->lives);
    font_draw_text(r, text, vec2((float)GAME_WIDTH - m, y), size, FONT_ALIGN_RIGHT, HUD_COLOR);

    if (w->combo > 1) {   /* the combo, beside the score, in a ring that drains with its time */
        snprintf(text, sizeof text, "X%d", w->combo);
        float x = m + font_text_width("0000000", size) + size * 1.5f + tune.combo_ring_pad;
        Vec2 c = vec2(x + font_text_width(text, size) * 0.5f, y + size * 0.5f);
        font_draw_text(r, text, vec2(c.x, y), size, FONT_ALIGN_CENTER, TITLE_COLOR);
        /* Big enough to go round the text, whatever the HUD size. */
        float radius = SDL_max(font_text_width(text, size) * 0.5f, size * 0.5f) + tune.combo_ring_pad;
        draw_ring(r, c, radius, SDL_max(0.0f, w->combo_time / SDL_max(world_combo_window(w), 0.01f)), TITLE_COLOR);
    }
    /* Under WAVE / LIVES: the mode where it tells you something. Classic says
     * nothing until its second time round ("LOOP 2"); Endless and Daily say
     * which they are, and the grove's modifier if it has one. */
    char mode[64] = "";
    if (w->mode == MODE_CLASSIC && w->loop > 0) snprintf(mode, sizeof mode, "LOOP %d", w->loop + 1);
    if (w->mode != MODE_CLASSIC || w->modifier != MOD_NONE) {
        snprintf(mode, sizeof mode, "%s%s%s", w->mode != MODE_CLASSIC ? game_mode_name(w->mode) : "",
                 w->modifier != MOD_NONE ? "   " : "", grove_modifier_name((GroveModifier)w->modifier));
    }
    if (mode[0] != '\0' && !w->demo) {
        font_draw_text(r, mode, vec2((float)GAME_WIDTH - m, y + size * 1.6f), size * 0.7f, FONT_ALIGN_RIGHT,
                       w->modifier != MOD_NONE ? MODIFIER_COLOR : HUD_DIM);
    }
    if (w->cheated && !w->demo) {   /* Neon Bulwark's rule: a cheated run says so */
        font_draw_text(r, "DEV", vec2(m, y + size * 1.6f), size * 0.7f, FONT_ALIGN_LEFT, (Color){ 1.0f, 0.55f, 0.1f, 1.0f });
    }
}

/* The guardian's name and health, under the HUD strip. */
static void draw_boss_bar(const World *w, Renderer *r)
{
    int phase = 0;
    float k = world_guardian_health(w, &phase);   /* the Wyrm's cores, or another guardian's health (world_bosses.c) */
    if (k < 0.0f || w->phase != PHASE_PLAYING) return;
    const float cx = (float)GAME_WIDTH * 0.5f, y = tune.hud_boss_bar_y, bw = tune.hud_boss_bar_width;
    static const Color PHASE_COLORS[3] = { { 1.0f, 0.3f, 0.85f, 1.0f }, { 1.0f, 0.5f, 0.3f, 1.0f }, { 1.0f, 0.2f, 0.25f, 1.0f } };
    Color c = PHASE_COLORS[SDL_clamp(phase, 0, 2)];
    /* In the top strip, where the HI score is (draw_top_strip leaves it out
     * during the fight): clear of the field the Wyrm enters. */
    font_draw_text(r, world_guardian_name(w), vec2(cx, tune.hud_text_y), hud_size(r, tune.hud_hint_size), FONT_ALIGN_CENTER, c);
    renderer_rect(r, vec2(cx, y), bw, 6.0f, color_with_alpha(c, 0.25f));
    renderer_rect(r, vec2(cx - bw * 0.5f + bw * k * 0.5f, y), bw * k, 6.0f, c);
}

/* The Harvest Run: its title for a moment, then a count and a clock. */
static void draw_harvest_run(const World *w, Renderer *r)
{
    const float cx = (float)GAME_WIDTH * 0.5f, cy = (float)GAME_HEIGHT * 0.5f;
    const Color gold = { 1.0f, 0.85f, 0.3f, 1.0f };
    char text[64];
    if (w->phase_time < 2.5f) {
        font_draw_text(r, "HARVEST RUN", vec2(cx, cy - tune.hud_message_size), tune.hud_message_size, FONT_ALIGN_CENTER, gold);
        font_draw_text(r, "SHOOT THE LUMENS: NOTHING CAN HURT YOU", vec2(cx, cy + tune.hud_message_size * 0.4f),
                       tune.hud_message_size * 0.4f, FONT_ALIGN_CENTER, HUD_COLOR);
    }
    snprintf(text, sizeof text, "HARVEST %d   %d", w->run_lumens, (int)SDL_ceilf(SDL_max(0.0f, tune.harvest_run_time - w->phase_time)));
    font_draw_text(r, text, vec2(cx, tune.hud_strip_height + 14.0f), hud_size(r, tune.hud_text_size), FONT_ALIGN_CENTER, gold);
}

/* Classic's last guardian is beaten: the victory card, high on the screen
 * (the Harvest Run's own title and count are under it). */
static void draw_thicket_quiet(const World *w, Renderer *r)
{
    if (w->quiet_time <= 0.0f) return;
    const float cx = (float)GAME_WIDTH * 0.5f, top = (float)GAME_HEIGHT * 0.5f - tune.hud_message_size * 3.4f;
    char text[96];
    font_draw_text(r, "THE THICKET IS QUIET", vec2(cx, top), tune.hud_message_size * 0.9f, FONT_ALIGN_CENTER, GOLD_COLOR);
    snprintf(text, sizeof text, "BONUS %d   LOOP %d BEGINS AFTER THE HARVEST", w->quiet_bonus, w->loop + 2);
    font_draw_text(r, text, vec2(cx, top + tune.hud_message_size * 1.15f), tune.hud_message_size * 0.35f, FONT_ALIGN_CENTER, HUD_COLOR);
}

/* Over a grove's first card: the modifier it has (Endless, Daily) or, in
 * Classic from the second time round, which loop this is. */
static void draw_grove_twist(const World *w, Renderer *r)
{
    const float cx = (float)GAME_WIDTH * 0.5f, y = (float)GAME_HEIGHT * 0.5f - tune.hud_message_size * 2.75f;
    char text[96] = "";
    if (w->modifier != MOD_NONE) {
        snprintf(text, sizeof text, "%s: %s", grove_modifier_name((GroveModifier)w->modifier), grove_modifier_hint((GroveModifier)w->modifier));
    } else if (w->mode == MODE_CLASSIC && w->loop > 0 && w->grove == 0) {
        snprintf(text, sizeof text, "LOOP %d: LONGER AND FASTER COILS", w->loop + 1);
    }
    if (text[0] != '\0') font_draw_text(r, text, vec2(cx, y), tune.hud_message_size * 0.4f, FONT_ALIGN_CENTER, MODIFIER_COLOR);
}

void hud_draw(const World *w, Renderer *r)
{
    draw_top_strip(w, r);
    draw_boss_bar(w, r);
    if (w->phase == PHASE_HARVEST_RUN) draw_harvest_run(w, r);
    draw_thicket_quiet(w, r);
    const float cx = (float)GAME_WIDTH * 0.5f, cy = (float)GAME_HEIGHT * 0.5f;
    char text[48];
    if (w->phase == PHASE_WAVE_INTRO) {
        if (w->wave == 1 || w->grove != w->grove_from) {   /* a grove's first wave: its name */
            font_draw_text(r, grove_get(w->grove)->name, vec2(cx, cy - tune.hud_message_size * 1.9f), tune.hud_message_size * 0.55f,
                           FONT_ALIGN_CENTER, HUD_COLOR);
            draw_grove_twist(w, r);
        }
        snprintf(text, sizeof text, w->guardian ? "GUARDIAN" : "WAVE %d", w->wave);
        font_draw_text(r, text, vec2(cx, cy - tune.hud_message_size), tune.hud_message_size, FONT_ALIGN_CENTER, TITLE_COLOR);
        char card[96] = "GET READY";
        if (w->guardian) snprintf(card, sizeof card, "%s: %s", world_guardian_name(w), world_guardian_hint(w));
        /* A guardian's line is long: smaller, so the longest still fits the screen. */
        font_draw_text(r, card, vec2(cx, cy + tune.hud_message_size * 0.4f),
                       tune.hud_message_size * (w->guardian ? 0.4f : 0.5f), FONT_ALIGN_CENTER, HUD_COLOR);
        const char *hint = grove_get(w->grove)->hint;      /* a new grove: what is new in it */
        if (hint != NULL && w->wave > 1 && w->grove != w->grove_from && !w->guardian) {
            font_draw_text(r, hint, vec2(cx, cy + tune.hud_message_size * 1.3f), tune.hud_hint_size, FONT_ALIGN_CENTER, HUD_DIM);
        }
        if (w->wave == 1 && !w->demo) {   /* a first-game reminder (HOW TO PLAY comes back in M7) */
            font_draw_text(r, "ARROWS: MOVE   HOLD SPACE: FIRE   SHIFT: DASH   E: SPECIAL   ESC: PAUSE", vec2(cx, cy + tune.hud_message_size * 1.3f),
                           tune.hud_hint_size, FONT_ALIGN_CENTER, HUD_DIM);
            font_draw_text(r, "BREAK CRYSTALS TO CHARGE THE LANCE, THEN TAP FIRE", vec2(cx, cy + tune.hud_message_size * 1.3f + tune.hud_hint_size * 1.8f),
                           tune.hud_hint_size, FONT_ALIGN_CENTER, HUD_DIM);
        }
    } else if (w->phase == PHASE_WAVE_CLEAR) {
        font_draw_text(r, "WAVE CLEARED", vec2(cx, cy - tune.hud_message_size * 0.5f), tune.hud_message_size * 0.7f, FONT_ALIGN_CENTER, HUD_COLOR);
        if (w->harvest > 0) {
            snprintf(text, sizeof text, "HARVEST %d X %d", w->harvest, world_lumen_score(w));
            font_draw_text(r, text, vec2(cx, cy + tune.hud_message_size * 0.5f), tune.hud_message_size * 0.4f, FONT_ALIGN_CENTER,
                           (Color){ 1.0f, 0.85f, 0.3f, 1.0f });
        }
    } else if (w->phase == PHASE_GAME_OVER) {
        font_draw_text(r, "GAME OVER", vec2(cx, cy - tune.hud_message_size * 0.5f), tune.hud_message_size, FONT_ALIGN_CENTER, TITLE_COLOR);
        if (w->phase_time >= tune.game_over_input_delay) {
            font_draw_text(r, "FIRE: PLAY AGAIN   ESC: TITLE", vec2(cx, cy + tune.hud_message_size * 0.9f), tune.hud_message_size * 0.35f,
                           FONT_ALIGN_CENTER, HUD_DIM);
        }
    }
}
