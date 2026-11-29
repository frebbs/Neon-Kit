/* =============================================================================
 * game/backdrop.h: what moves behind the menus (part of the contract)
 *
 * The engine's menu screens call both functions; what they draw is the
 * game's choice. Everything is a pure function of the clock: no state.
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>
#include "render/art.h"
#include "render/renderer.h"

/* The lights for menu tick 'tick' (60 a second), 'alpha' (0..1) towards the
 * next, at 'strength' (0..1); 'lights' is three colours, or NULL for the default. */
void backdrop_draw(Renderer *r, const Art *art, Uint64 tick, float alpha, float strength, const Color *lights);

/* Under the lights on the title screens (a painting, a loop): nothing here. */
void backdrop_draw_title(Renderer *r, const Art *art, Uint64 tick, float alpha);
