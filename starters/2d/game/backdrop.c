/* =============================================================================
 * game/backdrop.c: drifting lights in the dark (see backdrop.h)
 *
 * The engine's drifting lights (render/backdrop_lights.h: motes, fireflies
 * and spores, all pure functions of the clock) in their default style.
 * YOUR GAME: change fields of the style (colours, counts, speeds; a game
 * reads them from its tuning file, rooms/game/backdrop.c) or draw your own.
 * ============================================================================= */

#include "game/backdrop.h"

#include "render/backdrop_lights.h"

void backdrop_draw_title(Renderer *r, const Art *art, Uint64 tick, float alpha)
{
    (void)r; (void)art; (void)tick; (void)alpha;   /* nothing under the lights */
}

void backdrop_draw(Renderer *r, const Art *art, Uint64 tick, float alpha, float strength, const Color *lights)
{
    /* The style is a small struct returned BY VALUE (a copy): nothing to keep or free. */
    const BackdropLights style = backdrop_lights_defaults();
    backdrop_lights_draw(r, art, tick, alpha, strength, lights, &style);
}
