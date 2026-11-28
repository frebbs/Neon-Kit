/* =============================================================================
 * game/demo_bot.c: the scripted player (see demo_bot.h)
 * ============================================================================= */

#include "game/demo_bot.h"

#include <SDL3/SDL.h>

void demo_bot_input(const World *w, Input *in, Uint64 tick)
{
    for (int a = 0; a < ACTION_COUNT; a++) in->was_down[a] = in->down[a];
    /* On the game-over screen it taps FIRE now and then (to play again);
     * otherwise it holds FIRE. */
    in->down[ACTION_FIRE] = w->phase != PHASE_GAME_OVER || (tick % 30) == 0;
    for (int a = 0; a < ACTION_COUNT; a++) in->pressed[a] = in->down[a] && !in->was_down[a];
    in->move_x = in->move_y = 0.0f;

    /* The nearest crawler, and the nearest one in plain sight. 'nearest'
     * and 'seen' are borrowed looks into the World: never changed or freed. */
    const Vec2 me = w->player.pos;
    const Enemy *nearest = NULL, *seen = NULL;
    float best = 1.0e9f, best_seen = 1.0e9f;
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *e = &w->enemies[i];
        if (!e->active) continue;
        const float d = vec2_length(vec2_sub(e->pos, me));
        if (d < best) { best = d; nearest = e; }
        if (d < best_seen && !tilemap_path_blocked(&w->room, me, e->pos)) { best_seen = d; seen = e; }
    }
    const Enemy *target = seen != NULL ? seen : nearest;
    if (target == NULL) return;   /* an empty room: stand and wait for the next */

    /* Which of the eight ways is nearest to its direction: the angle to it,
     * rounded to a multiple of 45 degrees (a quarter of pi). */
    const Vec2 to = vec2_sub(target->pos, me);
    const float eighth = SDL_PI_F / 4.0f;
    const float angle = SDL_roundf(SDL_atan2f(to.y, to.x) / eighth) * eighth;
    const Vec2 want = vec2(SDL_cosf(angle), SDL_sinf(angle));
    /* In sight and already facing it (the dot product of two unit vectors
     * is 1 when they agree): stand and fire. Otherwise push that way. */
    const Vec2 aim = w->player.aim;
    if (seen != NULL && aim.x * want.x + aim.y * want.y > 0.99f) return;
    in->move_x = want.x > 0.3f ? 1.0f : want.x < -0.3f ? -1.0f : 0.0f;
    in->move_y = want.y > 0.3f ? 1.0f : want.y < -0.3f ? -1.0f : 0.0f;
}
