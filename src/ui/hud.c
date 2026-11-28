/* =============================================================================
 * ui/hud.c: putting things on the screen's edges and corners (see hud.h)
 * ============================================================================= */

#include "ui/hud.h"

#include "core/config.h"

/* An anchor's column (0 left, 1 centre, 2 right) and row (0 top, 1 middle,
 * 2 bottom): the nine are numbered row by row, so these are a remainder
 * and a division by three. */
static int column(HudAnchor anchor)
{
    return (anchor >= 0 && anchor < HUD_ANCHOR_COUNT) ? (int)anchor % 3 : 0;
}

static int row(HudAnchor anchor)
{
    return (anchor >= 0 && anchor < HUD_ANCHOR_COUNT) ? (int)anchor / 3 : 0;
}

Vec2 hud_place(HudAnchor anchor, float margin_x, float margin_y)
{
    const float xs[3] = { margin_x, (float)GAME_WIDTH * 0.5f, (float)GAME_WIDTH - margin_x };
    const float ys[3] = { margin_y, (float)GAME_HEIGHT * 0.5f, (float)GAME_HEIGHT - margin_y };
    return vec2(xs[column(anchor)], ys[row(anchor)]);
}

FontAlign hud_align(HudAnchor anchor)
{
    static const FontAlign ALIGN[3] = { FONT_ALIGN_LEFT, FONT_ALIGN_CENTER, FONT_ALIGN_RIGHT };
    return ALIGN[column(anchor)];
}

void hud_text(Renderer *r, HudAnchor anchor, float margin_x, float margin_y, int line, const char *text, float size, Color color)
{
    Vec2 at = hud_place(anchor, margin_x, margin_y);
    const float step = size * 1.6f * (float)line;
    /* font_draw_text wants the TOP of the letters. From a top anchor lines
     * go down; from a bottom one the first line sits ON the margin and the
     * rest go up; in the middle row the first line is centred on it. */
    switch (row(anchor)) {
    case 0:  at.y += step; break;
    case 2:  at.y -= size + step; break;
    default: at.y += step - size * 0.5f; break;
    }
    font_draw_text(r, text, at, size, hud_align(anchor), color);
}
