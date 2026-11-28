/* =============================================================================
 * render3d/billboard.h: upright pictures standing in a 3D view
 *
 * A BILLBOARD is a flat picture that always faces the camera, standing
 * upright at a point of the world: a tree, a post, a puff of smoke. Seen
 * from the side it would vanish, so it simply never is: it turns with the
 * view. The camera never rolls (render3d/view3d.h), so "upright" stays
 * upright on the screen.
 *
 * The picture can be part of an atlas: (uv0, uv1) are its top left and
 * bottom right corners in the texture (each 0..1). Its bottom edge stands
 * on 'base'; its size is in world units, so it shrinks with distance.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "render/renderer.h"
#include "render/texture.h"
#include "render3d/view3d.h"

/* Draws 'tex' (the part from uv0 to uv1) 'width' x 'height' world units,
 * standing on 'base', times 'tint'. False (nothing drawn) if the base is
 * nearer than the near plane or the texture is not loaded. */
bool billboard3_draw(Renderer *r, const View3 *v, const Texture *tex, Vec3 base, float width, float height,
                     Vec2 uv0, Vec2 uv1, Color tint);
