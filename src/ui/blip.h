/* =============================================================================
 * ui/blip.h: one thing marked on a map or a radar
 *
 * A HUD map (ui/minimap.h) and a radar (ui/radar.h) both show things as
 * small squares: where the thing is in the world, its colour and how big
 * its square is. A game fills an array of HudBlip each frame (a fixed
 * array of its own, on the stack or static) and hands it over; the map
 * only reads it during the call.
 * ============================================================================= */
#pragma once

#include "render/renderer.h"   /* Color */
#include "render3d/math3d.h"   /* Vec3 */

typedef struct HudBlip {
    Vec3  pos;     /* where it is in the world (a map uses x and z; a radar all three) */
    Color color;
    float size;    /* the square's side, screen units */
} HudBlip;
