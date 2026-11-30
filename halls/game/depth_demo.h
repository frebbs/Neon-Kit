/* =============================================================================
 * game/depth_demo.h: a proving ground for the lit pass's GPU geometry
 *
 * OFF unless the environment variable NEON_HALLS_DEPTH_DEMO is set, so the
 * game looks and plays exactly as without it. Set, scene_draw_world draws
 * this instead of the halls: an open plain of 700 rocks round the walking eye,
 * drawn one of two ways, so the same picture can be measured both ways
 * (NEON_BENCH=1, docs/guide/08-testing.md):
 *   NEON_HALLS_DEPTH_DEMO=stream   every rock built on the CPU every frame (props3_rock)
 *   NEON_HALLS_DEPTH_DEMO=gpu      four rock meshes made once, 700 instances (render3d/depth3d_mesh.h)
 * The rules (the World) are untouched: only the drawing changes.
 *
 * OWNERSHIP: the meshes are this file's (statics), made on the first frame
 * with a GPU and released by depth_demo_shutdown (the GPU shutdown hook).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "render3d/depth3d.h"

/* True when NEON_HALLS_DEPTH_DEMO names a way to draw (read once). */
bool depth_demo_on(void);
/* The demo's world into 'd' (between depth3_begin and depth3_end), seen
 * from 'eye' (the halls' walking eye, 1.7 m over the plain at y = 0). */
void depth_demo_draw(Depth3 *d, Vec3 eye);
/* Releases what the demo keeps on the GPU (safe if nothing). */
void depth_demo_shutdown(void);
