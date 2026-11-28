/* =============================================================================
 * game/demo_bot.h: a simple player made of code
 *
 * Holds fire and walks a round of the eight directions, a moment each:
 * enough to show the figure moving and shooting by itself (the title's
 * attract mode; Debug: NEON_SCENE=bot) and to give the tests a player that
 * exercises the rules. It has no randomness of its own: the same tick
 * always gets the same inputs.
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* Fills 'in' with this tick's presses for World 'w'. 'in' must be the same
 * struct every tick (it remembers what was held, to tell new presses). */
void demo_bot_input(const World *w, Input *in, Uint64 tick);
