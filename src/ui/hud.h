/* =============================================================================
 * ui/hud.h: putting things on the screen's edges and corners
 *
 * A game's HUD (score, lives, a map, a weapon, a message) sits at places
 * that differ from game to game: one wants the score top-left, another
 * bottom-centre. Instead of writing pixel positions, a game names an ANCHOR
 * (one of nine: the four corners, the four edge middles, the centre) and a
 * margin, and asks where that is. Text is lined up to match: left-aligned
 * at a left anchor, right-aligned at a right one, centred in the middle.
 *
 * Anchors are numbers 0..8, so a game can keep them in its tuning file and
 * move its HUD about without a rebuild:
 *
 *     0 top-left      1 top-centre      2 top-right
 *     3 middle-left   4 centre          5 middle-right
 *     6 bottom-left   7 bottom-centre   8 bottom-right
 *
 * Everything is in game units on the 1920 x 1080 screen (not the world:
 * draw the HUD after camera_end).
 * ============================================================================= */
#pragma once

#include "core/math.h"
#include "render/font.h"
#include "render/renderer.h"

typedef enum HudAnchor {
    HUD_TOP_LEFT, HUD_TOP_CENTRE, HUD_TOP_RIGHT,
    HUD_MIDDLE_LEFT, HUD_CENTRE, HUD_MIDDLE_RIGHT,
    HUD_BOTTOM_LEFT, HUD_BOTTOM_CENTRE, HUD_BOTTOM_RIGHT,
    HUD_ANCHOR_COUNT
} HudAnchor;

/* The point of the screen that 'anchor' names, 'margin_x' in from the side
 * edges and 'margin_y' in from the top or bottom. (A centre anchor ignores
 * the margin on the axis it is centred on. An anchor out of range is the
 * top-left.) */
Vec2 hud_place(HudAnchor anchor, float margin_x, float margin_y);

/* How text at that anchor lines up: left, centre or right. */
FontAlign hud_align(HudAnchor anchor);

/* Draws 'text' at the anchor, 'line' lines of 'size' further into the
 * screen (line 0 is at the margin; line 1 is the next line down from a top
 * anchor, the next line UP from a bottom one), lined up to suit the anchor.
 * A row of text 'size' tall always fits inside the margin. */
void hud_text(Renderer *r, HudAnchor anchor, float margin_x, float margin_y, int line, const char *text, float size, Color color);
