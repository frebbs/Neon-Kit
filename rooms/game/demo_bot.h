/* =============================================================================
 * game/demo_bot.h: a simple player made of code
 *
 * Holds fire and turns to face the nearest crawler it can see (no wall in
 * between), to the nearest of the eight ways: it pushes that way for one
 * tick and then stands and fires. With none in sight it walks towards the
 * nearest. It never runs away, so it loses in the end: good enough to show
 * the game playing itself and to give the tests a player. It only reads
 * what a player could see, and has no randomness of its own: the same
 * World always gets the same inputs.
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* Fills 'in' with this tick's presses for World 'w'. 'in' must be the same
 * struct every tick (it remembers what was held, to tell new presses). */
void demo_bot_input(const World *w, Input *in, Uint64 tick);
