# 2D recipes: worlds, shots and pictures

Part of the guide to making a game on Neon Kit: [the contents](../MAKING_A_GAME.md). For a **2D** game; [the 2D cookbook](cookbook-2d.md) is the short
route with code to copy. Side views, top-down rooms, a fixed shooter's field, and the pictures drawn in them.

**Screen shake** (`render/shake.h`). Embed a `Shake shake` in the World (cleared to zero it is the usual style). A knock:
`shake_add(&w->shake, tune.trauma_hit, 1.0f)` (the last number is the cap). Each tick: `shake_decay(&w->shake,
tune.trauma_decay, dt)`. Drawing: `camera_begin(&w->camera, r, alpha, shake_offset(&w->shake, tune.shake_max,
w->shake_strength, w->time))`, or `renderer_set_offset` for a game with no camera; the HUD is drawn after, unshaken. A 3D
game moves its eye: `shake_offset3(...)` in `render3d/shake3d.h`, with the camera's right and up. Set `shake.wobble =
SHAKE_WOBBLE_LAYERED` for the jittery wobble (give it `((float)tick + alpha) * GAME_TICK_DT` as the time), and
`shake.floor_zero = true` if a negative knock must stop at 0.

**Land with gravity.** Embed a `Ground` and give each thing a `Body`; build the land with `ground_flat` and `ground_raise`; call
`body_step` every tick with the game's `BodyMove` numbers. Set `body.vel.x` to walk and `body.vel.y` negative to jump
(`arena/game/world.c`).

**Hills, water, bridges by hand.** `ground_raise(g, x0, x1, height, ramp)` makes a hill (wide ramp) or a plateau (narrow ramp);
`ground_water(g, x0, x1, depth)` digs a pool; `ground_bridge(g, x0, x1)` lays a deck over it. After `body_step`, `body.in_water`
says a body fell in: the game decides what that costs (`arena/game/world.c`: a life, and back to the last safe place).

**A world longer than the screen.** Put a `Camera` in the World; each tick `camera_follow` it towards the player and keep it in
the world; draw the world between `camera_begin` and `camera_end` and the HUD after. Things that used the screen's edges (where
enemies arrive, when a shot is gone) use `camera_view` instead.

**Land generated as the game moves.** Fill a `LandRules` from the tuning file (heights, widths, how often each feature comes, a
seed); `ground_init` then `land_fill` at the start; `land_follow(ground, rules, camera.pos.x)` every tick. What is in a chunk
depends only on the seed and the chunk's number, so anything else the game puts in a chunk should be worked out the same way
(`arena/game/world_objects.c`).

**An object made of blocks.** Put a `Blocks` in the World. `blocks_add(blocks, pos, half_size, kind, tag)` places a solid box; call
`blocks_collide` after `body_step` for everything that should be stopped by them; `blocks_on_path` for shots; `blocks_remove` when
the game takes one away. Draw each block by its `kind`.

**Changes to a generated world that last.** A chunk made again from the seed comes back as the seed made it; what the
player did to it (a crate broken, a cell dug, a block built) goes in a `WorldChanges` (`systems/worldchanges.h`) in the
World: `worldchanges_init(&w->changes, policy)` in `world_start`, `worldchanges_set(&w->changes, chunk, index, state)`
when the thing changes, and `worldchanges_get` (or `worldchanges_of_chunk` for all of a chunk's at once) while the chunk
is made, to put it back as it was left. The chunk is the game's number for the piece of world, the index the thing's
number inside it (made the same way every time), the state the game's own. It holds `WORLDCHANGES_MAX` (4096) changes;
the policy says what goes when it is full: `WORLDCHANGES_FORGET_FARTHEST` (from the change being made: what the player
left far behind; the arena's crates), `_OLDEST`, or `_NOTHING` (the new change is refused: `worldchanges_set` returns
false). `forgotten` counts what was lost. The record is about 96 KB: keep the World in static memory or the heap.

**A picture made of parts.** Write a table of `ShapePart`s (lines, boxes, fills, rings, triangles) in the shape's own units with its
origin where it stands, and `shape_draw` it anywhere at any size (the arena's crate and tree). A sprite can replace it later.

**Depth behind a side-view world (parallax).** Include `render/parallax.h`. Before `camera_begin`, in screen
coordinates: draw the sky (`renderer_rect_gradient`), then a few `ParallaxRidge` layers, the farthest first:
`parallax_ridge_draw(r, &ridge, camera_x)` with `camera_x` the camera's place between ticks
(`lerpf(camera.prev_pos.x, camera.pos.x, alpha)`). Give each layer its own `seed`, a small `factor` for a far one
(0.05) and a bigger one for a near one (0.3), a paler `fill` the farther it is, `jagged` near 1 for peaks and near 0
for hills, and `bottom` = the screen's height. For looks-only things IN the world (trees, grass, rocks) store
nothing: cut the world into slots, turn each slot's number into repeatable numbers with `parallax_hash01(slot, k)`
(is there one here, where in the slot, how big, which kind) and draw those in view; ask the land where they stand
(`ground_y_at`, `ground_kind_at`). Fill a shape dark and outline it bright, so near things hide far ones; use
`renderer_line` for the outlines of scenery (the bloom makes the glow) and keep `neon_line` for what matters. The
arena's `game/scenery.c` is the worked example, and `game/ship.c` shows a figure with two-bone limbs (`limb_joint`).

**How much fits.** A frame's batch holds 65536 vertices (a line is 6, a triangle 3, a glow 72); what does not fit is
not drawn, and that is the nearest part of a far-to-near scene. `renderer_stats(r).dropped` after drawing says how many
vertices were lost: keep it at 0 (log it in a Debug build) by drawing fewer tiles or outlining fewer edges.

**Something that spreads** (`physics/spread.h`): a grid of up to 256 x 256 cells, some blocked, a few taken; `spread_step` with your
Rng and a chance passes it on; `spread_clear_area` cleans it. Neon Skimmer's blight is one.

**More of the world on screen.** `camera.zoom` below 1 shows more (the arena's `camera_zoom` in its tuning file).

**A top-down world bigger than the screen.** `map_generate` fills a `Tilemap` with rooms and corridors from a seed and gives
back the rooms; put the hero in `rooms[0]` and things in the others. Follow the hero with a `Camera` clamped to the map and draw
with `tilemap_draw_view` (`rooms/game/world.c`, ENDLESS mode). Mark things in cells with your own characters ('C' a chest) and
change them with `tilemap_set` when the game alters the world.

**Enemies that come round the walls; click to walk.** Keep a `FlowField` in the World; `flow_build` it for the hero's place when he
changes cell, and move each enemy along `flow_direction_body` (its half-size given: it lines a square body up with a corridor
before going in, so a maze of corridors one cell wide never catches it on a corner; `flow_direction` is the same for a point).
Send an enemy straight at the hero only when `tilemap_box_path_blocked` says its whole body has room. The same for point-and-click: on a click, `flow_build` a second field
for the clicked spot (`camera_to_world` of the mouse) and walk the hero along it (`rooms/game/world.c`: `use_mouse`, `goal_push`).

**Point and click: look, pick up, use, talk.** The parts are small and the game joins them (`rooms/game/world.c`, ENDLESS mode):
- *What is under the pointer:* `camera_to_world` of the mouse, then the map cell there (`tilemap_cell_at`, `tilemap_get`) or, for
  things placed freely, a `Blocks` list that nothing collides with (`blocks_at`). Show its name with `label_draw`.
- *Walk there on a click:* a `FlowField` to the clicked spot (above).
- *Pick up and carry:* an `Inventory` in the World, with the game's own enum of items; an `InventoryBar` says where its slots sit.
  Check `inventory_slot_at` for the mouse BEFORE treating a click as a place to walk to.
- *Use:* when the character reaches the thing, look in the inventory (`inventory_remove` returns whether he had it) and change
  the world (`tilemap_set`, `blocks_remove`).
- *Talk:* a `Speech` in the World; `speech_say` when something happens, `speech_update` every tick, `speech_draw` after
  `camera_end` at `camera_to_screen` of the character. Only the vector font's characters.

**A room with walls.** Write the room as rows of text (`#` wall, `.` floor, letters for your own marks), build it with
`tilemap_from_text`, move things with `tilemap_move`, stop shots with `tilemap_path_blocked` (`rooms/game/world.c`).

**Did a fast shot hit something?** `segment_point_distance(shot.prev_pos, shot.pos, thing.pos) <= radius` (`core/math.h`).

**Shots in 2D** (`physics/shots2d.h`). Keep a `Shots2D` (one per side: the player's, the enemies') in the World;
`shots2d_clear` at the start, `shots2d_spawn(&pool, pos, vel)` to fire (NULL when full: the shot does not happen; set
`kind`, `user` and `flags`, which are yours, on the slot it returns), `shots2d_update(&pool, dt, area, margin)` each tick.
Draw with `shots2d_draw(&pool, r, alpha, &look, SHOT2D_STREAK)` (or `SHOT2D_HOT` for enemy shots that must stand out,
and `SHOT2D_ARROW` when `r->style.colour_aid` is on), or one shot at a time with `shot2d_draw_streak / _hot / _arrow`
when kinds look different.

**Where will it come down?** (`physics/aim2d.h`) `aim2_x_at_y(pos, vel, y)` is where a straight flight crosses height y
(a mark on the ground under a falling bomb); `aim2_arrival(pos, vel, y, min_vy, slack, &t, &x)` also says when, and
refuses what is not coming down (a bot's look at the shots on their way).

**Cover that is chipped away** (`physics/cellwall.h`). Write each wall as rows of text (`#` a cell); `cellwall_begin(&cw,
y, rows, cell_size, gap, hp)`, then `cellwall_add(&cw, centre_x, shape)` for each wall; set `cw.flash_time` and, for walls
that grow back, `cw.regen_time`. Shots: `cellwall_hit_box(&cw, centre, size, damage, from_below)`; something passing
through: `cellwall_erase_box`; a blast: `cellwall_erase_circle`; a laser stops at `cellwall_top_at`. Call
`cellwall_update` each tick, turn `cw.broken[0 .. broken_count)` into debris and set `broken_count` to 0. Draw the cells
yourself (`cellwall_cell`, `cellwall_alive_at` to put a rim only where a neighbour is gone). Sliding walls:
`cellwall_shift(&cw, change)`.

**A sky of stars streaming past** (`render/starfield.h`). `starfield_style_default(&style, vec2(GAME_WIDTH,
GAME_HEIGHT))`, change the layers or colours you want, and keep a `StarfieldView` (travel, sway, speed, time, tint) from
your own state. Draw `starfield_draw_stars`, `starfield_draw_shooting_stars`, `starfield_draw_comets` and
`starfield_draw_dust` with `art_dot(art)`, putting your planets or nebulas between them. Speed above
`style.streak_from` stretches the stars: a warp.

**A video loop** (`render/atlas_clip.h`). Pack the clip's frames into one image (a grid, frame 0 top-left) listed as a
`GAME_ART_STREAMED` line, with a text file beside it: `cols rows frames fps frame_w frame_h`. Read it once with
`atlas_clip_load(&clip, "assets/video/<name>.txt")` and draw with `atlas_clip_draw(r, art_get(art, ART_<NAME>), &clip,
seconds, loop, centre, w, h, tint)` (multiply `tint.a` by `art_fade_in` first, so it fades in when it streams in).

**A picture for something (a sprite).**
1. Add `GAME_ART(WALKER, "assets/sprites/walker.png")` to `game/art.def`: the id is `ART_WALKER`.
2. Where the thing is drawn: `const Texture *tex = art_get(art, ART_WALKER);` If `tex` is not NULL draw it with
   `renderer_sprite(r, tex, pos, w, h, angle, tint)`; otherwise draw the vector shape, as before. Keep the vector shape: it is what
   shows when the file is missing or the player sets GRAPHICS to VECTOR.
3. Put the PNG at `mygame/assets/sprites/walker.png` and rebuild (the build copies the game's `assets/` folders beside the
   executable). At start-up the log says how many of the listed images were found.

The image should be drawn on pure black: `tools/process_sprite.py IN.png OUT.png --size 256` turns "neon on black" into a sprite
whose transparency is its brightness, trimmed and resized. Record how each image was made (tool, model, prompt, seed) in the game's
own documents. `arena/game/world_draw.c` shows all of this for its enemies and pickups.

**An animated sprite.** Make ONE image with the frames side by side, all the same size. Pick the frame with
`art_strip_frame(time, frames, fps, loop)` and draw it with `art_strip_draw` (the arena's flyer).
