/* =============================================================================
 * game/demo_bot.c: the scripted player (see demo_bot.h)
 * ============================================================================= */

#include "game/demo_bot.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "render3d/math3d.h"

/* YOUR GAME: how its bot plays. It fills the same Input a player's keys would. */
void demo_bot_input(const World *w, Input *in, Uint64 tick)
{
    for (int a = 0; a < ACTION_COUNT; a++) {
        in->was_down[a] = in->down[a];
        in->down[a] = false;
    }
    for (int k = 0; k < AXIS_COUNT; k++) in->axis[k] = 0.0f;
    in->mouse_dx = in->mouse_dy = 0.0f;

    /* The nearest drone ('const': a look into the World, never a change). */
    const Player *p = &w->player;
    const Drone *target = NULL;
    float best = 1.0e30f;
    for (int i = 0; i < DRONE_MAX; i++) {
        const Drone *d = &w->drones[i];
        const float dist = vec3_length(vec3_sub(d->pos, p->pos));
        if (d->active && dist < best) {
            best = dist;
            target = d;
        }
    }
    if (w->phase == PHASE_GAME_OVER || target == NULL) {
        in->down[ACTION_FIRE] = w->phase == PHASE_GAME_OVER && (tick % 30) == 0;   /* tap FIRE to play again */
        in->axis[AXIS_LOOK_X] = 0.3f;                                               /* look round */
    } else {
        /* Turn the view towards it: the yaw and pitch that would face it. */
        const Vec3 to = vec3_sub(target->pos, world_eye(w, 1.0f));
        const float yaw = SDL_atan2f(to.x, to.z), pitch = -SDL_atan2f(to.y, SDL_sqrtf(to.x * to.x + to.z * to.z));
        const float dyaw = angle_delta(p->yaw, yaw), dpitch = pitch - p->pitch;
        in->axis[AXIS_LOOK_X] = clampf(dyaw * 4.0f, -1.0f, 1.0f);
        in->axis[AXIS_LOOK_Y] = clampf(dpitch * 4.0f, -1.0f, 1.0f);
        in->down[ACTION_FIRE] = SDL_fabsf(dyaw) < 0.05f && SDL_fabsf(dpitch) < 0.08f;
        in->axis[AXIS_MOVE_Y] = best < tune.arena_half * 0.3f ? 1.0f : 0.0f;          /* too close: step back */
        in->axis[AXIS_MOVE_X] = ((tick / 120) % 2 == 0) ? 0.5f : -0.5f;              /* and sidestep now and then */
    }
    for (int a = 0; a < ACTION_COUNT; a++) in->pressed[a] = in->down[a] && !in->was_down[a];
    in->move_x = in->axis[AXIS_MOVE_X];
    in->move_y = in->axis[AXIS_MOVE_Y];
}
