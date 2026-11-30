/* =============================================================================
 * render3d/depth3d_terrain_internal.h: what the ground's two files share
 *
 * PRIVATE to render3d/depth3d_terrain.c (the CPU side) and
 * depth3d_terrain_gpu.c (the GPU side), and the water (depth3d_water*.c),
 * which draws the same rings: a rectangle of texels, where a level starts
 * in the CPU copy, working the smaller levels out again, the morph's
 * numbers and the ring grid's index lists. A game uses
 * render3d/depth3d_terrain.h only.
 *
 * Example (from depth3d_terrain_gpu.c's depth3_terrain_upload):
 *     Depth3TerrainRect rects[16] = { { x0, z0, w, h } };   // level 0's changed texels
 *     depth3_terrain_rebuild_levels(t, rects);              // fills rects[1 ..] as it goes
 * ============================================================================= */
#pragma once

#include <stddef.h>
#include "render3d/depth3d_terrain.h"

/* The morph, in a ring's own cells counted out from the eye (Chebyshev:
 * the larger of the x and z distances): it starts MORPH_START cells out and
 * is complete MORPH_CELLS later, one cell inside where a snapped ring's
 * edge can come nearest the eye (HALF - 1 cells). The vertex shader is
 * given the same two numbers (depth3d_terrain_gpu.c). */
enum {
    DEPTH3_TERRAIN_HALF = DEPTH3_TERRAIN_GRID / 2,
    DEPTH3_TERRAIN_MORPH_CELLS = DEPTH3_TERRAIN_GRID / 8,
    DEPTH3_TERRAIN_MORPH_START = DEPTH3_TERRAIN_HALF - 1 - DEPTH3_TERRAIN_MORPH_CELLS,
};

/* A rectangle of texels of one level (no wrap: inside the level). */
typedef struct Depth3TerrainRect {
    int x0, z0, w, h;
} Depth3TerrainRect;

/* Where level 'level' starts in the CPU copy, in floats (levels follow one another). */
size_t depth3_terrain_level_offset(int texels, int level);

/* THE RING GRID's index lists (depth3d_terrain_gpu.c; the water's rings,
 * render3d/depth3d_water.h, use them too): one GPU index buffer of 16-bit
 * indices holding ten lists one after another: list 0 every cell of the
 * DEPTH3_TERRAIN_GRID x DEPTH3_TERRAIN_GRID grid, lists 1..9 all but a
 * square hole in each of the nine places snapping puts it (a ring's
 * 'hole'). Vertex numbers count the grid's (GRID + 1)^2 vertices row by
 * row. The buffer is the caller's (SDL_ReleaseGPUBuffer); NULL (nothing to
 * free) if the GPU refused. Allocates 1.5 MB on the CPU for the call. */
SDL_GPUBuffer *depth3_terrain_make_indices(SDL_GPUDevice *gpu);
/* Where list 'variant' (0..9) starts in that buffer, in indices. */
Uint32 depth3_terrain_first_index(int variant);
/* How many indices list 'variant' has. */
Uint32 depth3_terrain_index_count(int variant);

/* Works out levels 1 .. level_count - 1 again over what changed:
 * 'rects[0]' is level 0's changed rectangle (read); rects[1 ..] are written
 * with each level's (room for level_count). */
void depth3_terrain_rebuild_levels(Depth3Terrain *t, Depth3TerrainRect *rects);
