/* =============================================================================
 * render/font.h: a neon VECTOR font drawn from straight line strokes
 *
 * Each character is a handful of line segments on a small 4x6 grid, like old
 * vector arcade displays. It needs no font files or libraries and stays sharp
 * at any size. Each stroke is a neon_line (render/neon.h), so text glows
 * in the bloom like everything else.
 *
 * Pure drawing functions, no state: the glyph table is constant data in
 * font.c. 'text' is BORROWED for the call only (an ordinary C string ending
 * in '\0'); nothing is kept or allocated. Used by every game's HUD and by
 * the engine's menus.
 *
 * Example (from halls/game/hud_draw.c):
 *     font_draw_text(r, text, vec2(m, y), size, FONT_ALIGN_LEFT, HUD);
 *     font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, y), size, FONT_ALIGN_CENTER, DIM);
 *     font_draw_text(r, text, vec2((float)GAME_WIDTH - m, y), size, FONT_ALIGN_RIGHT, HUD);
 * ============================================================================= */
#pragma once

#include "render/renderer.h"

/* Which point of the text pos.x names in font_draw_text. */
typedef enum FontAlign {
    FONT_ALIGN_LEFT,
    FONT_ALIGN_CENTER,
    FONT_ALIGN_RIGHT,
} FontAlign;

/* Draws 'text' with its TOP edge at pos.y. 'size' is the letter height in game
 * units. pos.x is the left edge, centre or right edge, depending on 'align'.
 * Lower-case letters are drawn as capitals. Unknown characters become spaces. */
void font_draw_text(Renderer *r, const char *text, Vec2 pos, float size,
                    FontAlign align, Color color);

/* Width in game units that 'text' would take up at 'size' (0 for ""): a
 * glyph is 4 grid units wide with 2 between glyphs, at size / 6 a unit. */
float font_text_width(const char *text, float size);

/* The size to draw 'text' at so it is at most 'max_width' wide: 'size'
 * itself when it fits (or 'max_width' is 0 or less: no limit), otherwise
 * just small enough (the width grows in step with the size, so one
 * division finds it). The title screen fits a long game name with it.
 * (engine 0.29) */
float font_fit_size(const char *text, float size, float max_width);
