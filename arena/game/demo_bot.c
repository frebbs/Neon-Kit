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
    /* A hop every second and a half, so the demo shows the jump too. */
    in->down[ACTION_JUMP] = w->phase == PHASE_PLAYING && (tick % 90) == 0;
    for (int a = 0; a < ACTION_COUNT; a++) in->pressed[a] = in->down[a] && !in->was_down[a];
    in->move_x = in->move_y = 0.0f;

    /* The nearest enemy, if there is one. 'nearest' is a borrowed look into
     * the World: never changed, never freed. */
    const Vec2 me = w->player.body.pos;
    const Enemy *nearest = NULL;
    float best = 1.0e9f;
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *e = &w->enemies[i];
        if (!e->active) continue;
        const float d = vec2_length(vec2_sub(e->body.pos, me));
        if (d < best) { best = d; nearest = e; }
    }
    if (nearest == NULL) {   /* nothing to shoot: stroll back towards the middle of the land */
        const float dx = 960.0f - me.x;
        in->move_x = dx > 40.0f ? 1.0f : dx < -40.0f ? -1.0f : 0.0f;
        return;
    }
    /* Which of the eight ways is nearest to the enemy's direction: the angle
     * to it, rounded to a multiple of 45 degrees (a quarter of pi). */
    const Vec2 to = vec2_sub(nearest->body.pos, me);
    const float eighth = SDL_PI_F / 4.0f;
    const float angle = SDL_roundf(SDL_atan2f(to.y, to.x) / eighth) * eighth;
    const Vec2 want = vec2(SDL_cosf(angle), SDL_sinf(angle));
    /* Already pointing that way (the dot product of two unit vectors is 1
     * when they agree): stand and fire. Otherwise push that way for a tick. */
    const Vec2 aim = w->player.aim;
    if (aim.x * want.x + aim.y * want.y > 0.99f) return;
    in->move_x = want.x > 0.3f ? 1.0f : want.x < -0.3f ? -1.0f : 0.0f;
    in->move_y = want.y > 0.3f ? 1.0f : want.y < -0.3f ? -1.0f : 0.0f;
}
