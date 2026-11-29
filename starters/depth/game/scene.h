/* =============================================================================
 * game/scene.h: the 3D scene (game/scene_draw.c), drawn by world_draw
 * (game/world_draw.c) between depth3_begin and depth3_end
 *
 * Drawing only READS the World. The level's brushes and everything standing
 * or moving in it go into one lit Depth3 pass (render3d/depth3d.h), through
 * the world kit's shapes (render3d/props3d.h).
 * ============================================================================= */
#pragma once

#include "render3d/depth3d.h"
#include "game/world.h"

/* The sky: a big box round the eye, drawn with the sky pattern. */
void scene_draw_sky(Depth3 *d, Vec3 eye);
/* The level and everything in it, seen from 'eye', 'alpha' (0..1) of the way to the next tick. */
void scene_draw_world(Depth3 *d, const World *w, Vec3 eye, float alpha);
/* The gun in the player's hands (after depth3_end_casters: it casts no shadow). */
void scene_draw_gun(Depth3 *d, const World *w, Vec3 eye, float yaw, float pitch);
