/* =============================================================================
 * game/demo_bot.c: the scripted player (see demo_bot.h)
 * ============================================================================= */

#include "game/demo_bot.h"

#include <SDL3/SDL.h>

void demo_bot_input(const World *w, Input *in, Uint64 tick)
{
    for (int a = 0; a < ACTION_COUNT; a++) in->was_down[a] = in->down[a];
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

    /* On the game-over screen it taps FIRE now and then (to play again);
     * in play it holds FIRE while a crawler is in sight. */
    in->down[ACTION_FIRE] = w->phase == PHASE_GAME_OVER ? (tick % 30) == 0 : seen != NULL;
    for (int a = 0; a < ACTION_COUNT; a++) in->pressed[a] = in->down[a] && !in->was_down[a];

    /* The pointer: on the target (so the hero faces it). With none in sight,
     * a LEFT click on it every half second sends the hero walking there. */
    if (target == NULL) {
        input_set_mouse(in, in->mouse_x, in->mouse_y, false, false, false);
        return;
    }
    const Vec2 at = camera_to_screen(&w->camera, target->pos);
    input_set_mouse(in, at.x, at.y, seen == NULL && (tick % 30) == 0, false, false);
}
