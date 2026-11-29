# Making a game on Neon Kit

A guide for a developer, or an AI coding agent, starting a new game on the engine. [ARCHITECTURE.md](../ARCHITECTURE.md) is the
reference for the layout and the contract; this page is the route through it. Read `CLAUDE.md` first for the working rules.

## 1. What you get, and what you write
**The engine gives you** (in `src/`, never edited for one game's sake):
- a window, a GPU renderer with HDR bloom and a CRT filter, a vector font, neon lines, sprites, a particle pool;
- keyboard and gamepad input with rebinding;
- a sound mixer, a synth for effects, music with a loader thread;
- every screen round the game: title, launch (mode, difficulty, craft), pause, settings, accessibility, controls, achievements and
  stats, high-score tables with name entry, how to play, an attract-mode demo;
- save files, score tables, data-driven achievements, lifetime stats, a tuning file baked into the build;
- world building: land with gravity, hills, water and bridges (`physics/ground.h`), land generated as the game moves
  (`physics/landgen.h`), solid blocks to make objects from (`physics/blocks.h`), rooms of cells (`physics/tilemap.h`);
- a camera for worlds bigger than the screen (`render/camera.h`), pictures made of basic parts (`render/shape.h`), 3D views
  drawn in perspective (`render3d/`), the mouse,
  and a HUD placed by anchors (`ui/hud.h`);
- headless tests, a snapshot tool to look at the running game, size limits and static analysis.

**You write** a game folder: the rules of play, how it is drawn, its lists and its numbers.

**Vectors first.** The engine and its example games ship with vector shapes and simple animation only: no image files. Art is a
game's own business, added while the game is being built: every thing keeps its vector shape as the fallback, and a picture
replaces it once its file exists (recipe below). So a game is playable from its first day and never blocked on art.

**New functionality goes into the engine**, not into one game's folder, whenever another game could use it (section 9). That is
what lets a game move to a newer engine and gain what was added since; [CHANGELOG.md](../CHANGELOG.md) says what each version
changes for a game.

## 2. Pick the example nearest to your game
Four games live in this repository, one of each kind. Each is small, fully commented and tested.

| Folder | Kind | Shows |
|---|---|---|
| `sample/` | **Fixed shooter**: a ship along the bottom, things coming down the screen | pools of shots and enemies, waves, lives, a combo, the whole contract in its smallest form |
| `arena/` | **Side view with gravity, scrolling**: a figure that walks, jumps and shoots through a world generated as he goes | a camera, generated land (hills, plateaus, pools, bridges), objects from blocks (crates, platforms) and shapes (trees), mouse aiming, a HUD placed by anchors, two enemy kinds, pickups; split into `world.c`, `world_enemies.c`, `world_objects.c` |
| `orbit/` | **3D, every way up**: a fighter with yaw, pitch and roll round a ring station | the rolling camera and near-plane clipping (flying through the station's dock), oriented meshes with back-face culling, quaternions, 3D collisions and swept shots, aim3d (leading shots, a target lock), the weapon rack and the mouse wheel, analog triggers, a spreading swarm on a torus, the inventory (cells), speech (the station's radio), HUD anchors, a radar, its own actions and settings, a 3D menu backdrop; split into `flight.c`, `station.c`, `foes.c`, `rocks.c`, `arms.c`, `loot.c`, `scene_draw.c`, `hud_draw.c`, `sky.c` |
| `rooms/` | **Top-down**: hand-made rooms one screen big (CLASSIC), or a generated map of rooms and corridors several screens big (ENDLESS, DAILY) | `physics/tilemap.h`, `physics/mapgen.h`, a camera, enemies that find the way (`physics/flow.h`), the mouse (turn, click to walk, fire), chests as cells the game changes |

## 3. Start the game
1. Copy the nearest example folder and rename it (`cp -r rooms mygame`). It can live in this repository while the engine grows with
   it, or beside it in its own repository.
2. In `mygame/game.cmake` set `NEON_GAME_ID` (a short id: its build folder and test prefix), `NEON_GAME_EXE`, and rename the test in
   `NEON_GAME_TESTS` (and the file `tests/test_<name>.c`). `NEON_GAME_NEEDS_KIT` is the engine version the game was made on.
3. In `mygame/game/game_info.h` set the names. **`GAME_SAVE_ORG` and `GAME_SAVE_APP` must be the game's own**: two games with the
   same names overwrite each other's saves.
4. Build it: `cmake -S . -B build -G Ninja -DNEON_GAMES="sample;mygame"`, then `cmake --build build`. It runs as
   `./build/mygame/<exe>`; its tests are `ctest --test-dir build -R mygame`.

Keep `sample` in `NEON_GAMES`: it is the engine's test bed, so a change that breaks the engine shows at once.

## 4. The files of a game
```
mygame/
  game.cmake              id, executable name, source list, tests
  game/
    game_info.h           names and save folder                         (manifest)
    tuning_list.h         the game's own tuned numbers: name, range, meaning (manifest)
    events.def            the game's own events                         (manifest)
    stats.def             the game's own lifetime stats                 (manifest)
    sounds.def            which sound each of its events plays          (manifest)
    art.def               its images: one line each, all optional       (manifest)
    actions.def           its actions and axes, words and default keys (manifest, optional)
    world.h / world.c     the play session: state and rules             (contract)
    world_draw.c          drawing the field and the HUD
    demo_bot.h / .c       the scripted player of the attract mode       (contract)
    ship.h / ship.c       the "craft" a player chooses between          (contract)
    modes.def             this game's words for the engine's modes: three, and CAMPAIGN if offered (manifest)
    backdrop.h / .c       what moves behind the menus                   (contract)
    howto_pages.c         the words of HOW TO PLAY                      (contract)
  data/tuning.cfg         their values, and any engine default this game changes
  data/achievements.txt   the achievements
  tests/test_<name>.c     its rules, run headless
  assets/                 sprites, backgrounds, music, sfx (optional: everything has a vector fallback)
```
"Contract" files must keep the types and functions the engine calls; `ARCHITECTURE.md` lists them, and the fields marked
`engine:` in each example's `world.h` are the ones the engine reads.

## 5. How a tick works
`world_update(world, input, dt)` is called 60 times a second with a fixed `dt`. It:
1. clears the event queue;
2. moves the player from `input` (`in->move_x`, `in->move_y`, `input_down(in, ACTION_FIRE)`, `input_pressed(in, ACTION_JUMP)`...).
   The actions and their default keys are the engine's (`input/input.h`): arrows or WASD move, **Left Ctrl fires, Space jumps**,
   Left Shift is DASH, E is USE; on a gamepad X fires and A jumps. Players rebind them on the controls screen;
3. moves shots, enemies, pickups; finds hits;
4. **emits events** for what happened (`EVT_SHOT_FIRED`, `EVT_PLAYER_HIT`, the game's own...);
5. changes phase when a wave is cleared or the last life is lost.

It never draws, plays a sound, reads a file or allocates memory. The App hands the events to the listeners: sounds,
achievements, stats, craft unlocks. `world_draw` only reads the world and draws it, interpolating between the last two ticks.

Rules that keep this working:
- **Deterministic:** the same seed and the same inputs must give the same game. All randomness comes from `w->rng`; effects use the
  particle system's own generator. Never use the clock or `rand()` in the rules.
- **No malloc in the loop:** every pool is a fixed array with `active` flags inside the `World`.
- **No number in the code that a designer would tune:** it goes in `tuning_list.h` and `tuning.cfg` and is read as `tune.name`.
  Shapes and colours are design and stay in code.

## 6. Recipes
**The engine's numbers.** Where the engine's menus and screens put things, the difficulty rows and the like are listed in
`src/core/tuning_kit_list.h` with defaults in `src/core/tuning_kit.cfg`. A game needs no line for them. To change one for a game,
write `name = value` in that game's `data/tuning.cfg` (the arena and the rooms game do it for `player_shots`). The engine's
difficulty rows are the five every game has (lives, respawn time, score multiplier, the wave curve's two numbers); a game's
own per-level numbers are rows in its own list, read through a struct of its own (Neon Bulwark's `game/difficulty.h`).

**The engine's words.** Its screens say WAVE and CRAFT unless `game/game_info.h` defines `GAME_WORD_WAVE`, `GAME_WORD_WAVES` and
`GAME_WORD_CRAFT` (the rooms game: ROOM, ROOMS, HERO). The modes' names and their one-line descriptions are `game/modes.def`.

**A bigger game: its own sounds, music and big pictures.** All optional. `game/sfx.def` adds sounds to the synth, each a design
written as data (`GAME_SFX`); `game/music.def` lists the music tracks; `GAME_ART_STREAMED` lines in `game/art.def` are images too
big to keep loaded, which the engine streams in when the game's `GAME_ART_WANTED` hook asks for them. A hook is a function of
the game's own, named by a `#define` in `game/game_info.h`; ARCHITECTURE.md lists them all. Neon Thicket (its own repository)
uses every one.

**A game in its own repository.** Give it the same folders (`game/`, `data/`, `tests/`, `game.cmake`) and a `CMakeLists.txt` of a
few lines that sets `NEON_GAMES` to its own folder and calls `add_subdirectory(<the engine's folder> kit)`: the game then builds
from its own folder (`cmake -S . -B build`), its programs land in `build/kit/<id>/`, and `ctest` runs the engine's tests and
its own. Or build it from the engine: `-DNEON_GAMES=/path/to/the/game`. In `game.cmake`, `NEON_GAME_DIR` is the game's folder;
`NEON_GAME_GENERATED`, `NEON_GAME_ASSET_FOLDERS`, `NEON_GAME_DEFINITIONS` and `NEON_GAME_TOOLS` add its own build steps, asset
folders, definitions and command-line tools; `NEON_GAME_SHADERS` its own GLSL shaders (a recipe in section 6); `NEON_GAME_TEST_SOURCES` lists helper files linked into every one of its tests
(Neon Bulwark's `tests/common.c`: its wave file loaded once, "get to the first boss"). The engine's `tests/test_common.h`
already gives every test `CHECK`, `start_game`, `fake_input`, `run_ticks` and `saw_event`: name a game's helpers something else,
and do not name a game test `systems`, `achievements`, `physics`, `render3d`, `run`, `helpers` or `parts` (the engine's own, run for every game).

**A tuned number.** Add `TF(name, min, max, "what it means")` (or `TI` for a whole number) to `game/tuning_list.h` and
`name = value` to `data/tuning.cfg`. The build stops if one is missing or out of range. Read it as `tune.name`. In a Debug build
F7 re-reads the file while playing. **A list near the 800-line limit** is split into parts: move sections into
`game/tuning_list_<part>.h` files (the same lines, no `#pragma once`) and leave `#include "game/tuning_list_<part>.h"` lines in
`game/tuning_list.h`; the bake and the compiler read them in place (Neon Bulwark has four parts for its 900 numbers).

**An event.** Add `GAME_EVENT(THING_HAPPENED, "thing_happened")` to `game/events.def`; emit it from the rules with the world's
`emit` helper. Its `value` is yours to define: say what it means in the comment.

**A sound for it.** Add `GAME_EVENT_SOUND(THING_HAPPENED, POP, 0.9f)` to `game/sounds.def`. The sounds available are in
`src/audio/sfx.h`, plus the game's own (`game/sfx.def`, above). The engine's ten events have their rows in the engine; a
game that wants another sound for one of them (its own shot) picks it in its `GAME_SOUND_FOR_EVENT` hook.

**Score, extra lives and a combo** (`systems/run.h`). Keep `score`, `lives` and `next_extra_life` as ints in the World
and embed a `RunCombo combo`; `run_combo_reset(&w->combo)` in `world_start`. The engine keeps the rules and returns what
changed; the game emits its own events, so each carries its own snapshot:
```c
if (run_combo_hit(&w->combo, tune.combo_window, tune.combo_max)) emit(w, EVT_COMBO_CHANGED, w->combo.level, x);
const int gained = run_points(points * w->combo.level, difficulty_profile(w->difficulty)->score_multiplier);
if (gained > 0) {
    w->score += gained;
    emit(w, EVT_SCORE_CHANGED, gained, x);
    for (int due = run_lives_due(w->score, &w->next_extra_life, tune.extra_life_every); due > 0; due--)
        if (run_life_won(&w->lives, tune.lives_max)) emit(w, EVT_EXTRA_LIFE, 0, x);   /* one event per life */
}
```
Each tick: `if (run_combo_tick(&w->combo, dt)) emit(... 1 ...)`; a life lost: `if (run_combo_break(&w->combo)) emit(... 1 ...)`.
A game's own twist stays in the game: a longer window from an upgrade is just another `window`; a second multiplier is
rounded the same way, `(int)((float)points * a * b + 0.5f)`; a combo by kill counts uses `run_combo_hit_table`. The
contract's small rules have helpers too: `run_speed_percent` in `world_set_speed`, `run_cheat_switch` in the cheats and
`input_autofire(in, ACTION_FIRE, false)` in `world_apply_autofire` (`true`: pressed every tick, for a gun that fires per press).

**Screen shake** (`render/shake.h`). Embed a `Shake shake` in the World (cleared to zero it is the usual style). A knock:
`shake_add(&w->shake, tune.trauma_hit, 1.0f)` (the last number is the cap). Each tick: `shake_decay(&w->shake,
tune.trauma_decay, dt)`. Drawing: `camera_begin(&w->camera, r, alpha, shake_offset(&w->shake, tune.shake_max,
w->shake_strength, w->time))`, or `renderer_set_offset` for a game with no camera; the HUD is drawn after, unshaken. A 3D
game moves its eye: `shake_offset3(...)` in `render3d/shake3d.h`, with the camera's right and up. Set `shake.wobble =
SHAKE_WOBBLE_LAYERED` for the jittery wobble (give it `((float)tick + alpha) * GAME_TICK_DT` as the time), and
`shake.floor_zero = true` if a negative knock must stop at 0.

**A lifetime stat.** Add `GAME_STAT(THINGS, "things", "THINGS DONE", STAT_ADD, THING_HAPPENED, 1)` to `game/stats.def`. It shows on
the stats page and is saved.

**An achievement.** Add a section to `data/achievements.txt` naming the event, a count and optional filters (the file's header lists
them). No code.

**An enemy kind.** Add it to the game's enemy enum, give it its numbers in the tuning list, move it in the enemies' update, draw it
in `world_draw.c`, and test it by placing one with the game's spawn function (see `arena/tests/test_arena.c`).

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

**A picture made of parts.** Write a table of `ShapePart`s (lines, boxes, fills, rings, triangles) in the shape's own units with its
origin where it stands, and `shape_draw` it anywhere at any size (the arena's crate and tree). A sprite can replace it later.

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
**Pictures in a 3D world.** Put the scene's pictures in ONE atlas image (a grid of cells, one of them pure white) listed in
`game/art.def`. Before drawing the sorted scene, `renderer_set_atlas(r, atlas, white_u, white_v)` (the middle of the white
cell); then a surface is `renderer_textured_triangle` with the cell's texture coordinates, a tree or a post is
`billboard3_draw`, and the neon lines and fills drawn between them share the same draw run. `renderer_set_atlas(r, NULL,
0, 0)` before the HUD. Keep the vector drawing for when `art_get` returns NULL (no file, or GRAPHICS set to VECTOR). Neon
Skimmer's `tools/build_atlas.py` shows one way to build an atlas from generated images (tileable textures by mirroring,
cut-outs with BiRefNet).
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
   `&cam.base` where a `View3` is asked for (the painter's depths and the particles sort correctly; billboards stay
   upright as if un-rolled). Through it, draw the walls of anything the camera flies into with `view3r_line` and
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

**Something that spreads** (`physics/spread.h`): a grid of up to 256 x 256 cells, some blocked, a few taken; `spread_step` with your
Rng and a chance passes it on; `spread_clear_area` cleans it. Neon Skimmer's blight is one.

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

**Collected weapons** (`systems/rack.h`). `rack_init(&rack, count, max_level, fallback)`, mark the slot that never
runs out (`rack.unlimited[0] = true`), set each `capacity`, then `rack_add` from crates, `rack_upgrade`,
`rack_cycle(&rack, +1)` on NEXT, and `rack_spend` on each trigger pull (true: it ran out, the fallback is in hand).

**The mouse wheel.** Put `INPUT_MOUSE_WHEEL_DOWN` (or `_UP`) in an action's mouse column in `game/actions.def`:
each notch presses it for one tick. For a scroll amount, read `Input.wheel`.

**Your own actions and controls** (`game/actions.def`). List what the player can do, in your words, with default keys,
pad buttons and a mouse button: `GAME_ACTION(FIRE, "fire", "FIRE", INPUT_ACTION_CONFIRMS, SDL_SCANCODE_LCTRL,
SDL_SCANCODE_UNKNOWN, INPUT_PAD_RT, SDL_GAMEPAD_BUTTON_WEST, INPUT_MOUSE_LEFT)`; and the axes that pair two actions with a
stick: `GAME_AXIS(MOVE_X, MOVE_LEFT, MOVE_RIGHT, INPUT_STICK_LEFT_X)`. The rules read `input_down(in, ACTION_FIRE)` and
`in->axis[AXIS_MOVE_X]`; the controls screen lists the actions in your order and words; the save file keeps the player's
bindings under each save name (keep it once players have saves). Flag movement actions `INPUT_ACTION_MOVES` (they may
use the arrows and the d-pad, which also move the menus) and one or two main buttons `INPUT_ACTION_CONFIRMS` (they also
confirm in menus). With no list, the game gets the engine's default one (move, FIRE, JUMP, DASH, USE). Neon Skimmer's
list is a full example: flying, climbing, the height hold, turning and aiming, with the mouse on FIRE.

**An analog control** (a throttle, a brake). Bind the action to a trigger (`INPUT_PAD_LT` / `INPUT_PAD_RT` in
`game/actions.def`) and read `input_amount(in, ACTION_THRUST)`: 0..1 as far as the trigger is pulled, 1 for a key or
button. `input_down` still says "held" (past half way), for everything else.

**Your own settings** (`game/settings.def`). One line each, the engine shows them on the settings screen and saves them:
```c
GAME_SETTING(PILOTING,    "piloting",    "PILOTING",    2, 0, "CLASSIC|ASSISTED")   /* words for each value */
GAME_SETTING(MOUSE_SPEED, "mouse_speed", "MOUSE SPEED", 9, 4, "")                   /* "": a bar of 8 steps */
```
Name a function in `game/game_info.h` (`#define GAME_APPLY_SETTINGS my_apply_settings`) taking `(World *w, const int
*values)`: it gets `values[GAME_SETTING_PILOTING]` and the rest after every change and at the start of every game. Put
what they change in the World (the rules stay a function of the World and the input), and leave the demo as it is.

**Marked scores** (0.18). One table for every way of playing, with a note on the runs played with help: name two
functions in `game/game_info.h`. `#define GAME_SCORE_MARK my_score_mark` takes `(const World *w)` when a run enters a
table and returns its mark, a number 0..99 (0: none), stored with the entry (`ScoreEntry.mark`, the fifth number of its
line in scores.cfg; older files read as 0). `#define GAME_SCORE_MARK_WORD my_score_mark_word` takes a mark and returns
the word the high-score table prints, smaller, after the craft's name (or NULL for none). Neon Skimmer marks runs
flown on its ASSISTED and STEADY piloting (`game/options.c`); the mark is the most helpful option flown at any tick of
the run, so switching back to the plain option for the end does not clear it.

**A craft opened by an achievement.** The engine opens a craft when an event earns it (`ship_unlocked_by`, remembered in
the save file). A game that would rather say "the achievement `first_boss` opens this one" names a function in
`game/game_info.h` (`#define GAME_SHIP_ACHIEVEMENT my_ship_achievement`) taking the craft's number and returning the
achievement's id, or NULL for none: the craft is open from the moment that achievement is unlocked, and
`ship_unlocked_by` can simply return false. Neon Bulwark does it (`game/ship.c`), which is also how its players kept
the ships they had earned before the game moved to the engine.

**A campaign** (engine 0.17). Add a fourth line to `game/modes.def`, `GAME_MODE(CAMPAIGN, "CAMPAIGN", "...")`: the
launch screen offers it, it has its own score tables, and `World.mode` is `MODE_CAMPAIGN`. The missions are the game's
(a list such as `game/missions.def`, a briefing drawn by its `world_draw`, the goals judged in its `world_update`).
To remember which missions are won, emit an event when one is (its value can carry the mission's number and score)
and count it with RECORDS: `game/stats.def` lines whose label is `""` (`STAT_BEST` keeps the best), saved in
`stats.cfg` but never shown. Name a function in `game/game_info.h` (`#define GAME_READ_STATS my_read_stats`, taking
`(struct World *w, const struct Stats *stats)`): the engine calls it after `world_start` in every played game, and it
copies the records into the World. A cheated run emits nothing that counts, so a cheat opens nothing. Neon Skimmer's
`game/campaign.c` is the worked example.

**Measure the game** (`core/bench.h`). `NEON_BENCH=1 ./<exe>` (best with a Release build) runs a list of scenes
fullscreen with vsync off and logs what a frame costs in each: frame time with percentiles, update, draw, submit, peak
vertices and draw runs. With no list of its own a game gets its title, its demo and the demo with each picture option.
For its own heaviest moments, name two functions in `game/game_info.h`: `GAME_BENCH_SCENES` returns a table of
`BenchScene` (a name; the title, or a mode, a difficulty and a wave to skip to; glow off, CRT, vectors, 1080p), and
`GAME_BENCH_FRAME(world, scene, seconds)` is called every frame to keep a scene heavy (Neon Bulwark holds its bosses in
their last phase and fills the particle pool: `game/dev.c`). `NEON_BENCH_SECONDS=2` shortens it;
`NEON_BENCH_WINDOW=1` keeps it in a window. Like a snapshot run it reads no input and saves nothing.

**Mouse-look** (a game seen from behind its player, a flight or shooting game). `#define GAME_MOUSE_LOOK 1` in
`game/game_info.h`: while the game is played the engine captures the pointer, and `in->mouse_dx` / `in->mouse_dy` say how far
the mouse moved since the last tick (window pixels). Turn the view by `mouse_dx` times a sensitivity from the tuning file,
and the aim by `mouse_dy`; for a pad (and the keyboard), list LOOK axes on the right stick in `game/actions.def` and add
`in->axis[AXIS_LOOK_X]` times a rate and dt (`in->look_x` / `look_y` are the raw right stick). Keep the view's
direction in the World, so the rules and the tests see it. Neon Skimmer does it.

**Mouse-look between ticks.** The rules turn the view once a tick, so a view drawn by blending the last two ticks lags
the mouse by up to a tick and turns unevenly when a frame gets no tick or two (a first-person view shows it most). The
optional hook `GAME_FRAME_INPUT(world, input)` (`game/game_info.h`) is called every drawn frame of play, before
`world_draw`, with the App's `Input`: `input->mouse_dx_pending` / `mouse_dy_pending` are the motion since the last tick,
not yet used by a tick. Keep them in drawing-only fields of the World and draw the view at the LAST tick's direction
plus that motion times the sensitivity (not blended); the tick then turns by the same amount, so nothing jumps. The
rules and the shots still use the tick's direction: the screen is at most one tick of mouse motion ahead. Neon FPV
does it (`fpv_frame_input`, `world_yaw`).

**The mouse.** `in->mouse_x / mouse_y` are in game units; `camera_to_world` gives the place in the world; `in->mouse_down[INPUT_MOUSE_LEFT]`,
`mouse_pressed`, `mouse_moved`. Check `mouse_seen` first: before the mouse has been used its place means nothing. A point-and-click
game walks its character to where a click landed; the arena aims its gun at the cursor.

**The HUD somewhere else.** `hud_text(r, anchor, margin_x, margin_y, line, text, size, colour)` with one of nine anchors. Keep the
anchors as whole numbers in the tuning file (`hud_score_anchor = 6`) and the HUD moves without a change to the code.

**More of the world on screen.** `camera.zoom` below 1 shows more (the arena's `camera_zoom` in its tuning file).

**A top-down world bigger than the screen.** `map_generate` fills a `Tilemap` with rooms and corridors from a seed and gives
back the rooms; put the hero in `rooms[0]` and things in the others. Follow the hero with a `Camera` clamped to the map and draw
with `tilemap_draw_view` (`rooms/game/world.c`, ENDLESS mode). Mark things in cells with your own characters ('C' a chest) and
change them with `tilemap_set` when the game alters the world.

**Enemies that come round the walls; click to walk.** Keep a `FlowField` in the World; `flow_build` it for the hero's place when he
changes cell, and move each enemy along `flow_direction`. The same for point-and-click: on a click, `flow_build` a second field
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

**A text file of your own** (`systems/lineparse.h`: levels, waves, rooms). `lineparse_init(&lp, error, sizeof error)`;
`while (!lp.failed && lineparse_next_line(&lp, &at, line, sizeof line, &too_long))`, then cut the line with
`lineparse_word` and lists with `lineparse_item`, read numbers with `lineparse_whole` / `lineparse_decimal` and words
with `lineparse_key`, and report with `return lineparse_fail(&lp, "...", ...)`: the error reads "line 12: ...". The
grammar is yours.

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

**Small shared helpers: use them instead of writing your own.** Each is one include; all are pure functions or plain data,
with nothing to set up or free.
- *A repeatable "random" number for looks-only things* (where a star sits, a firefly's speed): `hash_01(i, channel)`, 0..1
  (`core/hash.h`; `parallax_hash01` is the same). A game that already places things with another hash keeps it: Neon
  Bulwark's is `hash_mix_u32` / `hash_mix01`, Neon Skimmer's grid hash `hash_lattice01(seed, salt, i, j)`.
- *Smooth noise on a grid that wraps* (a height map, where forests grow): `noise_wrap_fractal(seed, octaves, base_period,
  roughness, size, i, j)` for land, `noise_wrap(seed, salt, period, size, i, j)` for one layer (`core/noise.h`; `size` a
  power of two).
- *Easing:* `smoothstepf(t)` (an S-curve, 0..1 in, 0..1 out: clamp first), `approachf(from, to, step)`, and
  `x += (target - x) * ease_share(rate, dt)` for something that follows and catches up (`core/math.h`).
- *A world that wraps round* (`physics/wrap.h`): `wrap_floor` to put a place back inside, `wrap_once` for a mover and its
  last place, `wrap_delta_round` for the short way from a to b, `wrap_near_round_xz` for the copy of a thing nearest the
  camera (draw and aim at that one), `wrap_int_pow2` / `wrap_int_delta_pow2` for grid cells. A game moving its own copies
  in picks the function with ITS formula (the header lists them), so its numbers stay the same.
- *Circles of straight pieces* (`render/neon.h`): `neon_ring` (and `neon_ring_plain`, not brightened), `neon_ngon` (a
  hexagon, a turning star), `neon_arc` (a timer ring that drains from the top), `neon_dome` (a half or whole blast).
  `color_lerp(a, b, t)` blends two colours (`render/color.h`).
- *The large HUD:* draw HUD text at `hud_size(r, size, tune.hud_large_scale)`; a piece that should grow away from an edge
  goes to `hud_grow(v, edge, hud_size_scale(r, tune.hud_large_scale))` (`ui/hud.h`).
- *A bar for a share* (health, fuel, a boss): a `HudBarStyle` (fill, optional box under it, optional frame, an optional low
  colour that blinks, steady with REDUCE FLASHING) and `hud_bar(r, at, width, height, share, time, &style)` (`ui/hud.h`;
  the orbit example's shield and boost).
- *Slots of specials the player cycles through and uses:* `inventory_setup(&inv, 3, true)` (three slots, the first caught
  in hand), `inventory_cycle(&inv, +1 or -1)`, `inventory_selected_item`, `inventory_remove_selected`, and
  `inventory_set_capacity` for an upgrade (`ui/inventory.h`). Without `keep_in_hand` the hand is empty (-1) until chosen.

**The menus' backdrop of drifting lights.** `render/backdrop_lights.h` draws rising motes, blinking fireflies and falling
spores, all from the clock. A game's `backdrop_draw` fills a `BackdropLights` style (start from
`backdrop_lights_defaults()`, set its counts, colours and numbers, from `tune.*` to keep them tunable) and calls
`backdrop_lights_draw`: `sample/game/backdrop.c` is the whole of it. A game with a light of its own calls
`backdrop_lights_motes`, `_spores` and `_fireflies` and draws its own between them, at `backdrop_lights_time(tick, alpha)`.

**Words on screen.** The vector font has only `A-Z 0-9 - + . : ! < > / %` and space. Each example's tests check its texts.

## 7. Test it, and look at it
- **Rules:** write tests like the examples': start a world, fill an `Input` by hand, call `world_update`, check the state and the
  events. Tests may set a `tune` value and must put it back with `tuning_reset(&tune)`.
- **A whole game:** let the demo bot play for ninety seconds of game time in a test, with the achievements and stats listening, and
  check that two worlds given the same inputs end the same (the "bot session" test in each example).
- **By eye, without touching the keyboard:** a Debug build opens straight into a scene and saves frames:
  `cd build/mygame && NEON_SCENE=bot NEON_SNAP=/tmp/shot NEON_SNAP_AT=2,10,30 ./<exe>` writes `/tmp/shot_<seconds>.raw` and quits
  (`core/snap.h` says how to turn them into PNGs). Scenes: `play`, `bot`, `launch`, `achievements`, `howto`, `scores`;
  `NEON_WAVE=5` jumps to a wave. A snapshot run reads no keyboard or gamepad and writes no player files.
  `NEON_SNAP_REC=start,seconds` records every frame instead (30 a second of game time, into one `.raw` file), and
  `NEON_VECTORS=1`, `NEON_CRT=1`, `NEON_COLOUR_AID=1` show the scene with that picture option whatever the saved settings
  say. A game adds scenes of its own with the `GAME_DEV_SCENE` hook (Neon Bulwark: `NEON_CAPTURE=helix` and nine more,
  the scenes of its README, in `game/dev.c`). A Release build configured with `-DNEON_MEDIA=ON` keeps the scenes and
  the recorder too (faster, no sanitizers; never for a build that is handed out). For the README's pictures and clips,
  list the shots in a file and let `tools/capture_media.py` make them all (section 12).
- **Developer keys** in a Debug build: F1 lists them (speed, clear the wave, skip a wave, immortal, reload the tuning file).

**Testing what your drawing code draws.**
1. In the test, make a `static Renderer r;` and a `static Vertex buffer[N];`, then call
   `renderer_begin_collect(&r, buffer, SDL_arraysize(buffer));`. There is nothing to shut down.
2. If the code draws pictures, pass `renderer_test_texture(index, w, h)`; different indices are different textures.
   Never give one to a real renderer.
3. Call the drawing function, then check: `renderer_stats(&r)` for vertices, runs and dropped (dropped must be 0, or
   `N` is too small); `renderer_collected(&r, &count)` for the vertices themselves; `renderer_vertex_bounds` for where
   on the screen; `renderer_run_vertices` and `renderer_run_uses(&r, run, &tex)` for which picture, with `NULL` for
   flat shapes.
4. To test several things, call `renderer_begin_collect` again, or `renderer_begin_frame(&r)`, which empties the
   batch. The engine's own example is `tests/test_render3d.c`.

## 8. Done means
1. `cmake --build build` prints no warning (GCC; Clang too for anything non-trivial).
2. `ctest --test-dir build --output-on-failure` passes, for every game in `NEON_GAMES`.
3. `cmake --build build --target tidy` prints no warning.
   For a change to the engine itself: `tools/check_games.sh <build> <before>` passes, with `<before>` a run on the old code
   (every game on the engine builds, passes its tests and plays the same replay fingerprints).
4. The game ran under the sanitizers (a Debug build has them on) with the bot playing, and the frames were looked at.
5. No `.c` file over 800 lines, no function over 80 (the `sizes` test).
6. Every file starts with a comment saying its job; comments explain ownership and lifetimes for a reader learning C.
7. The documents are up to date: this guide, `ARCHITECTURE.md` and `CHANGELOG.md` when the engine gains something, `TECH_DEBT.md`
   for a shortcut, `HANDOVER.md` for where the work stands; at a milestone, `README.md` with fresh pictures of the games and what
   is new.

## 9. When the engine needs something new
Functionality another game could use belongs in `src/`, not in one game's folder. Keep it free of any game's words; make it a pure
function of its arguments where it can be (the game passes its own numbers); give it a test in `tests/` that needs no game; add it
to `ARCHITECTURE.md` and to the recipes above.

**Do not break the games built on it.** Add beside what exists and make the new thing optional. If a change must alter what a game
supplies or what the engine calls: raise `VERSION` in `CMakeLists.txt`, write a "Must" entry in [CHANGELOG.md](../CHANGELOG.md)
saying exactly what a game has to change, and change the example games in the same commit.

## 10. Moving a game to a newer engine
1. Read [CHANGELOG.md](../CHANGELOG.md) from the game's `NEON_GAME_NEEDS_KIT` up to the engine's version, and do each "Must".
2. Build; run the game's tests; let the bot play a snapshot run and look at the frames.
3. Set `NEON_GAME_NEEDS_KIT` to the new version. The "May" entries are what the game can now use.

## 11. Releasing a game for Linux
A release is a tarball the player unpacks and runs, `<name>-<version>-linux-x86_64.tar.gz`: a launcher script, the
program with its files in `game/`, SDL 3 in `lib/`, the licences and a README. It runs on any x86_64 distribution with
glibc 2.35 or newer (Ubuntu 22.04, Debian 12, Fedora 36 and newer) and a Vulkan driver; when it cannot, it says why and
what to try (`core/startup.h`, `tools/release/launcher.sh`).

1. **`ABOUT.md`** beside `game.cmake`: a paragraph saying what the game is, then its controls (`orbit/ABOUT.md` is an
   example). The release's README starts with it and goes on with how to run the game and what each distribution
   needs to install (`tools/release/README.md`); the same text is the GitHub Release's notes.
   **In `game.cmake`** (both optional): `set(NEON_GAME_VERSION 1.0.0)` if the game's version is not its top-level
   `project(... VERSION ...)`, and `set(NEON_GAME_RELEASE_FILES LICENSE THIRD-PARTY-NOTICES.md assets/LICENSE assets/licenses)`
   for the files and folders of the game's own that travel with it. Each keeps its path from the game's folder
   (`assets/LICENSE` lands at `assets/LICENSE` in the release, beside the top `LICENSE`, not over it); a path outside
   the game's folder, or one that would replace the release's own `README.md`, `VERSION`, `game/`, `lib/`, `licenses/`
   or launcher, stops the configure. Every file the game loads must be in `data/` or an `assets/` folder the build
   copies (`NEON_GAME_ASSET_FOLDERS`): the release has what the build folder has beside the program, nothing more.
2. **Try it here:** `tools/release/package.sh <game folder>` (from this folder; `--out` says where) builds, tests and
   packs it, then `tools/release/smoke.sh <tarball>` unpacks it in a fresh folder and runs `--check`. Made here, it needs
   this computer's glibc; the GitHub build is the one to hand out.
3. **On GitHub:** a game in its own repository adds `.github/workflows/release.yml`, with the engine's public repository
   for `<owner>/<repo>`:
   ```yaml
   name: release
   on:
     push:
       tags: ["v*"]
     workflow_dispatch:
   jobs:
     linux:
       uses: <owner>/<repo>/.github/workflows/linux-release.yml@main
       permissions:
         contents: write
       with:
         game: "."
         kit-repository: <owner>/<repo>
         publish: ${{ startsWith(github.ref, 'refs/tags/') }}
   ```
   "Run workflow" on the Actions page builds and tries it (the tarball is in the run's Artifacts); pushing a tag
   `v1.0.0` also publishes it with that tag's Release. A tag with a suffix (`v1.0.0-alpha`) makes a pre-release. The engine is its newest `main` (`kit-ref` names another), and
   the game's `NEON_GAME_NEEDS_KIT` stops the build on an older one.
4. **What the player can run:** `./<name>` plays, `./<name> --check` tests the computer (exit code 0: it runs),
   `./<name> --version` prints the game's and the engine's versions. Each run's log is
   `~/.local/state/<name>/last-run.log`.

## 12. The README and its media
Every game's README follows [README_STANDARD.md](README_STANDARD.md): the same sections in the same order, one hero
clip on top, stills in tables with their captions, and every picture made by one tool from a list of shots.

1. **ABOUT.md first** (section 11): its first paragraph is the README's pitch and its controls paragraph opens the
   README's Controls section, word for word. Change ABOUT.md, then copy.
2. **List the shots** in `docs/media/shots.cfg`:
   ```
   game = mygame                       # the files are docs/media/mygame-<shot>.*
   save = myorg/my-game                # GAME_SAVE_ORG/GAME_SAVE_APP (for profile and save: lines)
   profile = profile                   # optional: docs/media/profile/ holds a made-up save.cfg, scores.cfg...
   clip  gameplay  4  8  NEON_SCENE=bot NEON_NO_DEMO_LABEL=1
   still title     3
   still launch    2     NEON_SCENE=launch
   still how-to-play 2   NEON_SCENE=howto
   still achievements 2  NEON_SCENE=achievements
   still high-scores 2   NEON_SCENE=scores
   pair  sprites-vs-vectors 3 6  NEON_SCENE=bot NEON_NO_DEMO_LABEL=1 | NEON_VECTORS=1
   ```
   Times are seconds of game time; tokens are the run's `NEON_` variables (the engine's and the game's own, from its
   `GAME_DEV_SCENE` hook), `save:key=value` lines for the throwaway profile, `crop:`, `still:` and `part` (the
   format is at the top of `tools/capture_media.py`). The game's build then has a test, `<id>.shots`, that reads the file.
3. **Make them:** configure a media build and run the tool (its windows open on the desktop for a few seconds):
   ```sh
   cmake -S . -B build-media -G Ninja -DCMAKE_BUILD_TYPE=Release -DNEON_MEDIA=ON && cmake --build build-media
   tools/capture_media.py docs/media/shots.cfg build-media/kit/<id>/<exe>        # --only gameplay,title for some
   ```
   (From a game's own repository the tool is `../neon-kit/tools/capture_media.py`.) Stills are 1280-wide JPEGs, clips
   800-wide animated WebPs at 30 frames a second; each file is checked after it is written. Look at every still, and
   at a clip's frames with ffmpeg rather than ImageMagick.
4. **Write the README** in the standard's order, with the layouts it shows; refresh the pictures, the clip and
   "What's new" at every milestone.
