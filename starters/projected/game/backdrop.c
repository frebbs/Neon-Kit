/* =============================================================================
 * game/backdrop.c: the field seen from a circling camera (see backdrop.h)
 * ============================================================================= */

#include "game/backdrop.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "game/world.h"

void backdrop_draw(Renderer *r, const Art *art, Uint64 tick, float alpha, float strength, const Color *lights)
{
    (void)art;
    (void)lights;
    const float t = ((float)tick + alpha) * GAME_TICK_DT;   /* seconds, between ticks */
    const float a = t * tune.menu_orbit_speed;
    const Vec3 eye = vec3(SDL_cosf(a) * tune.menu_orbit_radius, tune.menu_eye_height, SDL_sinf(a) * tune.menu_orbit_radius);
    View3 v;
    world_view(&v, eye, SDL_atan2f(-eye.x, -eye.z), tune.menu_pitch);   /* facing the middle */
    scene_draw_ground(r, &v, strength, t);
}

void backdrop_draw_title(Renderer *r, const Art *art, Uint64 tick, float alpha)
{
    (void)r; (void)art; (void)tick; (void)alpha;   /* YOUR GAME: a title picture, if it has one */
}
