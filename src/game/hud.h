/* =============================================================================
 * game/hud.h: the in-game overlay (score, hi-score, lives, wave, messages)
 *
 * The field fills the whole screen (DESIGN.md 4), so the HUD is a thin
 * translucent strip along the top edge rather than side panels. M8 adds the
 * special slots and the weapon timer along the bottom.
 * ============================================================================= */
#pragma once

#include "render/renderer.h"

struct World;   /* a "forward declaration": hud.c includes world.h itself */

/* Draws the HUD and the phase messages (WAVE n, GAME OVER) over the field. */
void hud_draw(const struct World *w, Renderer *r);
