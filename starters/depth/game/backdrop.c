/* =============================================================================
 * game/backdrop.c: lights drifting in the dark (see backdrop.h)
 *
 * The engine's drifting lights (render/backdrop_lights.h) with its default
 * style. YOUR GAME: change the style's fields, or draw a scene of its own.
 * ============================================================================= */
#include "game/backdrop.h"

#include "render/backdrop_lights.h"

void backdrop_draw_title(Renderer *r, const Art *art, Uint64 tick, float alpha)
{
    (void)r; (void)art; (void)tick; (void)alpha;
}

void backdrop_draw(Renderer *r, const Art *art, Uint64 tick, float alpha, float strength, const Color *lights)
{
    const BackdropLights style = backdrop_lights_defaults();   /* a small struct returned by value: nothing to free */
    backdrop_lights_draw(r, art, tick, alpha, strength, lights, &style);
}
