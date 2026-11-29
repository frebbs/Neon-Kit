/* =============================================================================
 * render3d/depth3d_detail.h: the surface detail pictures, inside depth3d
 *
 * PRIVATE to the 3D pass: depth3d.c calls these; a game uses depth3d.h
 * only (depth3_load_details, depth3_set_detail and the Depth3Scene's
 * detail_ fields).
 * ============================================================================= */
#pragma once

#include "render3d/depth3d.h"

/* Makes the sampler and a 1 x 1 FLAT detail texture (one layer, the middle
 * grey: no shading, no relief), so the pass can always bind one. False if
 * the GPU refused (logged). */
bool depth3_detail_init(Depth3 *d);

/* Releases the detail texture and sampler (safe if there are none). */
void depth3_detail_release(Depth3 *d);

/* Steps 1 to 4 of depth3d_detail.c for one decoded picture: level 0 of a
 * layer 'size' texels square into 'out' (RGBA: the evened grey, its slope
 * across and down), using 'grey' (size x size floats) as scratch. Pure (no
 * GPU): the tests check it. False if 'px' holds no picture. */
bool depth3_detail_prepare(const TexturePixels *px, Uint8 *out, Uint32 size, float *grey);
