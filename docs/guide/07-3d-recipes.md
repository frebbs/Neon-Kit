# 3D recipes: views, meshes, collisions and lands

Part of the guide to making a game on Neon Kit: [the contents](../MAKING_A_GAME.md). For a **3D projected** game (views, meshes, the painter, clipping,
lands, sky, a chase camera, a radar), and for the 3D pieces a depth game shares with it (collisions, orientation,
homing, fog). The 3D chapters, in reading order for a depth game: [the quick start](3d-quick-start.md), [the lit pass](3d-lit-pass.md), [solids and movement](3d-solids-and-movement.md), [walkers and their way](3d-walkers-nav.md), [the world kit](3d-world-kit.md); this chapter is the projected kind's. The [projected cookbook](cookbook-projected.md) is the short route with code to copy.

[The 3D quick start](3d-quick-start.md) is the short route to a first-person game; these are the parts. How many
vertices a frame holds is in [2D recipes](06-2d-recipes.md) ("How much fits"), and screen shake for a 3D eye in "Screen
shake" there.

**A world in 3D perspective** (`render3d/`). The renderer is 2D with no depth buffer, so a 3D scene is projected by the game
and drawn far to near (as Neon Skimmer does, in its own repository):
1. Each frame, make a `View3` with `view3_init` (where the eye is, its yaw and pitch, the field of view). Work the eye out
   from the interpolated place of what it follows, so motion stays smooth.
2. Put everything that might show in a `Painter3` (keep it `static`: it is big): `painter3_add(&p, view3_depth(&v, where),
   KIND, index)` for each, skipping what `view3_sphere_visible` rules out. Give a thing that stands on something a slightly
   smaller depth than what it stands on, so it is drawn after it.
3. `painter3_sort`, then draw the items in order: project points with `view3_project` and draw with `renderer_triangle` and
   `renderer_line`; for objects, describe them once as a `Mesh3` (`static const` tables of points, lines and faces) and
   `mesh3_draw` them with a `Mesh3Style` (a palette, a line width, a brightness for fog, a light).

**Pictures in a 3D world** (deprecated for 3D games (engine 0.32): draw vector shapes and meshes; a better 3D picture path may come later. Sprites and pictures are for 2D games; nothing is removed, so a 3D game that
uses them, Neon Skimmer's trees, keeps working). Put the scene's pictures in ONE atlas image (a grid of cells, one of them pure white) listed in
`game/art.def`. Before drawing the sorted scene, `renderer_set_atlas(r, atlas, white_u, white_v)` (the middle of the white
cell); then a surface is `renderer_textured_triangle` with the cell's texture coordinates, a tree or a post is
`billboard3_draw`, and the neon lines and fills drawn between them share the same draw run. `renderer_set_atlas(r, NULL,
0, 0)` before the HUD. Keep the vector drawing for when `art_get` returns NULL (no file, or GRAPHICS set to VECTOR). Neon
Skimmer's `tools/build_atlas.py` shows one way to build an atlas from generated images (tileable textures by mirroring,
cut-outs with BiRefNet).

**A GPU pass of your own: a depth buffer, your own shaders** (engine 0.26). The renderer draws 2D triangles in order;
a game that needs more (a depth buffer for rooms seen from inside, lighting per pixel) can record its OWN passes on the
frame's command buffer. In `world_draw`, between the engine's begin and end of the frame, `r->cmd` is open and no render
pass is running: begin a copy pass and a render pass of your own on it, into a texture of your own in `POSTFX_HDR_FORMAT`
(sized from `r->scene_width`), then hand that texture to the batch with `renderer_sprite` over the whole 1920 x 1080: the
bloom and tone mapping apply to it, and the HUD drawn after lies on top. Skip it when `r->collecting` (the drawing tests
have no GPU). List your GLSL files in `game.cmake`, `set(NEON_GAME_SHADERS game/shaders/mine.vert game/shaders/mine.frag)`:
they are compiled into the game's `shaders/` folder beside the engine's, so `shader_load(gpu, "mine.vert.spv", ...)` finds
them (a name of the engine's own is refused). Make your GPU objects on the first frame and release them in a function
named by `#define GAME_GPU_SHUTDOWN my_gpu_shutdown` in `game/game_info.h` (`void my_gpu_shutdown(struct SDL_GPUDevice *gpu)`):
the engine calls it at shutdown once the GPU is idle, before it destroys the device. Neon FPV (`../3dFpvShooter`,
`game/depth3d/`) is the worked example: a depth-buffered, lit 3D pass.

**Things that reach past the camera (first-person views).** `view3_project` refuses a point nearer than the near plane,
and `mesh3_draw` then draws nothing. For long walls, floors and anything the camera can stand inside, include
`render3d/clip3d.h`: draw world lines with `view3_line(r, &view, a, b, width, colour)`, fills with
`view3_triangle(r, &view, a, b, c, colour)`, pictures with `view3_textured_triangle(r, &view, &tex, a, b, c, ta, tb, tc,
tint)`, and swap `mesh3_draw` for `mesh3_draw_clipped` (the same arguments). Each of the three `view3_` calls returns
false when nothing was in front. For your own drawing, `view3_clip_triangle(&view, corners, uvs, out)` returns 0, 3 or 4
corners described from the camera; put each on the screen with `view3_project_camera`, and draw four corners as
`out[0] out[1] out[2]` and `out[0] out[2] out[3]`. Sort by the depth of the unclipped shape, as before. Keep `near` well
above zero (a point on the plane is magnified by `focal / near`).

**A thing that banks, loops or tumbles** (`render3d/orient3d.h`, `render3d/mesh3d_oriented.h`).
1. Keep a `Quat` in the thing's state, starting from `quat_identity()` or `quat_from_yaw_pitch_roll(yaw, pitch, roll)`
   (yaw 0 north, a quarter turn east; pitch positive nose down; roll positive banking right).
2. In the tick, turn it about its own axes by multiplying on the right, then normalise:
   `q = quat_normalise(quat_mul(q, quat_from_axis_angle(vec3(0, 0, 1), -roll_rate * dt)));` (about its own +z a negative
   angle banks right; about +x a positive angle drops the nose; about +y a positive angle turns right). To ease towards
   a target use `quat_nlerp(q, target, k)`.
3. To draw: `const Basis3 b = quat_to_basis(q);` then `mesh3_draw_oriented(r, &view, &MESH, pos, scale, &b, &style)` with
   a `Mesh3OrientedStyle style = { .base = { .palette = ..., .line_width = ..., .brightness = 1.0f } }`. `b.forward` is
   also the direction to thrust or fire along.
4. For a closed shape, list every face's corners clockwise as seen from outside and set `.cull_back = true`: the far
   side is not drawn. `.light_one_side = true` then leaves faces turned from the light at the ambient level.
5. A camera that rolls with the craft: each frame `view3r_init(&cam, eye, &b, fov, screen, centre, near)` (or
   `view3r_init_angles`), project with `view3r_project`, draw meshes with `mesh3_draw_oriented_roll`, and pass
   `&cam.base` where a `View3` is asked for (the painter's depths and the particles sort correctly). Draw upright pictures with
   `billboard3_draw_roll(r, &cam, tex, base, width, height, uv0, uv1, tint)` (`render3d/billboard.h`): they stand upright
   in the world and lean with the horizon; `billboard3_draw` through `&cam.base` would stand them where the un-rolled
   camera sees them. Through it, draw the walls of anything the camera flies into with `view3r_line` and
   `view3r_triangle` (`render3d/clip3d.h`: the part in front of the near plane is kept) and each particle with
   `particle3_draw_roll` (engine 0.16). `orbit/game/scene_draw.c` does all of it: the station's panels, the dock's
   walls, the foes, the rocks and the effects in one far-to-near list through a camera that banks with the fighter.

**Things that collide in 3D.** Include `physics/collide3d.h`; shapes are values built on the spot and results go into
a local `Hit3` or `Vec3`.
- *Walking into walls and trees (slide):* move, then push out of everything near.
  ```c
  Sphere3 me = { pos, 0.5f };
  me.center = vec3_add(me.center, vec3_scale(vel, dt));
  Vec3 push;
  if (sphere3_resolve_aabb(me, wall, &push)) me.center = vec3_add(me.center, push);
  if (sphere3_resolve_cylinder(me, (Cylinder3){ tree_foot, 0.4f, 6.0f }, &push)) me.center = vec3_add(me.center, push);
  ```
- *Fast things that must not tunnel (shots):* sweep instead of step.
  ```c
  Hit3 hit;
  Vec3 move = vec3_scale(vel, dt);
  if (sweep3_sphere_aabb(shot, move, wall, &hit)) {
      shot.center = vec3_add(shot.center, vec3_scale(move, hit.t));   /* stop at the wall */
      /* bounce: vel -= 2 (vel . n) n;  or slide: collide3_slide(vec3_scale(move, 1 - hit.t), hit.normal) */
  }
  ```
- *Aiming and line of sight:* `ray3_sphere`, `ray3_aabb`, `ray3_triangle`, `ray3_ground((Ray3){ eye, dir }, 0.0f, &hit)`;
  with a `dir` of length 1, `hit.t` is the distance, and the nearest of several hits is the smallest `t`.
- A sweep that starts already touching reports `t = 0`: resolve first, then sweep.

Keep the camera's yaw in the World if the controls depend on it (a chase camera with controls relative to the view): then
the rules stay deterministic and the tests can check it.

**Effects in a 3D world** (`render3d/particle3d.h`). Keep a `Particles3` in the World (its own seed, so effects never
change the rules), call `particles3_update` every tick (with a ground function, sparks die on the land and smoke rests
on it), and spawn with `particles3_explosion / exhaust / motes` or `particle3_spawn`. When drawing, add them to the
same Painter3 as the scene (`particles3_add_to_painter(&ps, &painter, &view, DRAW_FX, 0, alpha)`) and draw each in turn
with `particle3_draw`, passing your fog.

**Falling shots that hit** (`physics/aim3d.h`). Give `aim3_solution` where the shot leaves, the shooter's velocity,
the target's place and velocity and an `Aim3Shot` (speed, gravity, life): it returns the way to point. For a target
lock, keep an `Aim3Lock` in the World (`aim3_lock_clear`), fill an array of `Aim3Candidate` each tick (in a world
that wraps, each at its copy nearest the shooter) and call `aim3_lock_update` with the guns' direction, a cone, a range
and the seconds a lock takes; fire along `aim3_fire_direction(&lock, gun, assist)`. Draw the sight with `ui/reticle.h`:
project `lock.at` through your camera, pick the brackets' half size from `reticle_progress(&lock, need)` (the orbit
example: `lerpf(70, 30, k)`), `reticle_brackets(r, s, half, lock.locked, &style)`, and where
`reticle_lead_point(from, lock.at, lock.aim)` lands, `reticle_lead(r, lead, &style)`. The `ReticleStyle` holds the
colours, the arm share, plain or neon lines, the word under a locked target and the ring. `orbit/game/hud_draw.c`
(`draw_aim`) is the worked example; Neon Skimmer's TARGET LOCK is another.

**A land of hills, sea and landing pads that wraps round** (`physics/heightmap.h`). Keep a `HeightMap` in the World (256
KB: never on the stack) and fill a `HeightMapShape` from your tuning values (the grid's size, a power of two up to 256;
the tile's width; octaves, base period, roughness and shape power of the noise; the highest height and the sea's share;
the pads' radius, ramp and height; how many outposts and how far apart). `heightmap_generate(&w->land, seed, &shape)` at
the start of a game; ask `heightmap_height_at(&land, x, z)` for the ground under a point, `heightmap_tile_is_sea`,
`heightmap_pad_at` (0 the home pad in the middle, then the outposts) and `heightmap_near_pad`; `heightmap_world_size`
is the width to wrap with (`physics/wrap.h`). Keep what is your game's beside it (which world it is, its colours).
To draw it (`render3d/landdraw.h`): `landdraw_queue(&painter, &land, &view, tiles_ahead, DRAW_TILE)` with the rest of the
scene, then for each DRAW_TILE item `landdraw_tile(r, &land, &view, item->index, my_tile_look, &my_ctx)`. Your
`LandTileStyle` gets the projected `LandTile` (unwrapped i, j; heights; screen corners; depth) and fills a
`LandTileLook` (flat fill or a picture with its uv, an outline), or returns false for a tile lost in the fog;
`landdraw_slope_light` lights it by its slope. `landdraw_ground_quad` lays a shadow on the ground under a craft and
`landdraw_ground_marker` a square and a cross where the shots would land. Neon Skimmer's land is the worked example.

**Fog in a 3D scene** (`render3d/fog3d.h`). Write one function of the depth that passes your numbers, and use it for the
scene's brightness and as particle3d's fog: `static float scene_fog(float d) { return fog3_linear(d, tune.fog_start,
tune.fog_end, tune.fog_floor); }` (the orbit example), or `fog3_linear_reach(d, reach, start_share, end_share)` with
the land's `landdraw_reach`.

**Trees, rocks or ruins scattered over the land** (`physics/scatter.h`). Fill a `ScatterRules` (four salts of your own,
the density noise's period and edge, the density, the jitter, the steepest slope, the tiles kept clear round pads, an
optional `avoid` callback) and `scatter_plant(spots, MAX, &land, seed, &rules)` into a fixed array of `ScatterSpot` in the
World; hash each spot's tile (`hash_lattice01(seed, salt, spot.i, spot.j)`) for its kind, size and turn. For hits,
`scatter_grid_build(&grid, spots, count, &land, 4, widest_radius)` once, then `scatter_grid_hit(&grid, spots, p, my_solid,
ctx)`: your `ScatterSolid` says whether spot n counts now and gives its cylinder's radius and top. The answer is the
lowest-numbered spot hit, the same as checking every one (`scatter_hit_scan`).

**A map of the whole world, and a radar** (`ui/minimap.h`, `ui/radar.h`, both showing `HudBlip`s: a world place, a colour,
a size). Map: `Minimap m = minimap_place(right, top, size, land.size, world)`, then `minimap_back`, `minimap_cells(&m, r,
64, my_cell_query, ctx)` (true and a colour for a block that shows something), your own marks at `minimap_corner` or
`minimap_world`, `minimap_blips` and `minimap_frame`. Radar, for a craft that turns every way: a `RadarStyle` (radius,
range, colours, ring segments, stalks, the arrowhead), `radar_begin(&rd, r, centre, craft_pos, &basis, &style)`,
`radar_segment` for lines of the world, `radar_blips` (beyond the range on the rim; a stalk for the height) and
`radar_marker`. `orbit/game/hud_draw.c` (`draw_radar`) is the worked example.

**Homing: turning towards a target.** In 3D (`render3d/math3d.h`): `vec3_turn_towards(now, want, rate, dt, fallback)`
turns a direction a share `min(1, rate dt)` of the way (a chasing ship's heading); `vec3_steer_keep_speed(vel, to_target,
rate, dt)` steers a velocity and keeps its speed (the orbit example's seekers); `vec3_steer_set_speed(vel, to_target, rate,
dt, speed, no_way)` sets one speed (Neon Skimmer's). In 2D (`core/math.h`): `vec2_turn_towards(vel, to, rate * dt)` turns
by at most an angle, keeping the speed (a homing missile). Moving a game's own formula to one of these? Each gives exactly
what its own code gave: pick the one written the same way (`tests/test_parts.c` shows each next to the formula it replaced).

**A sky round a 3D view** (`render3d/sky3d.h`). `Sky3Stars stars = sky3_stars_default(distance)` (or your own count,
colours and glow) and `sky3_draw_stars(r, &view, &stars, strength, time)` first thing in the frame; for speed, the dust:
`Sky3Dust dust = sky3_dust_default(box, streak)` and `sky3_draw_dust(r, &view, &dust, camera_velocity)`. Nothing is stored.
Planets and suns are yours, drawn the same way from the eye (`orbit/game/sky.c`).

**A camera that chases a craft** (`render3d/chase3d.h`). Keep a `Chase3` in the World. At a spawn,
`chase3_place(&cam, craft_q, craft_pos, offset)` with a `Chase3Offset` (`.up`, `.forward` negative for behind, `.right`);
each tick after the craft moved, `chase3_begin_tick(&cam)` then `chase3_follow(&cam, craft_q, craft_pos, offset, rate,
rigid, dt)` (`rigid` for a cockpit). Draw from `chase3_eye_at(&cam, alpha)` and `chase3_basis_at(&cam, alpha)` into a
`View3R` (`view3r_init`). The orbit example's `flight_camera` is one.
