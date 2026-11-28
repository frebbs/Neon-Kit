/* =============================================================================
 * game/demo_bot.c: the scripted player (see demo_bot.h)
 * ============================================================================= */

#include "game/demo_bot.h"

void demo_bot_input(const World *w, Input *in, Uint64 tick)
{
    /* The eight ways to walk, clockwise from "right" (+y is down the screen). */
    static const float WAYS[8][2] = { { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 } };
    enum { TICKS_PER_WAY = 50 };

    for (int a = 0; a < ACTION_COUNT; a++) in->was_down[a] = in->down[a];
    /* On the game-over screen it taps FIRE now and then (to play again);
     * otherwise it holds FIRE. */
    in->down[ACTION_FIRE] = w->phase != PHASE_GAME_OVER || (tick % 30) == 0;
    for (int a = 0; a < ACTION_COUNT; a++) in->pressed[a] = in->down[a] && !in->was_down[a];

    /* A turn every TICKS_PER_WAY ticks; every third stretch it stands still
     * and just fires, so the round doesn't close into a small circle. */
    const Uint64 step = tick / TICKS_PER_WAY;
    const float *way = WAYS[(step * 3) % 8];   /* 'way' points at one row of the table: two floats */
    const bool rest = (step % 3) == 2;
    in->move_x = rest ? 0.0f : way[0];
    in->move_y = rest ? 0.0f : way[1];
}
