/* =============================================================================
 * game/backdrop.h: the forest's living air, behind the menus and the field
 *
 * The thicket's "air" is drawn in code over the grove's painted backdrop:
 * rising motes, wandering and blinking fireflies, streams of falling spores
 * and sparks breathing up out of the root zone. Everything is a pure
 * function of the clock, so it needs no state, can't drift out of sync,
 * draws the same at any frame rate, and the rules never see it.
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>
#include "render/renderer.h"
#include "game/art.h"

/* Draws the lights for menu tick 'tick' (60 per second), interpolated by
 * 'alpha' (0..1) towards the next tick, at 'strength' (0..1: the play field
 * uses a dimmer backdrop than the title). 'art' may be NULL: no motes then.
 * 'lights' is three colours for the motes (the grove's: Grove.lights), or
 * NULL for Glasswood's own. */
void backdrop_draw(Renderer *r, const Art *art, Uint64 tick, float alpha, float strength, const Color *lights);

/* Living groves step 4: the title's video loop, full screen, for the screens
 * that stand alone (the title, the launch screen, the achievements and the
 * tables). Draw it BEFORE backdrop_draw so the lights float over it. Draws
 * nothing until the clip has streamed in (app.c asks for it on those screens). */
void backdrop_draw_title(Renderer *r, const Art *art, Uint64 tick, float alpha);
