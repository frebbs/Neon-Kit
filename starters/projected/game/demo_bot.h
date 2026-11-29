/* =============================================================================
 * game/demo_bot.h: a simple player made of code
 *
 * Turns to the nearest drone, fires when it is in the crosshair and backs
 * away from one that comes too close. Good enough to show the game playing
 * itself (the title's attract mode; Debug: NEON_SCENE=bot) and to give the
 * tests a player. It reads only what a player could see and has no
 * randomness of its own: the same World always gets the same input.
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* Fills 'in' with this tick's input for World 'w'. 'in' must be the same
 * struct every tick (it remembers what was held, to tell new presses). */
void demo_bot_input(const World *w, Input *in, Uint64 tick);
