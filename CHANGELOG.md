# Changelog: what each engine version changes for a game

For a game built on Neon Kit. The engine's version is `VERSION` in `CMakeLists.txt`; a game notes the version it was last
built with as `NEON_GAME_NEEDS_KIT` in its `game.cmake` (documentation: a newer one than the engine's is a warning).

**The rule (decided 2026-11-30):** the contract may change, and no compatibility shim is kept. When a version changes what a
game supplies or calls, the entry below says exactly what to change ("Must"), the examples, the three starters and the
canary game (Neon Bulwark) are changed in the same branch, and TECH_DEBT.md's migration notes say what an older game does.
Other games catch up when they are next worked on.

Newest first. "Must" = the game does not build or behaves differently until it is done. "May" = new and optional.
A branch writes its entry under `## Unreleased`; the merge to `main` gives it its number and date and raises `VERSION`
(PLAN.md, "Who gives out a version number").

## 0.34 (2026-11-30): water: a sea with waves, surf and shallows in the lit pass

**May: water in the lit pass** (`render3d/depth3d_water.h`). A `Depth3Water` (a plain value: a sea `level`, up to
eight Gerstner `Depth3Wave`s, the look) is drawn by `depth3_water_draw(d, &w, time)` between `depth3_begin` and
`depth3_end`, after `depth3_water_init(d)` once: nested rings of the ground's grid round the eye, the waves made in the
vertex shader, culled block by block, blended last in the main pass (no shadow cast; the sun's received). The look: deep
to shallow colour by the depth over a shore (`w.shore`, a `Depth3Terrain`), foam on crests and along the shore, a
fresnel mix of the sky and the sun's glint, the many lights, fog, the ground seen through the shallows; ripples
(`depth3_water_ripple`) for splashes and wakes. The rules read the same surface: `depth3_water_height_at` and
`depth3_water_normal_at` (a floating ship, a buoy), `depth3_water_height_seen` for drawing far things on the waves as
drawn. `depth3_water_sea(&w, storm, wind)` fills a natural sea from a calm-to-storm amount. Every GPU object goes
through the ledger ("water.*" tags); nothing is allocated per frame. halls: `NEON_HALLS_WATER_DEMO=1` (or
`NEON_HALLS_DEPTH_DEMO=water`) draws a beach, a sea, a boat, buoys and crates. Tests: `<id>.water3d`.

## 0.33 (2026-11-30): four times the mesh copies, a reach with a look, a World of any size

**May: four times the mesh copies, and a reach with a look.** `DEPTH3_MAX_INSTANCES` is 32768 a frame (was 8192: a
4 km city's buildings, lit windows, lamps and ground tiles together went past it); the instance buffers grow with it
(about 7.9 MB on the GPU for the three passes' regions, allocated once). `depth3_mesh_draw_reach_look` takes a
`Depth3Reach` and a `Depth3InstanceLook` together (a glowing lamp head left out past a distance); `depth3_mesh_draw`,
`_reach` and `_look` are it with NULLs. Tests: `<id>.lights3d` (the call with both, in a collecting pass).

**Fix: a World of any size.** `main` keeps the App (and so the game's World) in static storage, not on the stack: a
World past about 8 MB (Neon World's 4 km city with its citizens) overflowed the stack at start.

## 0.32 (2026-11-30): a frame-rate cap and a performance overlay, the GPU memory ledger, culling, many lights; the gate is the starters and one canary

**The gate is the starters and one canary; no compatibility shims** (decided 2026-11-30). `tools/check_games.sh` now
builds and tests the engine's examples, the three starters as they are AND as games generated from them by
`tools/new_game.py`, and the canary Neon Bulwark (`../8bitGame`, with its replay fingerprints); the other games on the
engine are samples, outside the gate (Neon Thicket, Neon Skimmer and Neon FPV are archived). It builds and tests with
`NEON_CHECK_JOBS` threads (12 unless set). `NEON_GAME_NEEDS_KIT` is documentation: a newer one than the engine's is a
warning, no longer a stop. TECH_DEBT's port log is now the migration notes (what an older game does), not a merge rule.

**Progress may reset in 0.32:** a save written before engine 0.28 keeps its craft under the old keys
`ship_fast_unlocked` / `ship_heavy_unlocked`, which are no longer read (`systems/save.c`): those craft must be earned
again. Nothing else in a save changes.

**May: a frame-rate cap the player chooses, vsync on or off, and no frames for a window nobody sees.** The settings screen
gains FRAME RATE (DISPLAY, 30, 60, 75, 90, 120, 144, 165, 240 or UNLIMITED; 60 for a new player), VSYNC and PERFORMANCE,
saved as `frame_cap`, `vsync` and `show_perf` in `save.cfg` (`systems/save.h`). `core/pacing.h` keeps the cap: a
pure plan picks the swapchain's present mode (VSYNC when the cap is at the refresh, MAILBOX plus a timer under it,
IMMEDIATE plus the timer with vsync off), a deadline schedule that does not drift, and a sleep that ends in a short spin
(twice the OS sleep's measured lateness) so frames start on time; a frame within 4 % of its nominal length is handed to
the fixed tick as exactly that, so a 60 cap runs one tick a frame and a 30 cap two. A minimised or covered window draws
nothing and wakes `tune.pace_hidden_fps` (10) times a second; an unfocused one is capped at `tune.pace_unfocused_fps`
(30; 0 = no lower cap). A benchmark, a snapshot run and a `--check` are never paced, so their numbers and pictures are
unchanged. The settings screen's rows are a little shorter to fit three more. Tests: `<id>.helpers` (the plan, the
schedule, the spin, the snap to whole ticks, the settings through the save text).

**May: the performance overlay** (`ui/perf_overlay.h`). F12 in every build (F12 can no longer be bound), SETTINGS:
PERFORMANCE, or `NEON_PERF=1`: fps, average, p99 and worst frame over the last second, the CPU's own ms, the swapchain
wait and the pacer's sleep, the cap and its present mode, the depth pass's vertices, mesh instances and lights, and a graph
of the last 240 frames. The GPU's own ms with `NEON_PERF_GPU=1` (frames fenced one by one: SDL3's GPU API has no
timestamp queries, so that run is slower). `NEON_PERF_LOG=1` logs the summary once a second. Optional hook
`GAME_PERF_LINES` (`game/game_info.h`) adds up to three lines of the game's own. `RendererStats` gains
`pass_instances` and `pass_lights`, reported by `depth3_end` through the new `renderer_report_pass_counts`; the
swapchain wait (`RendererTiming.wait_ms`) is measured in every run. Tests: `<id>.helpers` (the summary and its p99
from a ring that wrapped, the GPU average over timed frames only).

**Docs: the sprite and billboard path is for 2D games.** In a 3D game, `render3d/billboard.h`,
`view3_textured_triangle` and the renderer's atlas mode are deprecated: draw vector shapes and meshes. Nothing is
removed and the games that use them keep working (`docs/MAKING_A_GAME.md`, `docs/guide/07-3d-recipes.md`).

**May: a GPU memory ledger, a leak check at shutdown, churn and heap counts in the benchmark, and a soak run.**
`render/gpu_ledger.h` (part core): every GPU object the engine makes (buffers, textures, transfer buffers, samplers,
pipelines, shaders) is made and released through small wrappers (`gpu_create_buffer` / `gpu_release_buffer`, and the
same for `_texture`, `_transfer`, `_sampler`, `_pipeline`, `_shader`) that write it in a ledger with a short tag
(`depth3.mesh`, `terrain.height`, `postfx.target`...): counts and bytes by kind and by tag, alive now, at the peak, and
made and released in the last frame (`gpu_ledger_frame_end`, called by the main loop). Pure accounting in static memory (a
hash table of up to 16384 live objects, 96 tags), no allocation; the core (`gpu_ledger_note_create` / `_release`) is
tested headless. To read it: `gpu_ledger_totals`, `gpu_ledger_live_bytes`, `gpu_ledger_live_count`, `gpu_ledger_tag`,
`gpu_ledger_format` (one line, for an overlay). **At shutdown**, after the game's `GAME_GPU_SHUTDOWN` and the engine's own
releases, every object still alive is logged by tag (`gpu_ledger_report_leaks`); a Debug build and every unattended run
(`--check`, `NEON_BENCH`, snapshots) then exits with code 3 (`GPU_LEDGER_EXIT_LEAK`), and so does a release of an object
the ledger never saw made. `core/heapcount.h`: `main` hands SDL counting memory functions first of all
(`heapcount_install`), so every `SDL_malloc` / `SDL_calloc` / `SDL_realloc` / `SDL_free` is counted (works under ASan);
`heapcount_last_frame`, `heapcount_live`, and the process's RSS and the card's VRAM in use (Linux). The benchmark's report
gains a line per scene: `gpu memory: ... | gpu objects created a frame: avg max (frames) | heap allocations a frame: avg
max` (`bench_format_memory`). `NEON_BENCH_SOAK=<minutes>` (with `NEON_BENCH=1`) plays the first game scene that long
and logs every 30 s (`NEON_BENCH_SOAK_EVERY`) the GPU ledger, RSS, heap blocks and allocations a frame, frame p50 / p99 and
the VRAM, then a verdict, STABLE, GROWING or CHURNING (`bench_soak_verdict`), exiting with code 4 on the last two
(`core/bench_soak.c`). Tests: `<id>.helpers` (`test_gpu_ledger`, `test_heapcount`, `test_sort`, `test_staging_size`,
`test_bench_memory`, `test_gpu_ledger_churn`: the same objects made and released 200 times, nothing grows),
`<id>.depth3d` (`test_mesh_leak`: a game that forgets `depth3_mesh_release` is reported; `test_steady_frame`: 100
headless frames of a mesh, a ground rectangle sent again and the ground drawn allocate nothing and make no GPU object).

**May: no GPU object made and no allocation in a steady frame.** `render/gpu_staging.h`: a transfer buffer kept for
uploads (grown to a power of two up to 1 MB, mapped with SDL's cycle flag); a bigger upload gets one of its own, released
at once. The depth pass (`Depth3.staging`: mesh uploads) and each `Depth3Terrain` (`staging`: heights and colours) use it,
so `depth3_terrain_upload` of a rectangle every frame (ground dug or flooded) makes nothing: measured in halls' proving
ground with `NEON_HALLS_DEPTH_DEMO_PULSE=1` (a 32 x 32 patch sent every frame), one transfer buffer and 13 heap allocations
a frame before, none after. `core/sort.h`: `sort_array`, a heapsort that never allocates, replaces `SDL_qsort` (which
allocates its pivot on every call) in the depth pass's instance sort and `painter3_sort`: one allocation a frame fewer for
every game that draws meshes or painter's faces (same order: both comparisons end with a tie-breaker).

**Must, only for a game that makes GPU objects of its own** (a pass of its own, released in `GAME_GPU_SHUTDOWN`):
release a shader returned by `shader_load` with `gpu_release_shader` instead of `SDL_ReleaseGPUShader` (it was counted
when made: released past the ledger it is reported as a leak, and a Debug run exits with code 3). Making its own objects
with the `gpu_create_...` wrappers is optional and recommended (they are then counted and their leaks reported). None of
the example games, starters or games in their own repositories makes GPU objects of its own.

**May: culling in the lit pass: mesh copies, ground blocks and shadow casters left out where they cannot be seen.**
`render3d/depth3d_cull.h` (part fps): `depth3_end` works out the camera's frustum (planes from the view-projection
matrix) and each shadow map's sides once a frame, then keeps each retained mesh copy (a sphere round the mesh, placed with
the copy) and each ground block (every ring is now drawn as 8 x 8 blocks of 16 x 16 cells, a box from the field's lowest
and highest heights, kept per 16-texel tile and updated with each upload) only in the passes that can show it: the main
pass when it is in view, a shadow map when it lies in that map's square AND its shadow, swept away from the sun and
widened by the map's filter and bias, can fall on something in view. Conservative: nothing visible is ever left out.
Nothing to change in a game: what was drawn before is drawn the same. New and optional: `depth3_mesh_draw_reach` with a
`Depth3Reach` (a copy drawn only within a distance, or while it spans enough pixels); `depth3_instance_bounds` and
`depth3_projected_radius` (to pick a level of detail); `depth3_set_culling(d, false)` to compare; the pure tests
`depth3_frustum_from_matrix`, `depth3_sphere_visible`, `depth3_box_visible`, `depth3_sweep_visible`,
`depth3_sphere_placed`; for the ground `depth3_terrain_height_range` and `depth3_terrain_block_box`. `Depth3Mesh` gains
`centre` and `radius`, `Depth3Terrain` `bounds` and `bound_levels` (allocated with the terrain), and the instance
buffer room for each pass's copies (three times the old size). A collecting pass culls nothing (tests count as before).

**May: the benchmark counts what culling kept, and splits the frame's time by part.** A scene drawn with the lit pass
gets "culling, a frame: mesh copies n, drawn n main, n shadow | ground blocks n, drawn n main, n shadow" (`depth3_end`
reports through the new `renderer_report_cull`; `RendererStats` gains `cull`, a `RendererCull`).
`NEON_BENCH_SKIP=shadow,meshes,terrain,stream,cull,depth,bloom` (any of them) leaves parts of the frame out for a whole
run (`RendererTiming.skip`, `RENDERER_SKIP_*` in `render/renderer.h`), and `NEON_BENCH_PARTS=1` does those runs itself:
each scene is measured whole, then once without each part, and one more line reads "where the time goes (gpu ms a frame):
whole x | shadow maps x | meshes x | ground x | streamed x | 3D pass x | bloom x | culling saves x" (`bench_format_parts`;
the GPU's own ms with `NEON_BENCH_GPU=1` too, since SDL3's GPU API has no timestamp queries). Halls' proving ground takes
`NEON_HALLS_DEPTH_DEMO_ROCKS=n` (up to 8000 rocks) to stress the culling. Tests: `<id>.depth3d` (`test_cull_shapes`,
`test_cull_passes`, `test_cull_terrain`), `<id>.helpers` (the culling line, `NEON_BENCH_SKIP`'s list, the parts line).

**May: many point and spot lights in the lit pass, clustered.** `render3d/depth3d_lights.h` (part fps): between
`depth3_begin` and `depth3_end`, `depth3_add_light(d, &lamp)` adds a `Depth3Lamp` (a copied value): a point light, or a
SPOT with a cone (`depth3_spot(pos, dir, radius, color, inner, outer)`: a torch, a headlight). Up to
`DEPTH3_MAX_FRAME_LIGHTS` (4096) a frame beside the scene's own `Depth3Scene.lights`, which go the same way (so the old
limit of 16 in the shader is gone; `DEPTH3_MAX_LIGHTS` stays 16 for the scene's array). Each frame `depth3_end` leaves out
the lights out of view, faded out, black or of no radius; keeps at most `DEPTH3_MAX_SHADED_LIGHTS` (1024), the most
important (brightest and nearest, `depth3_lamp_importance`); and lists, for each of 16 x 9 screen tiles x 24 slices of
distance ("clustered shading", 3456 boxes), the lights whose sphere (or cone) reaches it. A pixel loops over its own box's
list only. Lists are two storage buffers read by `kit_depth3d.frag`, made once by `depth3_init` (no allocation per frame;
at most `DEPTH3_MAX_LIGHT_REFS` (box, light) pairs, `light_refs_dropped` counts the rest). New
`Depth3Scene.light_fade_distance` (0: as before, never): lights fade out smoothly with their distance from the eye over
the last fifth of it, and it sets how deep the clusters reach; a `Depth3Lamp` may have its own `fade_distance`.
`Depth3` gains `lights_shaded`, `lights_dropped`, `light_refs_dropped`; the renderer gains `renderer_report_lights`
(`RendererStats.pass_lights`, `pass_lights_dropped`) and the benchmark's depth-pass line tells "lights shaded n (most
in a frame), dropped m" when a scene had lights. `render/shader.h` gains `shader_load_storage` (a shader with storage
buffers). No shadows from these lights (only the sun's). Pure helpers for tests: `depth3_light_grid`,
`depth3_light_slice`, `depth3_lamp_fade`, `depth3_lamp_sphere`, `depth3_lamp_cells`, `depth3_lamp_pick`. A game
that adds no light and sets no fade is lit exactly as before. Halls gains an opt-in proving ground,
`NEON_HALLS_LIGHTS=n` (any build, off by default; `halls/game/lights_demo.c`): the halls by night, lit by n moving
coloured lights, every sixth a sweeping spot, each with a glowing marker. Tests: `<id>.depth3d` (`test_light_cells`:
the grid, the boxes a point or spot light touches, never leaving out one it lights; `test_light_pick`: the fade,
importance and pick), `<id>.helpers` (the bench line).

**May: a glow colour and a see-through per mesh instance.** `render3d/depth3d_mesh.h`: `depth3_mesh_draw_look(d, &mesh,
&instance, &look)` with a `Depth3InstanceLook` (a glow colour: the copy glows in that colour instead of its tinted albedo's
and keeps casting its shadow; a see-through 0..1 joined with the faces' own, as `depth3_set_see_through`, over a half
casting no shadow). NULL or all zero is `depth3_mesh_draw`. A struct of its own so games' positional `Depth3Instance`
initialisers do not change. An instance is 80 bytes on the GPU (was 64). `depth3_instance_vertex_look` is the shader's
arithmetic on the CPU (a collecting pass draws with it). Tests: `<id>.depth3d` (`test_instance_look`).

## 0.31 (2026-11-30): geometry kept on the GPU (meshes by instancing, a height-field ground), the benchmark says CPU- or GPU-bound

**May: the benchmark says whether a frame waits for the CPU or the GPU, and how full the depth pass is.**
`NEON_BENCH=1` adds a line per scene: the CPU's own time a frame (update + draw + submit, less waiting), the time
spent waiting for a swapchain image, the share of frames that started with the GPU still on an earlier one, and
"bound by: the CPU / the GPU / the display (vsync on) / both" (`bench_bound_by`). SDL3's GPU API has no timestamp
queries, so the GPU's own time comes from a fence: `NEON_BENCH_GPU=1` (with `NEON_BENCH=1`) waits for each frame's
fence right after submitting it and reports "gpu ~x ms (submit to done)"; CPU and GPU no longer overlap then, so the
fps of that run is lower (`core/bench.h`, `render/renderer_timing.c`). A scene drawn with the lit depth pass also
gets "depth pass: vertices used / capacity, dropped": `depth3_end` reports them through the new
`renderer_report_pass` (`render/renderer.h`; `RendererStats` gains `pass_vertices`, `pass_capacity`,
`pass_dropped`). Normal and snapshot runs submit exactly as before. Tests: `<id>.helpers` (the bound-by decision,
the report lines), `<id>.depth3d` (the pass report).

**May: meshes kept on the GPU, drawn by instancing, in the lit pass.** `render3d/depth3d_mesh.h` (part fps): a
`Depth3Mesh` made once from an array of `Depth3Vertex` (`depth3_mesh_init`, copied into a GPU buffer of its own;
`depth3_mesh_release`), and each frame `depth3_mesh_draw(d, &mesh, &instance)` adds a copy placed by a `Depth3Instance`
(a position, three axes whose lengths scale it, a tint, a glow; `depth3_instance(pos, yaw, scale)`, `frame3_instance(&frame)`
in `render3d/shape3d.h`). `depth3_end` draws every mesh's copies in one instanced draw, in the main pass and in the shadow
pass; copies added after `depth3_end_casters` cast no shadow; normals follow any stretch (the inverse transpose). At most
`DEPTH3_MAX_INSTANCES` (8192) a frame, in a list allocated once with the first mesh (`instances_dropped` counts the rest). In
a collecting pass a mesh draw writes its moved vertices (`depth3_instance_vertex`), so tests count them as before. New
engine shaders `kit_depth3d_mesh.vert` and `kit_shadow3d_mesh.vert`. A game that makes no mesh pays nothing and draws
exactly as before. Halls gains an opt-in proving ground (`NEON_HALLS_DEPTH_DEMO=stream|gpu`, `halls/game/depth_demo.c`):
off by default, the game unchanged (with the ground below, it draws both kinds of GPU geometry). Tests: `<id>.depth3d` (`test_mesh_collect`).

**May: ground kept on the GPU, drawn round the eye in rings.** `render3d/depth3d_terrain.h` (part fps): a `Depth3Terrain`, a
square height field (a power of two of texels, 16 .. 8192, `metres_per_texel` apart, wrapping) kept on the GPU as a float
texture with a level per ring size, and an optional albedo texture of the same layout. `depth3_terrain_init`,
`depth3_terrain_upload` (all or a rectangle, from the game's float array), `depth3_terrain_upload_albedo`,
`depth3_terrain_release`; each frame `depth3_terrain_draw(d, &terrain, &look)`: nested rings of one fixed 128 x 128 grid
(geometry clipmaps), each twice the spacing of the one inside and snapped to its own grid, heights and normals read in the
vertex shader, morphing into the coarser ring over their outer cells (no cracks, no popping), drawn in the main pass and
the shadow pass (far rings left out of it). `Depth3TerrainLook` (`depth3_terrain_look_default`): a flat and a steep
material chosen per pixel by the slope with a dithered band, a tint, the number of rings, and an optional curve (the
ground drops by distance² / 2R; `depth3_terrain_drop` for things on it). Pure helpers for tests: `depth3_terrain_texel`,
`depth3_terrain_rings`, `depth3_terrain_vertex` (the vertex shader's arithmetic). New engine shaders
`kit_depth3d_terrain.vert`, `kit_shadow3d_terrain.vert` and the include `kit_terrain3d.glsl`; `kit_depth3d.frag` gains a
`terrain` uniform row read only for the ground's pixels (material -1), so every other face is drawn as before. Measured
in halls' proving ground (4K, Release): 700 rocks and a 128 x 128-cell ground built on the CPU, 6.35 ms of CPU a frame;
kept on the GPU, 0.07 ms (the frame 6.39 to 1.67 ms). Tests: `<id>.depth3d` (`test_terrain`: the levels, the rings, no
cracks where they meet). Limits: TECH_DEBT TD-029.

## 0.30 (2026-11-30): pathfinding, lasting world changes, HOW TO PLAY with the player's keys, the world kit's events, tidy over the tests

**May: the recorder's frame rate, a game's own scenes without `NEON_SCENE`, and a run that waits for the game's
moment** (TD-016). `NEON_SNAP_FPS=25` records at 25 frames a second of game time instead of 30 (1 to 120;
`snap_parse_fps`), and a shots file sets it with `rec_fps = 25` (`tools/capture_media.py`; its clips follow it unless
`clip_fps` is set). A game that defines `GAME_DEV_SCENE_ALWAYS` in `game/game_info.h` has its `GAME_DEV_SCENE` hook
called without `NEON_SCENE` too. A game that defines `GAME_SNAP_READY(world)` (a bool, from a const World) holds a
snapshot run until it returns true: stills and recordings count their times from that frame, and a moment that has
not come in 120 s is given up with a line in the log (`snap_wait`, `snap_waiting` in `core/snap.h`). A game without
the new hooks and a shots file without `rec_fps` work as before. Tests: `<id>.helpers` (the frame rate, the held
run), `kit.capture_media`.

**May: clang-tidy reads the tests, and `REQUIRE` for them.** The `tidy` target now analyses the kit's `tests/*.c` too, with the
same checks as the code, and a game's own `tests/*.c` when its `game.cmake` says `set(NEON_GAME_TIDY_TESTS ON)` (the
example games and the starters do, so a game made by `tools/new_game.py` does; a game without the line is analysed as
before). `tests/test_common.h` gains `REQUIRE(cond)`: a `CHECK` that, on a failure, also leaves the test function (which
returns `void`); use it where the next lines read through a pointer the check is about. `CHECK` is unchanged.

**May: changes to a generated world that last.** `systems/worldchanges.h` (part core): a `WorldChanges` record in the
World of what the player changed in a world made chunk by chunk from a seed, each change a chunk, the thing's number in
it and its new state (all the game's own numbers). `worldchanges_init` (with a forgetting policy), `worldchanges_set`,
`worldchanges_get`, `worldchanges_unset`, `worldchanges_of_chunk` (a chunk's changes as one sorted run),
`worldchanges_clear`. Fixed room for `WORLDCHANGES_MAX` (4096) changes, no allocation (about 96 KB: a World holding one
lives in static memory or the heap); when full, `WORLDCHANGES_FORGET_FARTHEST` forgets the change farthest from the
one being made, `_OLDEST` the one written longest ago, `_NOTHING` refuses the new one; `forgotten` counts them. The
arena keeps its broken crates in it (4096 of them, by chunk, the farthest forgotten first; it remembered 64, the oldest
first). Test: `<game>.systems` (`test_worldchanges`).

**May: a worked example of the land pieces, and checked diagrams.** `tests/test_land3d.c` (the `<id>.land3d` test, built
with every game) puts `physics/heightmap.h`, `physics/scatter.h`, `render3d/landdraw.h` and `ui/minimap.h` together as
a game would: a land and its woods from one seed, crashing into the ground or a standing tree, the land drawn far to near
with a tile look, and a map of the whole world. The projected cookbook's four recipes for them copy it (they copied
the test's copy of Neon Skimmer's code before). The diagrams in `docs/diagrams/` were rendered and corrected (the
layers, the parts, the contract, the frame), and `kit.docs` checks every Mermaid block's structure. Nothing to change
in a game.

**May: a rig's limb frames.** `props3_humanoid_limbs(d, &root, &look, &pose, &limbs)` draws the humanoid as
`props3_humanoid` does and fills a `Props3Limbs` with every part's frame (`Props3Limb`: pelvis, waist, chest, neck,
head, jaw, upper arms, forearms, hands, thighs, shins, feet), so a game hangs its own things on a limb;
`props3_quadruped_limbs` and `Props3QuadLimb` do the same for the quadruped. A NULL Depth3 works the frames out
without drawing. `props3_humanoid` and `props3_quadruped` draw exactly as before. Halls' shamblers carry a torch in
the right hand. Test: `<game>.props3d`.

**May: `tools/check_games.sh` from a git worktree.** Run from a linked worktree (`git worktree add`, made anywhere), it
looks for the outside games beside the main working tree (the folder above the one `git rev-parse --git-common-dir`
names) instead of beside the worktree, so it needs no `NEON_CHECK_GAMES` there. `NEON_CHECK_GAMES` still replaces the
list, and a missing folder is still an error.

**May: an optional list added to a built folder is picked up.** The engine now includes `game/sfx.def`, `music.def`,
`actions.def` and `settings.def` through one-line wrappers written into the build folder (`<build>/<id>/lists/game/`),
each naming the game's list or the engine's default; a `CONFIGURE_DEPENDS` glob re-runs the configure when one of the
four appears in or leaves `game/`. Before, a list added to a folder built without it left the engine files that had
included the default uncompiled, and the program mixed two lists (TD-020); a fresh build folder is no longer needed.
`src/defaults` is no longer on the include path (nothing included from it but these four). Nothing for a game to
change. Test: `kit.optional_lists`.

**May: the hooks are told more (TD-015).** All optional; a game that names none builds and runs as before.
- `GAME_ART_WANTED_ON(world, view, want, max)`: the streamed-pictures hook, handed a `const ScreenView *` instead of one
  flag. `state_view` (`states/state.h`) works it out from the screen stack: the `top`, `bottom` and `shown` screens,
  `game_shown`, `game_waiting` (a game on the stack under the menus: SETTINGS opened from the pause menu, the name
  entry), `backdrop_shown` and `title_loop_shown`. A game that keeps its pictures while `game_waiting` no longer has them
  let go and loaded again when SETTINGS is opened over a paused game. `GAME_ART_WANTED` is unchanged (`in_menus` is
  `title_loop_shown`) and is ignored when a game names both.
- `GAME_STARTED_UP(save_folder)`: called once by `app_init` before any player file is read, with the save folder (NULL
  in an unattended run), for files a game brings over from an older version of itself (`app_started_up`).
- `GAME_DAILY_LOCAL_DAY`: the Daily's day is the player's own date instead of UTC's (the default, unchanged); the launch
  and score screens then print the date without "UTC". New: `game_mode_daily_local`, `game_mode_daily_date`
  (`core/game_mode.h`).
- Moved, no change for a game: `app_today`, `app_music_for_world` and `app_music_wanted` are defined in the new
  `core/app_hooks.c` (still declared in `core/app.h`).
Tests: `<game>.systems` (`test_screen_view`: stacks made by hand, SETTINGS over a paused game; `test_daily_day`).

**May: no include crosses the parts' lines (TD-026).** `render3d/math3d.h` (the `Vec3` maths) is in the core part's
list now, beside `physics/wrap.h`, whose two `Vec3` forms need it; it keeps its path, so no include changes.
`render3d/sky3d.c` hashes its stars and dust by `core/hash.h`'s `hash_01` instead of `render/parallax.h`'s
`parallax_hash01` (the same numbers: the sky is unchanged). `kit.parts` has no written exceptions left. Nothing for a
game to do.

**May: HOW TO PLAY shows the player's own keys, and pictures of the game's vector shapes** (`states/howto.h`, TD-014).
A row whose icon is `HOWTO_KEYS_OF(ACTION_X)` is a KEYS row: it prints the keys and the mouse button bound to that
action at the moment the page is drawn ("HOLD LEFT CTRL OR Z": the row's name, if not `""`, goes in front), so a
rebinding on the controls screen shows at once. A row whose image is not loaded (no file, or GRAPHICS = VECTORS) asks
the new optional hook `GAME_HOWTO_PICTURE(r, row, x, y, size, time)` (`game/game_info.h`) to draw its vector
shape; without it, or when it answers false, the bright dot as before. A text row's key column is now as wide as the
page's widest key words plus `HOWTO_KEY_GAP` (48), not a fixed 420 (`HOWTO_KEY_WIDTH` stays, for a game's test that
reads it). New accessors: `howto_keys_action`, `howto_keys_words`, `howto_key_words`, `howto_key_column`.
Tables written before need no change (no field was added to `HowtoRow`). The sample (its FIRE and PAUSE rows, the
craft's hull and the pod's diamond), the arena (JUMP, FIRE, PAUSE) and the 2D and projected starters use them.
Tests: `<game>.parts` for every game, `sample.sample`, `arena.arena`.

**May: a body that finds its way through a maze.** `flow_direction_body(field, map, from, half)` (`physics/flow.h`) is
`flow_direction` for a square of half-size `half` instead of a point: it lines the body up with the row or column to
the next cell before going along it, so a thing following a flow field through corridors one cell wide never catches a
wall's corner. `tilemap_box_path_blocked(map, a, b, half)` (`physics/tilemap.h`) is `tilemap_path_blocked` for the
same square: whether it can walk straight from a to b. `flow_direction` gives the same directions as before. The
rooms example uses both for its crawlers in every mode: one that cannot walk straight to the hero follows the field round
the walls, and no longer wanders off when a corner stops it. Tests: `<game>.helpers` (a body through a winding maze, never
slowed by a wall), `rooms.rooms` (a crawler in a maze reaches the hero without wandering).

**May: a warning when a new game's save names are taken.** `tools/new_game.py` warns (and still makes the game) when the
`--save-org` / `--save-app` pair it writes to `GAME_SAVE_ORG` / `GAME_SAVE_APP` is already used on the machine: by a
`game/game_info.h` in a folder beside the new one, beside the engine or in it, or by a save folder that exists already
(`~/.local/share/<org>/<app>/`). Nothing changes for an existing game. Guide: [starting a game](docs/guide/01-start.md),
"The save names". Test: `kit.new_game`.

**May: billboards through a camera that rolls.** `billboard3_draw_roll` (`render3d/billboard.h`) takes a `View3R`: the
picture stands upright in the world and leans with the horizon, where `billboard3_draw` through `&view.base` stood it
where the un-rolled camera would see it. With no roll it draws what `billboard3_draw` draws. `billboard3_draw` is
unchanged. Test: `test_billboard_roll` in the render3d test (a level camera against `billboard3_draw`, a quarter-turn
roll against corners worked out by hand). TD-018 resolved.

**May: a shot that runs another program.** `tools/capture_media.py` takes `exe:PATH` on a still, a clip or the left of a
pair: that run starts PATH (relative to the folder of the program named on the command line) instead, so a `join` can
cut between several games of one build. The engine's README opens on such a reel (`docs/media/shots-kit.cfg`). Shots
files without it read and run as before. Test: `kit.capture_media`.

**May: the world kit's events through a table** (`systems/events3d.h`, in the fps part). A depth game turns the event
lists of `doors3d.h`, `pickups3d.h`, `hazards3d.h` and `walker3d.h` into its own events with one `Events3Row` a
kit event: the system, its kind, a type to match (`EVENTS3_ANY`), the game's event (`EVENTS3_NONE`: none), where the
value comes from (`EVENTS3_VALUE_ZERO`, `_TYPE`, `_AMOUNT`, `_INDEX`) and an optional act (the game's rule, run
first; it returns the value to emit). Every matching row is used, in the table's order. `events3_doors`,
`events3_pickups`, `events3_hazards` and `events3_walkers` read a list once after its tick; `events3_route` takes
one `Events3Event`. Reading the lists directly works as before. `halls/` and `starters/depth` use it (the same events,
in the same order). Test: `<id>.events3d` for every game (20 engine tests a game now).

**May: the starters, for steadier pictures and livelier bots.** Each starter has a `GAME_DEV_SCENE` hook
(`game/dev.c`) and a Debug scene variable `NEON_GAME_VIEW`: `horde` (2D: the wave's enemies in at once),
`swarm` (projected: the wave's drones in an arc ahead), `barrels`, `key`, `yard` (depth: the player placed); the
README's starter pictures are recorded from them (`docs/media/shots-starter_*.cfg`). The 2D and projected demos play
CLASSIC (`GAME_DEMO_MODE`), so the demo's HUD shows that table's best instead of its own score. The 2D starter has
its own `game/actions.def` (the engine's default moves and FIRE, with the left mouse button bound to FIRE, so it can
be rebound; JUMP, DASH and USE, unused, are gone), its enemies push each other apart, and its bot walks a round of
the room. The depth starter's bot shoots a barrel in sight with a walker in its blast (or with no walker in sight).
A game made from a starter before this keeps its own copy: nothing changes for it.

**May: box traces slide past slanted edges.** `physics/brush3d.h`: `brush3_cut` and `brush3_prism` now also find the
brush's EDGE bevels (Quake's: where two faces slanted off the axes meet, the plane through their edge parallel to an
axis), kept in the new `Brush3.bevels` and `bevel_count` (at most `BRUSH3_MAX_BEVELS`, 16) and tested by
`brush3_trace_clip` after the brush's planes and its box. A box passing near such an edge is no longer stopped early
(TD-024). Boxes, upright prisms and ramps cut along an axis have none and trace as before; a `Brush3` grows from about
420 to about 680 bytes. Nothing to change in a game. Test: `<id>.brush3d` (a box sliding past and into the edge of a
half octahedron).

## 0.29 (2026-11-29): starting a game, the guide by kind, a per-function reference, fixes

**May: start a new game with one command.** `tools/new_game.py DIR --kind 2d|projected|depth --name "My Game"` makes a
game repository from a starter: `starters/<kind>/` copied with the game's own id, program, title, window and save names,
`NEON_GAME_NEEDS_KIT` set to this engine's version, and a `CMakeLists.txt` that finds the engine at `../neon-kit` (or
`--kit`), `CMakePresets.json`, `.gitignore`, `CLAUDE.md` (the working rules for an AI agent), `HANDOVER.md`,
`README.md`, `CHANGELOG.md`, `DESIGN.md`, `TECH_DEBT.md` and `ENGINE_CANDIDATES.md`; `git init` unless the folder is
in a repository already or `--no-git` is given. DIR may already exist; nothing in it is ever overwritten (every file
that would be is listed and nothing is written). The title is checked against the vector font; `--list` shows the
kinds. Test: `kit.new_game` makes and configures a game from every starter.

**May: three starters, one for each kind of game,** in the default `NEON_GAMES` and in `tools/check_games.sh`, so every
engine change builds and tests them. Each is the smallest whole game of its kind, with every engine call named and the
places a game makes its own marked `/* YOUR GAME:`; each has a `starter.cfg` the script reads.
- `starters/2d`: top-down, a room written as text and bigger than the screen (`physics/tilemap.h`, `render/camera.h`),
  enemies in waves that find the way round the walls (`physics/flow.h`), shots (`physics/shots2d.h`), pictures made of
  parts (`render/shape.h`), points, extra lives and the combo (`systems/run.h`), shake and a HUD at anchors.
- `starters/projected`: 3D drawn through the 2D batch in perspective, the neon-vector look: a first-person walk on a
  grid between pillars with drones (`render3d/view3d.h`, `painter3d.h` far to near, `mesh3d.h`, `clip3d.h`, `fog3d.h`,
  `sky3d.h`, `particle3d.h`; `physics/collide3d.h` pushes and sweeps), mouse-look turned between ticks.
- `starters/depth`: first person in the lit depth-buffered pass: a room and a yard of brushes, Quake movement, a
  hitscan gun, and from the world kit trees, a bush, a rock, a crate, a door locked by a key in reach, health pickups,
  explosive barrels and two walkers on a walking map; an exit to reach.

**Docs.** The guide is organised by the kind of game: `docs/MAKING_A_GAME.md` starts with "Choose your kind" (2D, 3D
projected, 3D depth) and a table comparing them, then making a game with `tools/new_game.py` and a reading route per
kind. Four cookbooks in `docs/guide/` (`cookbook-2d.md`, `cookbook-projected.md`, `cookbook-depth.md`,
`cookbook-shared.md`): "I want X: use Y" tables (task, header, functions, the game that does it) and recipes whose
snippets are copied from real code. `docs/diagrams/`: seven Mermaid diagrams (layers, parts, the contract, a tick, a
frame, the three drawing paths, making a game). Every chapter has an introduction. New test `kit.docs`
(`tools/check_docs.py`): every relative link and anchor resolves, every snippet marked `<!-- from: path -->` is a
verbatim copy of that file, and the contents table lists each chapter's titles.

**The headers explain themselves.** Every public header opens with what it is for, the games that use it, its pattern
(a params struct with a default, a fixed pool with events, pure functions) and who owns what, and an Example taken from a
game (` * Example (from <file>):`). Every public function and type has a comment directly above it: what it does, what
each pointer is (in, out, borrowed, kept), what it returns, how long things live. Behaviour kept on purpose says so
("On purpose: ..."). Comments that had drifted from the code were corrected.

**The API reference is per function.** `docs/reference/`: a page for each public header (its job, prose and Example; each
type with its fields' comments; each function with its declaration and comment; `#if` conditions noted), an index page
per layer, and a front page by layer and by part. `tools/api_index.py --check` (`kit.api_reference`) fails when a page
differs from its header; `--missing` lists what has no comment. The parser has its own test, `kit.api_index_parse`.

**The engine's sources by part** (CMakeLists.txt): `NEON_KIT_PART_CORE`, `NEON_KIT_PART_2D`, `NEON_KIT_PART_3D` and
`NEON_KIT_PART_FPS` (the first-person kit), with `NEON_KIT_PART_CORE_PROGRAM` for the two files compiled into each
program. `NEON_KIT_SOURCES` is their union, so every game still compiles every file (the compile commands are identical).
New test `kit.parts` (`tools/check_parts.py`): every file of `src/` is in exactly one part, and no file includes a header
of a part its own does not need (core needs nothing; 2d and 3d need core; fps needs core and 3d), outside two written
exceptions (TD-026). `--list` prints each header's part. ARCHITECTURE.md has a "Parts" table.

**May: new functions beside the old** (nothing a game calls changed): `music_reload` (loads over a `Music` that holds a
track, freeing it), `map_generate_n` (`map_generate` with the caller's array size), `font_fit_size`, the kit tuning value
`title_logo_margin`, `mesh3_cut` (what the 48-point and 48-face drawing limits leave out), `Depth3.failed` (the last
`depth3_end` drew no scene), `Walkers3.ticked_events` and `Hazards3.ticked_events`.

**May: a default for every params struct.** `land_rules_default`, `map_rules_default`, `body_move_default`,
`ground_style_default`, `shot2d_look_default`, `parallax_ridge_default`, `inventory_bar_default`, `hud_bar_style_default`,
`depth3_scene_default`, `heightmap_shape_default`, `scatter_rules_default`, `aim3_shot_default`, `mesh3_style_default`,
`mesh3_oriented_style_default`, `landdraw_tile_look_default`, `chase3_offset_default`, `radar_style_default` and
`reticle_style_default` give the values an example game uses (each header names which): start from one and change a
field or two. `rack_set_slot` sets a slot's capacity and unlimited flag. The quadruped has pose makers like the
humanoid's (`props3_quad_pose_walk`, `_attack`, `_hurt`, `_dead`, `_mix`). `backdrop_lights_default` is the new name of
`backdrop_lights_defaults`, which still works. A mesh style with no palette draws nothing instead of reading through
NULL. Test: `<id>.defaults`.

**Fixed.**
- The world kit: events made between ticks (`walkers3_hurt`, `hazards3_hurt`, `hazards3_ignite`, `hazards3_blast`) are no
  longer cleared by the next tick: they are in the list after it, ahead of the tick's own, so a game that reads the lists
  once after each tick sees every event once. `walkers3_box`, `hazards3_box` and `hazards3_centre` answer an empty box
  at the origin for an index out of range. `nav3d_build` and `nav3d_build_begin` take NULL for the defaults.
  `props3_pose_mix` clamps k to 0..1. `landdraw_project` writes every field when it fails. `radar_begin` and
  `minimap_place` no longer divide by zero.
- The title screen shrinks a `GAME_NAME` too wide for the screen (titles that fit are drawn as before).
- An unloaded atlas clip's cell is empty (no divide by zero); `input_down`, `input_pressed` and `input_autofire` are
  range-checked; cellwall checks the wall number (`cellwall_cell` gives NULL out of range) and never reads past a short
  shape row; `rng_range` has no overflow for any two ints; `run_combo_hit_table` treats a zeroed struct as level 1, as
  `run_combo_hit` does; `sound_for_event` writes silence when it returns false; the stats, scores and achievements
  files' write buffers are sized for their worst case (a stat key longer than `KV_MAX_KEY - 1` characters is now a
  build error; the scores file could fail at 8 KB with every table full).
- A game with one craft (`SHIP_COUNT` 1) no longer makes Clang warn and clang-tidy fail in `core/app.c`.
- The how-to-play accessors are declared in `states/howto.h` (still seen through `states/state.h`); `core/tuning.c` and
  `render/particle.c` name their own paths.

Replay fingerprints of Neon Thicket and Neon Bulwark unchanged.

## 0.28 (2026-11-29): the 3D world kit and Neon Halls, the 3D pieces from Neon FPV, the guide in chapters

### The 3D world kit, and Neon Halls
**Must:** nothing. Every game builds and plays as before; the kit is new headers a game may include.

**May**
- `render3d/props3d.h`: ready-made vector shapes for the lit pass, each from a params struct with an engine default
  (`props3_tree_default`...) and the caller's colours, its variation from a seed: trees (broadleaf, pine, palm, dead),
  bush, grass, mushroom, rock, crate, barrel (plain and hazard-striped), wall panel, pillar, arch, door slab
  (`props3_door`, `props3_door_frame`, `props3_door_strip_glow`), keycard, health and ammo boxes, a lamp post that
  returns its `Depth3Light`; rigs: `props3_humanoid` and `props3_quadruped` with poses (`props3_pose_walk`,
  `_attack`, `_hurt`, `_dead`, `props3_pose_mix`); `props3_hurt_paint` for a hit's flash.
- `systems/doors3d.h`: doors as movers that open for a body that may pass, keys by colour (`Keys3`), never closing on
  a body, events (opened, closed, locked-bump, blocked), `doors3_trace` and `doors3_barrier` for the walking map.
- `systems/pickups3d.h`: a pool of pickups (kind, amount, respawn), a collect test against a box with a callback for
  whether a body wants it, events, and the drawing's bob and spin.
- `systems/hazards3d.h`: explosive barrels with health and fuses, blasts with falloff, chain reactions that do not depend
  on the pool's order, damage through a callback, `hazards3_trace_box` and `hazards3_ray`.
- `systems/walker3d.h`: a ground unit (idle, wander, chase, attack, hurt, dead) moved by `pmove3d.h`, finding its way
  on a `nav3d.h` map, numbers per kind in a `Walker3Config`, its own randomness, events (spotted, swing, hit, hurt,
  died).
- A new example game, `halls/` (Neon Halls): a first-person walk through brush rooms and a courtyard built from the
  kit; in the default `NEON_GAMES` and in `tools/check_games.sh`.
- Guide: [docs/guide/3d-world-kit.md](docs/guide/3d-world-kit.md); the 3D chapters are linked from the contents.

### The guide in chapters, an API reference, and four gaps closed
**Must:** nothing. A game made on 0.27 builds and plays the same, and its players keep their saves.

**May**
- The guide is in chapters, `docs/guide/` (start, files and the tick, rules and lists, controls and settings, screens
  and HUD, 2D recipes, 3D recipes, testing, engine work, releases); `docs/MAKING_A_GAME.md` is their contents, so links
  to it still work. A first-person quick start, `docs/guide/3d-quick-start.md`.
- An API reference, `docs/reference/`: one page a layer with every public header's job, types and functions, made by
  `tools/api_index.py --write`; the test `kit.api_reference` fails when a header is missing from it.
- `ui/theme.h`: the colours of the screens round the game by role (`UiTheme`: heading, selected, hint...; the defaults
  are the colours they always had), and the optional hook `GAME_UI_THEME(theme)` for a game's own.
- `GAME_CONTROLS_VERSION` (optional, in `game/actions.def`; default 0): saved as `controls_version`; a save made under an
  older version gets every action's new default bindings (`save_controls_upgrade`).
- `SAVE_TEXT_MAX` (`systems/save.h`): how long a save file may grow for the game's lists; the engine's save tests format
  into a buffer that big, so a game with many actions no longer fails them.

**Fixed**
- The save file keeps the craft earned by position (`ship_2_unlocked`, `ship_3_unlocked`...), and still reads the old
  `ship_fast_unlocked` / `ship_heavy_unlocked` as the second and third: a game no longer has to name craft
  `SHIP_FAST` and `SHIP_HEAVY` (a game that does is unchanged).
- A snapshot run or a benchmark never pauses when its window has no focus (`NEON_SCENE=play` with `NEON_SNAP` showed only
  the pause menu): `app_pauses_on_focus_loss`.
- docs/RESTRUCTURE_PLAN.md: a plan (not done) for making the engine optional parts (core, 2D, 3D, a first-person kit).

### A walking map for 3D walkers
**Must:** nothing. A game that does not include it builds and plays the same.

**May**
- `systems/nav3d.h`: the walking map of a 3D world for monsters (moved in from Neon FPV, made generic): built from the
  game's answers through callbacks (`Nav3dWorld`: `trace`, `floors`, optional `forbidden`, `region`, `barrier`)
  and its numbers (`Nav3dConfig`, `nav3d_config_default`); `nav3d_build`, or `nav3d_build_begin` and
  `nav3d_build_step` spread over ticks; `nav3d_find`, `nav3d_pos`, `nav3d_nearest`, `nav3d_nearest_reachable`,
  `nav3d_line`; flow fields `nav3d_select`, `nav3d_reach`, `nav3d_budget`, `nav3d_known`, `nav3d_flow`,
  `nav3d_walk`, `nav3d_downhill`; inline `nav3d_link_target` and `nav3d_step_cost` for a game's own search. A
  recipe: docs/guide/3d-walkers-nav.md. A test, `<id>.nav3d`.

### The lit 3D pass and posed shapes (from Neon FPV)
**Must:** nothing. All of it is new and optional; a game made on 0.27 builds and plays the same.

**May**
- `render3d/depth3d.h`: a depth-buffered, lit 3D pass of a game's own on the frame's command buffer, drawn into the scene
  as one HDR picture (reversed infinite depth, 4x MSAA, sun, ambient and 16 point lights, fog and height fog, patterns,
  two skies, clouds, sun shadows in two cascades, triplanar detail pictures, screen-door see-through and veils), with a
  collecting mode and pure maths for headless tests. `Depth3Look` (`depth3_look_default`, `depth3_set_look`) makes
  the patterns', sky's and clouds' sizes and colours the game's choice. Shaders `kit_depth3d.*`, `kit_shadow3d.*`.
- `render3d/shape3d.h`: `Frame3` (a posed frame: `frame3_yaw`, `frame3_turn`, `frame3_move`...), `Paint`, and solids
  for the pass: `shape_box`, `shape_box_in`, `shape_taper_in`, `shape_prism_in`, `shape_spike_in`,
  `shape_quad_facing`, `shape_streak`, `shape_veil`. `render/color.h`: `color_mix` (a mix that keeps the opacity).
- `render/texture_array.h`: `texture_array_load` (picture files to one array texture, every mipmap made on the CPU, a
  flat layer where a file is missing, never an error; a caller's prepare function per layer), `texture_array_flat`,
  `texture_array_release`, and the pure helpers.
- `render/renderer.h`: `renderer_gpu`, `renderer_frame_commands`, `renderer_scene_width`, `renderer_is_collecting`, for a
  game's own GPU pass instead of reading `Renderer`'s fields.
- `NEON_KIT_FAST_DEBUG` (on): a Debug build compiles the pass, its shapes and the array loader at -O2.
- A guide, docs/guide/3d-lit-pass.md; a test, `<id>.depth3d`.

**Fixed:** the engine's shaders are copied beside a game by name, not as the whole `<build>/kit/shaders` folder, so an
old file left there (a game's shader compiled there before 0.26) no longer overwrites the game's own. A game's shader
named `kit_...` is refused (those names are the engine's).

### Brush solids, movers and Quake's movement (from Neon FPV)
**Must:** nothing. Everything is new and optional; a game made on 0.27 builds and plays the same.

**May**
- `physics/brush3d.h`: convex solids of planes (`Brush3`, `Plane3`): `brush3_box`, `brush3_cut`, `brush3_prism`, `brush3_face`,
  `brush3_contains`, `brush3_polygon_area`, and Quake-style box traces (`Trace3`, `brush3_trace_begin` / `_clip` / `_finish`,
  `brush3_trace_may_touch`).
- `physics/mover3d.h`: brushes moved by an offset (doors, lifts), traced by shifting the move back, with a hit number of
  their own: `Mover3`, `mover3_init`, `mover3_clip`, `mover3_contains`, `mover3_trace`, `mover3_point_solid`,
  `mover3_index`, `mover3_slide_offset`. No door rules: who opens what stays the game's.
- `physics/brushgrid3d.h`: a grid so a trace tests only the brushes near its move, with the same results as testing all
  (`BrushGrid3`, `brushgrid3_build`, `brushgrid3_gather`, `brushgrid3_trace`, `BrushSet3`, `brushset3_near`, `brushset3_next`).
- `physics/pmove3d.h`: Quake's player movement for a box through a TRACE CALLBACK (`PmoveWorld`), its numbers in a
  `PmoveTuning` (`pmove3_default_tuning`): `PmoveBody`, `PmoveCmd`, `pmove3_spawn`, `pmove3_tick`, `pmove3_fly`,
  `pmove3_half`, `pmove3_centre`, `pmove3_box_fits`, `pmove3_ground_speed`.
- A recipe: `docs/guide/3d-solids-and-movement.md`. A test: `<id>.brush3d`. Neon FPV is the worked example: it moved
  onto these with every tick of its bot's play, the player's and every monster's, the same to the bit.

## 0.27 (2026-11-29): the input between ticks, for drawing
**Must:** nothing. A game without the hook builds and plays the same.

**May**
- The hook `GAME_FRAME_INPUT(world, input)` (`game/game_info.h`): called every drawn frame of play before `world_draw`
  with the App's `Input`, so a first-person view can turn with the mouse's motion since the last tick
  (`mouse_dx_pending` / `mouse_dy_pending`) instead of lagging a tick behind it. A recipe, "Mouse-look between
  ticks" (docs/MAKING_A_GAME.md); Neon FPV is the worked example.

## 0.26 (2026-11-29): a game's own GPU work
**Must:** nothing. Both are optional; a game made on 0.25 builds and plays the same.

**May**
- `NEON_GAME_SHADERS` in `game.cmake`: the game's own GLSL shaders, compiled to SPIR-V into its `shaders/` folder beside
  the engine's (so `shader_load` finds them, and a release takes them); a name of an engine shader is refused.
- The hook `GAME_GPU_SHUTDOWN(gpu)` (`game/game_info.h`): the game releases GPU objects of its own at shutdown, after
  `SDL_WaitForGPUIdle` and before the renderer and the device go (`core/app.c`).
- A recipe, "A GPU pass of your own" (docs/MAKING_A_GAME.md): a game's own render pass on the frame's command buffer, drawn
  into the scene as one picture. Neon FPV's depth-buffered 3D pass is the worked example.
- `tools/check_games.sh` builds and tests Neon FPV (`../3dFpvShooter`) too.

## 0.25.1 (2026-11-29): two fixes found by the release build
**Must:** nothing. A game made on 0.25 builds and plays the same.

**Fixed**
- `inventory_clear` sets every field again, as before 0.23. Since 0.23 it left `capacity` and `keep_in_hand` as they
  were, so clearing an `Inventory` just declared on the stack read whatever its memory held: an optimised build of
  GCC 11 then kept an item "in hand" after a removal (`<id>.physics` failed on the release build). A game with a
  capacity or a hand rule sets them with `inventory_setup`, after any clear.
- `tools/capture_media.py --dry-run` no longer asks for `ffmpeg`, which a dry run never starts (`kit.capture_media`
  failed where `ffmpeg` is not installed, as on the release build).

## 0.25 (2026-11-29): the 3D world pieces
**Fixed:** the launch screen's craft panel sits right of the middle, and a long line (the craft's numbers, its
description) ran off the screen's right edge at 1080p: each line is now drawn smaller when it would not fit
(`states/launch.c`, `fit_size`).

**Must:** nothing. Everything below is new and optional; a game made on 0.24 builds and plays the same. The orbit example
draws its radar, its lock sight and its fog through the new calls, vertex for vertex as before.

**May**
- `physics/heightmap.h`: a wrapping height map (`HeightMap`, up to 256 x 256 corners, a size in use; `HeightMapShape` for the
  numbers): `heightmap_generate` (fractal value noise stretched and shaped, a sea level, a flat home pad and outposts on dry
  land, far apart), `heightmap_corner`, `heightmap_height_at`, `heightmap_tile_is_sea`, `heightmap_pad_at`,
  `heightmap_near_pad`, `heightmap_world_size`, `heightmap_wrap`, `heightmap_delta`. Neon Skimmer's land generator: the
  same heights and pads, to the bit, for its numbers (`<id>.world3d` compares every corner for three seeds and its five worlds).
- `physics/scatter.h`: `scatter_plant` (props over a height map by a density noise, off the sea, steep ground, pads and a
  game's `avoid` callback, one per tile, into a caller-owned `ScatterSpot` array; Neon Skimmer's trees to the bit),
  `scatter_woods`, and `ScatterGrid` (`scatter_grid_build`, `scatter_grid_hit`: upright-cylinder hits round the wrapping
  world from the few buckets round a point, the same answer as `scatter_hit_scan` of every spot).
- `render3d/landdraw.h`: `landdraw_queue` (the visible tiles of a height map into a `Painter3`), `landdraw_tile` with a
  `LandTileStyle` callback filling a `LandTileLook`, `landdraw_project`, `landdraw_tile_look`, `landdraw_slope_light`,
  `landdraw_reach`, `landdraw_pack` / `unpack`, and on the ground `landdraw_ground_point`, `landdraw_ground_quad` (a
  shadow) and `landdraw_ground_marker` (an aim marker).
- `render3d/fog3d.h`: `fog3_linear(depth, start, end, floor)` (the orbit example's) and `fog3_linear_reach(depth, reach,
  start_share, end_share)` (Neon Skimmer's).
- `ui/blip.h` (`HudBlip`), `ui/minimap.h` (`minimap_place`, `_back`, `_cells` with a `MinimapCell` query, `_world`,
  `_corner`, `_blips`, `_frame`), `ui/radar.h` (`RadarStyle`, `radar_begin`, `radar_point`, `radar_segment`, `radar_blips`,
  `radar_marker`), `ui/reticle.h` (`ReticleStyle`, `reticle_progress`, `reticle_lead_point`, `reticle_brackets`,
  `reticle_lead`).

## 0.24 (2026-11-29): pieces that grew in one game
**Must:** nothing. A game made on 0.23 builds and plays the same: the new pieces are new files and new functions beside
the old ones, and nothing a game supplies or calls has changed (Neon Thicket's and Neon Bulwark's replay fingerprints and
Neon Skimmer's tests are as they were).

**May:** pieces that grew in one game, now the engine's, each tested in the new kit test `<id>.parts`
(`tests/test_parts.c`); docs/MAKING_A_GAME.md has a recipe for each.
- `physics/cellwall.h`: walls made of cells with hit points (Neon Bulwark's cover): built from rows of text, chipped by
  `cellwall_hit_box`, erased by `cellwall_erase_box` and `cellwall_erase_circle`, `cellwall_top_at`,
  `cellwall_covers_x`, growing back (`regen_time`), sliding (`cellwall_shift`). Cells are visited in a fixed order.
- `physics/shots2d.h`: a fixed pool of 2D shots (first free slot; `kind`, `user`, `last_hit`, `flags` for the game),
  drawn as a streak, a hot streak or a colour-aid arrow (Neon Bulwark's bullets).
- `physics/aim2d.h`: `aim2_x_at_y` and `aim2_arrival`, where and when a straight 2D flight reaches a height.
- `core/math.h`: `vec2_turn_towards`, a homing turn of at most an angle. `render3d/math3d.h`: `vec3_turn_towards`,
  `vec3_steer_keep_speed`, `vec3_steer_set_speed` (the orbit example's seekers and raiders, Neon Skimmer's seekers),
  each exactly the formula it replaces.
- `render/starfield.h`: Neon Bulwark's layered starfield (twinkle, warp streaks, shooting stars, comets, dust) with a
  `StarfieldStyle` and a `StarfieldView` the game owns.
- `render3d/sky3d.h`: hashed stars round a rolling 3D camera and dust in boxes round the eye (`sky3_sphere_point`).
- `render3d/chase3d.h`: a chase camera for a craft with a full orientation (`Chase3`, eased or rigid, blended between
  ticks).
- `render/atlas_clip.h`: a video clip from one atlas of frames (Neon Thicket's video loops): `atlas_clip_parse / _load`,
  `atlas_clip_frame_at`, half-texel cells, a crossfade.
- `systems/lineparse.h`: the pieces of a text-file reader (Neon Thicket's wave file): lines without `#` comments, words,
  comma items, whole and decimal numbers, keywords, the first mistake as "line N: ...".

**Changed in the example games:** `orbit/` draws its stars and dust with `render3d/sky3d.h`, follows the fighter with
`render3d/chase3d.h` (its World's camera is one `Chase3 cam` instead of four fields) and turns its seekers and raiders
with `render3d/math3d.h`'s steering: it plays exactly as before.

## 0.23 (2026-11-29): shared helpers
**Must:** nothing. A game made on 0.22 builds and plays the same: the example games' tests, Neon Thicket's and Neon
Bulwark's replay fingerprints and Neon Skimmer's tests are as they were. `Inventory` has two more fields (`capacity`,
`keep_in_hand`); a zeroed or cleared one behaves as before.

**Changed (no difference in what is drawn or played):** `parallax_hash01` is `core/hash.h`'s `hash_01` under its old name;
the engine's smoothsteps (title, ground ramps, parallax) call `smoothstepf`; the example games' menu backdrops are
`render/backdrop_lights.h` with their own style, and their HUDs use `hud_size`, `hud_bar` and `neon_ring_plain`. Every
moved sum is the original's, operation for operation: `tests/test_helpers.c` (`<id>.helpers`) checks most of them bit for
bit against a copy of the game code they came from.

**May**
- `core/hash.h`: `hash_01(a, b)` (the engine's and the example games' hash), `hash_mix_u32` / `hash_mix01` (Neon
  Bulwark's), `hash_lattice01(seed, salt, i, j)` (Neon Skimmer's).
- `core/noise.h`: value noise on a power-of-two grid that wraps: `noise_wrap_octave`, `noise_wrap`, `noise_wrap_fractal`,
  `noise_power_of_two_below` (Neon Skimmer's land noise, any grid size).
- `core/math.h`: `smoothstepf`, `approachf`, `ease_share(rate, dt)` (1 - e^(-rate dt)).
- `physics/wrap.h`: a world that wraps round: `wrap_floor`, `wrap_once`, `wrap_delta_round`, `wrap_delta_fmod` (right
  only above -1.5 widths), `wrap_near_round`, `wrap_shift_round`, `wrap_share`, `wrap_int_pow2`,
  `wrap_int_delta_pow2`, and the Vec3 forms `wrap_near_round_xz`, `wrap_shift_round_xz`.
- `render/neon.h`: `neon_ring`, `neon_ring_plain`, `neon_ngon`, `neon_arc` (a timer ring from the top), `neon_dome`.
  `render/color.h`: `color_lerp`.
- `ui/hud.h`: `hud_size(r, size, large_scale)`, `hud_size_scale`, `hud_grow`, and `hud_bar` with `HudBarStyle`.
- `ui/inventory.h`: `inventory_setup(inv, capacity, keep_in_hand)`, `inventory_set_capacity`, `inventory_capacity`,
  `inventory_cycle`, `inventory_selected_item`, `inventory_remove_selected`.
- `render/backdrop_lights.h`: the menus' drifting lights from a `BackdropLights` style: `backdrop_lights_draw`, or its
  parts `backdrop_lights_motes`, `_spores`, `_fireflies` with `backdrop_lights_time`; `backdrop_lights_defaults`.
- A game test must not be named `helpers` (the engine's new test, run for every game).

## 0.22 (2026-11-29): one README standard, one media tool
**Must:** nothing. A game made on 0.21 builds and plays the same; nothing it supplies or calls changed.

**May**
- **`docs/README_STANDARD.md`:** the layout every game's README follows (the sections in order, one hero clip, stills
  in tables with captions, controls and pitch copied from `ABOUT.md`, What's new from the game's changelog) and the
  engine README's variant. Recipe: MAKING_A_GAME.md, section 12.
- **`tools/capture_media.py`:** one media tool for every game, in place of each game's own `capture_media.sh`. A game
  lists its shots in `docs/media/shots.cfg` (stills, clips, side-by-side pairs, joined clips, each with its `NEON_`
  variables and save lines); the tool runs the game once per shot on a throwaway profile, several at once, and writes
  `docs/media/<game>-<shot>.jpg` (1280 wide) and `.webp` (800 wide, 30 fps; or MP4), checking each file. Stills are
  taken in game time now, so they are the same on every run. `tools/capture_media.py --check` reads a shots file
  without a game or a display; a game with `docs/media/shots.cfg` gets the test `<id>.shots`.
- **`-DNEON_MEDIA=ON`** (CMake, off by default): a Release build keeps the Debug scenes (`NEON_SCENE` and the rest,
  the game's `GAME_DEV_SCENE` hook) and the snapshot recorder, to record media at full speed without the sanitizers.
  `tools/release/package.sh` always builds with it off. In code, `NEON_DEV_SCENES` (`core/app.h`) marks what a
  Debug or media build compiles in.

**Changed:** `tools/capture_media.sh` (it named Neon Thicket's files and scenes) is gone. The example games' shots are
`docs/media/shots-<game>.cfg`. New test: `kit.capture_media` (`tests/check_capture_media.py`), which also runs in a game's
build of the engine.

## 0.21 (2026-11-29): the run's rules and screen shake
**Must:** nothing. A game made on 0.24 builds and plays the same; the example games moved to the pieces below and play
exactly as before (`<id>.run` replays a long script through a copy of the old code and through the new and compares every
value, floats bit for bit, and every event).

**May**
- **`systems/run.h`: the run's rules** that every game repeated in its `world.c`: `run_points` (points times the
  difficulty's multiplier, rounded half up), `run_lives_due` and `run_life_won` (an extra life every N points, up to a
  most), `RunCombo` with `run_combo_reset`, `run_combo_hit` (one more per quick hit), `run_combo_hit_table` (a level
  from a table of hit counts), `run_combo_tick` and `run_combo_break`, and `run_speed_percent` and `run_cheat_switch`.
  Nothing there emits an event: each call returns what changed, and the game emits its own, with its own snapshot.
- **`render/shake.h`: screen shake.** A `Shake` (trauma, and two style fields: `wobble`, `SHAKE_WOBBLE_SINE` or
  `SHAKE_WOBBLE_LAYERED`, and `floor_zero`) with `shake_add` (the cap passed in), `shake_decay`, `shake_amount` and
  `shake_offset` (for `camera_begin` or `renderer_set_offset`); `render3d/shake3d.h`: `shake_offset3`, the same as a
  move of a 3D eye.
- **`input_autofire`** (`input/input.h`): holds an action for the player, pressed on the tick it goes down or on every tick.
- A new engine test, `<id>.run`, built for every game: a game must not name a test of its own `run`.

## 0.20.4 (2026-11-29): kit.release_files on CMake 3.x
**Must:** nothing.

**Fixed:** the `kit.release_files` test failed on CMake 3.x (the GitHub build has 3.31), so every release build there
stopped at its tests: `release_files.cmake` used `if(IN_LIST)`, which a CMake 3.x script run allows only with a policy
the test did not set. It uses `list(FIND)` now, and the test sets the build's policies. Checked with CMake 3.31.6.

## 0.20.3 (2026-11-29): release files keep their paths
**Must:** nothing. A game made on 0.20.2 builds and plays the same, and a release file listed by its bare name
(`LICENSE`) lands at the top as before.

**Changed:** each entry of `NEON_GAME_RELEASE_FILES` keeps its path from the game's folder: `assets/LICENSE` lands at
`<release>/assets/LICENSE` (it used to land at the top as `LICENSE`, over the game's own). An entry may be a folder
(`assets/licenses`). An entry outside the game's folder, missing, or in the place of the release's own parts
(`README.md`, `VERSION`, `game/`, `lib/`, `licenses/`, the launcher) stops the configure with a message. The rule is
`tools/release/release_files.cmake`, tested by `kit.release_files`.

**May:** a game that installed its art's licences with rules of its own (Neon Skimmer, Neon Bulwark) can list them in
`NEON_GAME_RELEASE_FILES` instead.

## 0.20.2 (2026-11-29): a steadier release try
**Must:** nothing. A game made on 0.20.1 builds and plays the same.

**Fixed:** `tools/release/smoke.sh` starts Xvfb itself instead of through `xvfb-run`, whose own clean-up could fail
after the game had quit and replace the game's exit code with its own, failing a release that was right.

## 0.20.1 (2026-11-29): what a release tells the player
**Must:** nothing. A game made on 0.20 builds and plays the same.

**May**
- **`ABOUT.md`** beside a game's `game.cmake`: a paragraph about the game and its controls. A release's README (now
  `README.md`, from `tools/release/README.md`) starts with it, then says how to unpack and run the game, what the
  computer needs and what to install on each main distribution and version (Ubuntu, Mint, Debian, Fedora, Arch,
  openSUSE), what to do when it does not start, and where it keeps its files. `package.sh` also writes it beside the
  tarball as `<folder>.md`, and the GitHub workflow makes it the Release's notes.
- A tag with a suffix (`v1.0.0-alpha`, `v1.0.0-rc1`) is published as a pre-release. The example games here are
  published as one Release with four tarballs.

## 0.20 (2026-11-29): Linux releases
**Must:** nothing. A game made on 0.19.1 builds and plays the same: the example games' tests, Neon Thicket's and Neon
Bulwark's replay fingerprints and Neon Skimmer's tests are as they were.

**Changed:** a failed start exits with a code for its reason (10 to 16, `core/startup.h`) instead of 1, and says what
failed and what to try on stderr and in a message box. The program reads its command line: `--version`, `--check [N]`
(start, draw N frames, quit: exit code 0 means the computer runs it; unattended, like a snapshot run) and `--help`;
any other argument is refused with exit code 2. The shaders are compiled with `glslangValidator` where there is no
`glslc`.

**May**
- **A Linux release of the game:** `tools/release/package.sh <game folder>` makes the tarball (the program, its files,
  SDL 3, the licences, a launcher that checks the computer and explains a failure, a README); `smoke.sh` tries it.
  `.github/workflows/linux-release.yml` builds it on GitHub (Ubuntu 22.04: glibc 2.35 or newer), tries it on five
  distributions and attaches it to a tag's Release; a game calls it with a few lines (docs/MAKING_A_GAME.md, section 11).
- `NEON_GAME_VERSION` (the version `--version` prints and the release is named with; by default the top-level project's)
  and `NEON_GAME_RELEASE_FILES` (the game's files at the top of the release) in `game.cmake`.
- `cmake --install <build> --component <id> --prefix <folder>`: the game's program and files in `<folder>/game/`.

## 0.19.1 (2026-11-29): a mesh with no points, a wider gate
**Must:** nothing. A game made on 0.19 builds on 0.19.1 unchanged, and plays the same: the three example games' tests,
Neon Thicket's and Neon Bulwark's replay fingerprints and Neon Skimmer's tests are as they were.

**Fixed:** `mesh3_draw`, `mesh3_draw_oriented` and `mesh3_draw_oriented_roll` (`render3d/`) read the depth of a
mesh's first point to set the line width even when the mesh had no points, an uninitialised read. A mesh with no points
now draws nothing and reads nothing (`test_mesh_empty`).

**May**
- `tools/check_games.sh <build> [<before>]`: the example games and the games beside this folder that build on the engine,
  configured, built and tested in one build folder, with their replay fingerprints written and, given an earlier run,
  compared.
- The `tidy` target also analyses `src/render3d/`, and the headers of `render3d/` and `physics/`.

## 0.19 (2026-11-29): a bigger spreading grid
**Must:** nothing. A game made on 0.18 builds on 0.19 unchanged. A grid uses only its `w` x `h` cells, so a game's spread behaves as before.

**May:** `physics/spread.h`'s grid can be up to 256 x 256 cells (`SPREAD_MAX_W`, `SPREAD_MAX_H`; it was 128 x
128), for Neon Skimmer's lands of 256 x 256 tiles. A `Spread` is now about 128 KB: keep it in static memory, as
before.

## 0.18 (2026-11-29): marked high scores
**Must:** nothing. A game made on 0.17 builds on 0.18 unchanged, and its scores.cfg is read as before (an entry with no
mark has mark 0). Grown in Neon Skimmer.

**May**
- **A mark on a high-score entry** (`systems/scores.h`): `ScoreEntry.mark` (0..99, 0: none) is stored with each entry,
  as the fifth number of its line in scores.cfg. A game sets it by naming `GAME_SCORE_MARK(world)` in
  `game/game_info.h` (called when a run enters a table), and the high-score screen prints the game's word for it,
  smaller and dimmer, after the craft's name: `GAME_SCORE_MARK_WORD(mark)` returns the word, or NULL for none. One
  table can then hold runs played in different ways and still tell them apart (Neon Skimmer: ASSISTED, STEADY).

## 0.17 (2026-11-29): a campaign mode, records, the modes a game offers
**Must:** nothing. A game made on 0.16 builds on 0.17 unchanged: the three example games, Neon Thicket and Neon
Bulwark (the same replay fingerprints) and Neon Skimmer do. A game whose `game/modes.def` has its three lines offers
exactly the three modes it did. Grown for Neon Skimmer's campaign.

**May**
- **A fourth mode, `MODE_CAMPAIGN`** (`core/game_mode.h`): a chain of missions the game makes by hand. It is offered
  only by a game whose `game/modes.def` has a `GAME_MODE(CAMPAIGN, "...", "...")` line; what a mission is, how one is
  chosen and what is kept of it are the game's (its `world.c`). The engine gives it what every mode has: a choice on
  the launch screen, its own high-score tables per difficulty (`campaign_<difficulty>_<n>` in the score file), the
  `mode = campaign` filter for achievements and `NEON_MODE=campaign` for snapshot runs.
- **The modes a game offers:** `game_mode_offered(mode)` is true for a mode the game's list names (`MODE_CLASSIC`
  always); `game_mode_step(mode, delta)` gives the next offered one, wrapping round. The launch and high-score screens
  step with it, so a mode a game leaves out is never shown; a saved mode the game no longer offers starts Classic.
  `game_mode_name` gives the engine's own word for a mode the list leaves out, never NULL.
- **Records** (`systems/stats.h`): a game stat labelled `""` in `game/stats.def` is kept and saved in `stats.cfg`
  like the others but left off the stats screen (`stats_shown`): a game's own memory of what the player has done
  (a campaign's best score for each mission), counted from events, so a cheated run counts nothing.
- **`GAME_READ_STATS(world, stats)`** (`game/game_info.h`): an optional hook the engine calls after `world_start`
  at the start of every played game (never the demo), with the player's stats read-only, for rules that depend on what
  was done before (which missions are open). The rules stay a function of the World and the input: the hook puts what
  they need into the World.

## 0.16 (2026-11-29): drawing through a camera that rolls, and a 3D example game
**Must:** nothing. A game made on 0.15 builds on 0.16 unchanged: the example games, Neon Thicket and Neon Bulwark
(the same replay fingerprints) and Neon Skimmer do.

**May**
- **Clipping through a camera that rolls** (`render3d/clip3d.h`): `view3r_clip_segment`, `view3r_clip_triangle`,
  `view3r_line` and `view3r_triangle` are the `view3_` forms for a `View3R` (`render3d/orient3d.h`). Points are
  described from the rolled camera, so the near plane is still "ahead == near"; a point on it goes on the screen with
  `view3_project_camera(&view.base, ...)`. A game whose camera banks with its craft can now fly into big things (a
  station, a tunnel) and keep the part of each wall in front of the camera.
- **3D particles through a camera that rolls** (`render3d/particle3d.h`): `particle3_draw_roll`. Before, a rolled
  game had to draw its particles through the un-rolled `base`, where they land in the wrong place; add them to the
  painter with `&view.base` as before (its depths are exact).

**A new example game, `orbit/` (Neon Orbit, a working name)**, the engine's 3D example and the first in this
repository: a fighter that flies every way (yaw, pitch and roll, mouse-look) round a ring station in orbit round a gas
giant. It uses the rolling camera and the two additions above, oriented meshes with back-face culling, quaternions
(the fighter and tumbling rocks), 3D collisions (sliding along the station, swept shots, pushing rocks apart), aim3d
(raiders lead their shots; the target lock and its lead ring), the weapon rack, a spreading swarm on the ring's hull
(`physics/spread.h` on a torus: both edges wrap), the inventory (power cells carried to the dock), speech (the
station's radio), HUD anchors, the mouse wheel, analog triggers (thrust and brake), its own actions and settings,
`parallax_hash01` (stars and dust stored nowhere), and the menus' backdrop drawn in 3D. `cmake` builds it by default
(`NEON_GAMES` is now `sample;arena;rooms;orbit`).

## 0.15 (2026-11-28): scenery for side-view worlds
**Must:** nothing. A game made on 0.14 builds on 0.15 unchanged: the three example games, Neon Thicket and Neon
Bulwark (the same replay fingerprints) and Neon Skimmer do.

**May**
- **Parallax ridges** (`render/parallax.h`): a `ParallaxRidge` is a line of far hills or peaks across the screen,
  filled below, that follows a share of the camera's movement (`factor`: 0 stands still, 1 moves with the world). Its
  shape is a pure function of its seed and the camera's place (value noise in octaves; `jagged` turns rounded hills
  into peaks), so nothing is stored and it never shimmers. `parallax_ridge_draw(r, &ridge, camera_x)`, in screen
  coordinates, the farthest layer first; `parallax_ridge_at` gives the crest's height at a place.
- **`parallax_hash01(a, b)`:** the repeatable "random" number behind them, for scattering looks-only things over a
  world by slot number (trees, grass, rocks) without storing any.

**The arena example** shows both, with vectors only: a sky in two blended bands, a ringed planet, three ridges,
three kinds of tree (pine, broad, bare), bushes, rocks, grass that leans in the wind, and layers under the land
(`arena/game/scenery.c`). Its figure is an armoured trooper with two-bone limbs that bend at the knee and the elbow
(`figure_draw`, which replaces `stickman_draw`; the muzzle is where it was, so the rules are unchanged). Its view is
zoomed in (`camera_zoom = 1.3`), and its demo bot walks towards an enemy that is still far off.

## 0.14 (2026-11-28): the mouse wheel, aiming a falling shot, a weapon rack, a faster tidy
**Must:** nothing. A game made on 0.13 builds on 0.14 unchanged: the three example games, Neon Thicket and Neon
Bulwark (the same replay fingerprints) and Neon Skimmer do. Grown in Neon Skimmer, which had them game-side.

**May**
- **The mouse wheel** (`input/input.h`): `INPUT_MOUSE_WHEEL_UP` and `INPUT_MOUSE_WHEEL_DOWN` are two more mouse
  bindings (after the buttons; `INPUT_MOUSE_BINDINGS` counts them all). A notch presses the action bound to it for
  one tick, as a click would; it is never held. They go in `game/actions.def`'s mouse column, are rebound on the
  controls screen (turn the wheel when it asks), saved as `mouse_<name>` and shown as WHEEL UP / WHEEL DOWN.
  `Input.wheel` is the notches turned since the last tick (up positive, "natural" scrolling undone).
- **Aiming a falling shot** (`physics/aim3d.h`): `aim3_solution` gives the direction to fire a shot that falls
  (`Aim3Shot`: speed, gravity, life) and carries the shooter's velocity, so that it meets a moving target.
  `Aim3Lock` picks the candidate nearest the guns' line within a cone and a range, locks it after a time held, and
  solves for it each tick (`aim3_lock_update`); `aim3_fire_direction` turns a shot onto the solution by at most a
  given angle (none: the sight only).
- **A weapon rack** (`systems/rack.h`): up to `RACK_MAX` slots with rounds, a capacity, a level and an unlimited
  flag; one in hand; `rack_cycle` skips slots that cannot be used; `rack_spend` gives way to a fallback slot when
  the one in hand runs out. The bookkeeping only: what each weapon does is the game's.
- **A faster tidy:** the `tidy` target runs `NEON_TIDY_JOBS` clang-tidy processes side by side (default: the
  machine's threads less two), and still fails on any warning.

## 0.13 (2026-11-28): first person, any orientation, 3D collisions, drawing tests
**Must:** nothing. A game made on 0.12 builds on 0.13 unchanged: the three example games, Neon Thicket and Neon
Bulwark (the same replay fingerprints) and Neon Skimmer do. Everything below is new files and new functions beside the
old ones; `View3`, `view3_project`, `mesh3_draw` and `Mesh3Style` are as they were.

**May**
- **Near-plane clipping** (`render3d/clip3d.h`). A line, triangle or mesh that reaches past the camera no longer has
  to be dropped whole. `view3_clip_segment` (and `view3_clip_segment_world`) shorten a segment to end on the near
  plane. `view3_clip_triangle` cuts a triangle to 0, 3 or 4 corners, blending texture coordinates along the cut.
  `view3_line`, `view3_triangle` and `view3_textured_triangle` clip, project and draw in one call and return whether
  anything was drawn. `mesh3_draw_clipped` takes the parameters of `mesh3_draw`, draws the identical picture when the
  mesh is wholly in front, and draws the part in front where `mesh3_draw` draws nothing.
- **Turn things any way round** (`render3d/orient3d.h`, `render3d/mesh3d_oriented.h`). An orientation is a `Quat`
  (kept in the game's state: combined with `quat_mul`, kept at length 1 with `quat_normalise`, blended with
  `quat_slerp` or `quat_nlerp`) or a `Basis3` (its right, up and forward in the world, for drawing: `quat_to_basis`,
  `basis3_from_yaw_pitch_roll`, `basis3_orthonormalise`). Yaw and pitch mean what `view3_init`'s do (yaw 0 north, a
  quarter turn east, pitch positive looking down); roll is positive banking right. `View3R` is a camera that can roll
  (`view3r_init` from an eye and a basis, `view3r_init_angles`, `view3r_from_view3`, then `view3r_project`,
  `view3r_from_camera`, `view3r_depth`, `view3r_sphere_visible`); with roll 0 it sees what a `View3` sees, and its
  `base` can be passed wherever a `View3` is wanted (depths are exact). `mesh3_draw_oriented` (through a `View3`) and
  `mesh3_draw_oriented_roll` (through a `View3R`) draw a `Mesh3` turned by a basis, with a `Mesh3OrientedStyle` that
  wraps `Mesh3Style` and adds `cull_back` (faces turned away from the camera are left out: closed shapes whose faces
  are all clockwise seen from outside) and `light_one_side`.
- **Collide in 3D** (`physics/collide3d.h`): pure functions on `Vec3` and small value types (`Sphere3`, `Aabb3`,
  `Ray3`, `Capsule3`, `Cylinder3`, and a `Hit3` result with time, point and normal). Overlap tests (point, ball, box,
  capsule, upright cylinder), closest points (segment, box, cylinder), rays (ball, box by the slab method, capsule,
  triangle one- or two-sided, level ground `y = h`), a ball swept over one tick against a ball, a box or a capsule
  (time of first contact 0..1 and the contact normal), and push-out of a ball sunk into a ball, a box or a cylinder,
  with `collide3_slide` for sliding along walls. Touching counts, a start already inside is a hit at time 0,
  degenerate input (zero-length rays and segments, parallel rays, triangles with no area) has a documented answer, and
  nothing divides by zero or returns NaN.
- **A renderer for tests** (`render/renderer.h`). `renderer_begin_collect(&r, buffer, capacity)` prepares a Renderer
  with no window and no GPU that writes its vertices and draw runs into an array of the caller's (borrowed; nothing to
  release), so a game's test can call its own drawing code and check the result. `renderer_collected` returns the
  vertices; `renderer_vertex_bounds`, `renderer_run_first`, `renderer_run_vertices` and `renderer_run_uses` answer
  where, how many and with which texture; `renderer_test_texture` makes a Texture that counts as loaded without a
  GPU. `renderer_begin_frame`, `renderer_end_frame` and `renderer_shutdown` are safe on such a renderer, and
  `renderer_stats` counts what did not fit the array in `dropped`. A normal renderer is unchanged (two fields at the
  end of `Renderer`, zero by default); a test that zeroed a Renderer and set `vertices` by hand keeps working.

## 0.12 (2026-11-28): a benchmark, craft opened by achievements, and what the second port needed
**Must:** nothing. A game made on 0.11.1 builds on 0.12 unchanged: the three example games, Neon Thicket (its replay
fingerprint is the same) and Neon Skimmer do. Neon Bulwark, the second of the two games the engine grew from, now
builds on it from its own repository with its rules unchanged (the same replay fingerprint); everything below is
what it needed that another game could use too.

**May**
- **A benchmark** (`core/bench.h`): start any build with `NEON_BENCH=1` and the game measures itself (fullscreen,
  vsync off, a list of scenes, each warmed up and then timed) and logs, per scene, the frame time (average,
  percentiles, worst), the cost of update, draw and submit, and the peak vertices and draw runs.
  `NEON_BENCH_SECONDS=n` measures each scene for n seconds; `NEON_BENCH_WINDOW=1` stays in a window. It is
  unattended like a snapshot run: no input read, no player file written. A game with no list of its own gets the
  title, its demo, and the demo with glow off, CRT on, vector graphics and RENDER 1080P. Its own scenes are two
  hooks in `game/game_info.h`: `GAME_BENCH_SCENES` (a function returning its table of `BenchScene`: a name, a
  mode, a difficulty, a wave to skip to, picture options) and `GAME_BENCH_FRAME(world, scene, seconds)`, called
  once a frame for whatever keeps a scene heavy.
- **Craft opened by achievements:** `GAME_SHIP_ACHIEVEMENT(ship)` (a hook) names the achievement that opens a
  craft, or NULL; the craft is then earned as soon as that achievement is unlocked, besides the event way
  (`ship_unlocked_by`). `achievements_is_unlocked(a, id)` asks by name.
- **Helpers shared by a game's tests:** `NEON_GAME_TEST_SOURCES` in `game.cmake` lists files of the game's own
  that are linked into every one of its tests.
- **A tuning list in parts:** `game/tuning_list.h` may hold `#include "game/tuning_list_<part>.h"` lines; the
  bake reads the parts in place and the build watches `game/tuning_list*.h`. For a game whose list would pass the
  800-line limit.
- **A snapshot run's picture options** (Debug builds, with `NEON_SNAP`): `NEON_VECTORS=1`, `NEON_CRT=1` and
  `NEON_COLOUR_AID=1` show the scene with GRAPHICS = VECTOR, the CRT filter and the colour aid, whatever the saved
  settings say. Nothing is saved.
- `demo_label_y` may be anywhere on the screen (its range was the top 400 units).

**Fixed**
- The engine's own tests named two numbers every game had to have (`wave_intro_time`, `grid_line_width`) and
  expected the engine's shot sound from every game: they now take the first numbers of the list, whatever they are
  called, and leave the shot's sound to a game that picks its sounds itself (`GAME_SOUND_FOR_EVENT`).

## 0.11.2 (2026-11-28): limits that say so
**Must:** nothing.

**May:** `renderer_stats(r)` (`render/renderer.h`): the vertices and draw runs in the frame's batch so far, and how
many vertices were refused because it was full. A 3D scene of many outlined tiles can fill the 65536 vertices; what
is lost is what was drawn last, the nearest things, so a game can watch `dropped` in a Debug build.

**Fixed**
- The save file's text was built in 4096 bytes, enough for about 27 actions: a game whose `game/actions.def` listed
  more could not save its settings. The room is now worked out from the game's action and settings lists.
- `angle_delta` (`render3d/math3d.h`) never returned for a difference that was infinite or too large for a float
  to take a turn off: it gives 0 for those. Every other result is unchanged, bit for bit.
- `painter3_add` refuses a depth that is not a number (counted in `dropped`): a NaN in the list made the order of
  the whole sort undefined.

## 0.11.1 (2026-11-28): crowded menus
**Must:** nothing.

**May:** `Menu.text_size` (smaller words for close rows), `Menu.gap_after` / `Menu.gap` (a space after one row) and
`menu_row_y` (where a row is drawn).

**Fixed:** with many actions the controls screen's column headings ran into the DEVICE row and RESET DEFAULTS into
BACK: the words now shrink with the rows and the headings have their own space. The settings screen's words shrink
with its rows too.

## 0.11 (2026-11-28): a game's own settings, analog triggers, 3D particles, spreading grids
**Must:** nothing. A game made on 0.10 builds on 0.11 unchanged (the three example games and Neon Thicket do).

**May**
- **A game's own settings** in `game/settings.def` (systems/save.h has the format):
  `GAME_SETTING(ID, "save_name", "WORDS", count, default, "VALUE0|VALUE1|...")`, at most `SAVE_GAME_SETTINGS_MAX`
  (8). The settings screen shows them after RENDER, in the game's words or as a bar (`""`), with rows that tighten to
  fit; the save file keeps them as `game_<save_name>`; `Settings.game[GAME_SETTING_ID]` holds them, and the hook
  `GAME_APPLY_SETTINGS(world, values)` (game/game_info.h) receives them after every change and every start of a game.
  `save_game_settings`, `save_game_setting_name / label / count / default / word`. `NEON_SCENE=settings` opens
  the screen in a Debug build.
- **Analog triggers:** `input_amount(input, action)`, how far an action is pulled, 0..1. An action bound to a trigger
  gives the trigger's pull (even below the half way that makes it "down"); keys, buttons and the mouse give 1, and so
  does an action a bot or a test sets down by hand. (`Input.amount`.)
- **`render3d/particle3d.h`:** sparks, glows and smoke at points of a 3D world, in a caller-owned fixed pool with its
  own randomness, gravity, drag and an optional ground; drawn with shapes only (they share an atlas run), sorted with
  the scene through a Painter3 (`particles3_add_to_painter`, `particle3_draw`) or drawn over it. Ready-made:
  `particles3_explosion`, `particles3_exhaust`, `particles3_motes`.
- **`physics/spread.h`:** something spreading over a grid (a blight, fire, flood water): cells clear or taken,
  blocked cells, a seeded two-pass step, ages, clearing an area, wrapping or not. Moved from Neon Skimmer.

## 0.10 (2026-11-28): the game decides its controls
**Must:** nothing. A game made on 0.9 builds on 0.10 unchanged: without a list of its own it gets the engine's default
list, the same actions, keys, pad buttons, words and save names as before (`GAME_NO_JUMP` included). The three example
games and Neon Thicket pass unchanged, and Thicket's replay fingerprint is the same.

**May**
- **A game lists its own actions and axes** in `game/actions.def` (input/input.h has the format):
  `GAME_ACTION(ID, "save_name", "WORDS", flags, key1, key2, pad1, pad2, mouse)` and
  `GAME_AXIS(ID, NEGATIVE_ACTION, POSITIVE_ACTION, stick)`. The engine makes `ACTION_ID` and `AXIS_ID` from it, reads
  `Input.axis[AXIS_ID]` from the keys and sticks, and the controls screen shows the game's rows in the game's words. The
  first two axes are also `move_x` / `move_y`. The engine keeps only its own actions: pause, the fixed menu keys and
  the developer keys. Flags: `INPUT_ACTION_MOVES` (may share the menu directions' keys), `INPUT_ACTION_CONFIRMS` (also
  confirms in menus), `INPUT_ACTION_HIDDEN` (not on the controls screen), `INPUT_ACTION_FIXED` (not rebindable).
- **Mouse buttons are bindable** like keys and pad buttons (one per action; a third column on the keyboard page; saved
  as `mouse_<name>`). An action held by its mouse button never confirms in a menu (menus take clicks themselves).
- **The controls screen** is a table: the game's words, then KEY 1, KEY 2 and MOUSE (or BUTTON 1 and 2), with rows that
  fit however many actions the game lists. `NEON_SCENE=controls` (`NEON_CONTROLS_PAD=1`) opens it in a Debug build.
- `input_confirm_pressed`, `input_action_flags`, `input_action_save_name`, `input_axis_parts`, `input_bind_mouse`,
  `input_mouse_binding`, `input_mouse_name`.

**Fixed**
- **The controls screen could not be left** (BACK, Esc and the right mouse button saved but stayed): it now saves and
  goes back, in every game.

## 0.9 (2026-11-28): 3D games: pictures and mouse-look
**Must:** nothing. A game made on 0.8 builds on 0.9 unchanged (the three example games and Neon Thicket do).

**May**
- **Textured triangles** (`render/renderer.h`): `renderer_textured_triangle` stretches part of a picture over any screen
  triangle (affine mapping), so a 3D game can lay generated textures on its projected surfaces.
- **The atlas mode** (`renderer_set_atlas`): with one picture holding all of a scene's textures and a white area, flat
  shapes take their white from the atlas, so a depth-sorted scene of textured surfaces and neon lines stays in one
  draw run instead of switching texture at every step (a frame allows `RENDERER_MAX_RUNS` switches). Reset each frame.
- **Billboards** (`render3d/billboard.h`): `billboard3_draw` stands a picture (or part of an atlas) upright at a 3D
  point, facing the camera and scaled by distance: trees, posts, anything that looks the same from every side.
- **Mouse-look** (`input/input.h`): `Input.mouse_dx` / `mouse_dy`, how far the mouse moved since the last tick (from SDL's
  motion events), and `#define GAME_MOUSE_LOOK 1` in `game/game_info.h` to have the engine capture the pointer while the
  game is played (free in every menu, the pause screen and the demo).
- **The right stick:** `Input.look_x` / `look_y`, -1..1 past the dead zone.
- All of these came from Neon Skimmer, which draws its land, sea, blight and pads as textured tiles and its trees as
  billboards, and is flown with mouse-look.

## 0.8 (2026-11-28)
**Must:** nothing. A game made on 0.7 builds on 0.8 unchanged (the three example games and Neon Thicket do).

**May**
- **3D views** (`src/render3d/`), for a game that shows a world in perspective through the 2D renderer, drawn far to near as
  machines of the 1980s did, with no depth buffer. The parts came from Neon Skimmer, a game built on the engine to find
  what it lacks:
  - `render3d/math3d.h`: `Vec3` and its helpers (`vec3_add`, `vec3_sub`, `vec3_scale`, `vec3_dot`, `vec3_cross`,
    `vec3_length`, `vec3_normalise`, `vec3_lerp`) and `angle_delta` (the short way between two angles).
  - `render3d/view3d.h`: a perspective camera with a yaw and a pitch (`view3_init`): `view3_project` (a point to the
    screen), `view3_depth`, `view3_from_camera`, `view3_forward_flat`, `view3_right`, and `view3_sphere_visible` to skip
    what cannot show.
  - `render3d/painter3d.h`: a fixed list of things to draw with their depths (`painter3_add`), sorted far to near
    (`painter3_sort`); the game draws them in that order.
  - `render3d/mesh3d.h`: 3D vector shapes as data (points, lines, triangle faces with chosen outlined edges and palette
    slots), drawn turned, scaled and lit (`mesh3_draw`).
- **A new engine test program** per game, `<game>.render3d`.

## 0.7 (2026-11-28)
**Must:** nothing. A game made on 0.6 builds on 0.7 unchanged (the three example games do).

Everything here is what a full-size game needed to move onto the engine: Neon Thicket, the game the engine was first taken
from, now builds on it from its own repository with its rules unchanged (the same replay fingerprint).

**May**
- **Streamed and 4K art** (`render/art.h`): `GAME_ART_STREAMED(ID, "file", "4K file")` in `game/art.def` lists a big image that is
  kept on the GPU only while wanted (a worker thread decodes it; it fades in); `art_stream`, `art_fade_in`, `art_is_streamed`.
  A sprite with a file beside it in a `4k/` folder is swapped for that one when the scene is drawn bigger than 1080p.
- **Hooks:** functions of the game's own that the engine calls when `game/game_info.h` names them:
  `GAME_ART_WANTED` (the streamed images wanted now), `GAME_DAILY_SEED` (its own seed for a date), `GAME_DEMO_MODE`,
  `GAME_SHIP_STATS` (the launch screen's line about a craft), `GAME_ACHIEVEMENT_ICON`, and in Debug builds `GAME_DEV_KEYS`,
  `GAME_DEV_SCENE` and `GAME_DEV_HELP` with four spare cheat keys (`ACTION_DEV_GAME_1..4`: F2, F3, F5, F11).
- **A game with no jump:** `#define GAME_NO_JUMP 1`: SPACE (and pad A) fires, JUMP has no key and no row on the controls screen.
- **In `game.cmake`:** `NEON_GAME_GENERATED` (files the game's own build steps make), `NEON_GAME_ASSET_FOLDERS` (more folders
  of `assets/` to copy), `NEON_GAME_DEFINITIONS`, `NEON_GAME_TOOLS` (`tools/<name>.c`, built on request as
  `neon_<id>_<name>`), and `NEON_GAME_DIR` to name the game's own folder.
- **A game in its own repository** can build the engine from its own `CMakeLists.txt` with `add_subdirectory`
  (docs/MAKING_A_GAME.md).

## 0.6 (2026-11-28)
**Must** (the three example games show each one)
- **Modes and difficulties are the engine's.** Delete the game's `game/mode.h`, `mode.c`, `difficulty.h` and `difficulty.c` and take
  them out of `game.cmake`; include `core/game_mode.h` and `core/difficulty.h` instead. Supply `game/modes.def`: one
  `GAME_MODE(CLASSIC, "CLASSIC", "one line about it")` for each of the three modes. The functions and types keep their names.
- **The engine's numbers leave the game's tuning list.** The numbers the engine's own code reads (the layout of its menus and
  screens, the difficulty rows, the screen shake: 251 of them) are now in `src/core/tuning_kit_list.h`, with defaults in
  `src/core/tuning_kit.cfg`. Remove them from `game/tuning_list.h` (the build names each one still there), and from
  `data/tuning.cfg` every line whose value is the default; a line that stays is that game's own value and wins. From now on a
  new engine number needs no line in any game.

**May**
- **The engine's nouns:** `GAME_WORD_WAVE`, `GAME_WORD_WAVES` and `GAME_WORD_CRAFT` in `game/game_info.h` replace "WAVE" and
  "CRAFT" on the launch screen, the score tables, the name entry, the statistics and the unlock message (`core/words.h`).

- **A game's own sounds and music** (all optional; a game without them is unchanged):
  - `game/sfx.def`: `GAME_SFX(ID, "name", { design })` adds a sound to the synth; `GAME_SFX_IMPORTANT(ID)` keeps it from being
    dropped. `game/music.def`: `GAME_MUSIC(ID, "stem")` lists the tracks (without it there is one, `MUSIC_GAME`).
  - In `game/game_info.h`, `#define GAME_MUSIC_WANTED my_function` lets the game choose the track by what is happening, and
    `#define GAME_SOUND_FOR_EVENT my_function` lets it change or silence an event's sound by the event's value.
  - `tune.music_gain` has 16 columns, one per track.
- **A stat fed by several events:** `GAME_STAT_ALSO(ID, EVENT, amount)` in `game/stats.def`.

**Fixed**
- The pointer in a menu no longer takes the selection from the keys: after a key is used, and when a menu opens, it selects
  nothing until it has moved `MENU_MOUSE_WAKE` (24) units. A click always counts.

## 0.5 (2026-11-28)
**Must:** no code to change. **Every game behaves differently in one way:** the engine's menus (title, launch, pause, settings,
accessibility, controls) take the mouse: moving the pointer onto a row selects it, a left click confirms it, the right button
goes back. (0.6 keeps a resting pointer from fighting the keys.)

**May**
- **Things carried:** `ui/inventory.h`: a small list of the game's own item numbers (`inventory_add`, `inventory_remove`,
  `inventory_count_of`), and a row of slots placed by a HUD anchor (`inventory_slot_center`, `inventory_slot_at` for the mouse,
  `inventory_draw_slots`). The game draws each item in its slot.
- **Words over things:** `ui/speech.h`: a line a character says for a few seconds (`speech_say`, `speech_update`, `speech_draw`),
  and `label_draw` for the name of the thing under the pointer.
- **The mouse in a menu of your own:** `menu_set_area` before `menu_update`; `menu_row_at`.

## 0.4 (2026-11-28)
**Must:** nothing. A game made on 0.3 builds on 0.4 unchanged (the sample and the arena do).

**May**
- **Bigger tile maps:** a `Tilemap` may be up to 128 x 72 cells (it was 48 x 27), so a top-down world can be several screens
  big. It is 9 KB now: keep it in the World or `static`, not on the stack. `tilemap_draw_view` draws only the part a camera sees.
- **Changing a map:** `tilemap_blank`, `tilemap_get`, `tilemap_set`, `tilemap_cell_at`: a door opened, a wall dug through, a chest
  taken. A cell may hold any character; only '#' is solid.
- **Generated maps:** `physics/mapgen.h`: rooms joined by corridors, a pure function of a seed and a few sizes; the game is told
  where the rooms are (`map_generate`, `map_room_center`). Every room can be reached from every other.
- A `FlowField` is 18 KB: like the `Tilemap`, keep it in the World or `static`, never a local variable.
- **Finding the way:** `physics/flow.h`: for one target, the number of steps to it from every cell (`flow_build`), and the way to
  go from anywhere (`flow_direction`, `flow_steps`). For enemies that come round the walls, and for click-to-walk.

## 0.3 (2026-11-28)
**Must:** nothing. A game made on 0.2 builds on 0.3 unchanged (the sample and the rooms game do).

**May**
- **Worlds bigger than the screen:** `render/camera.h`: a view with a place and a zoom, that follows something, stays inside the
  world's edges, and converts between world and screen (`camera_begin` / `camera_end` round the world's drawing; the HUD after).
- **Land you can build:** `physics/ground.h` gains kinds of ground: `ground_water` (a pool: a body falls in and `Body.in_water`
  says so) and `ground_bridge`; `ground_kind_at`; `ground_init` for a ground of any spacing and place; `ground_shift` to slide its
  window along a long world; `ground_draw_styled` (colours for land, water and bridges, a rippling water line, only the part in
  view). `ground_flat`, `ground_raise` and `ground_draw` work as before. The window is now 257 points (it was 97).
- **Land made up as the game moves:** `physics/landgen.h`: chunks of flat land, hills, plateaus, pools and bridged pools, each a pure
  function of a seed and the chunk's number (walk away and come back: the same land); `land_fill`, `land_follow`,
  `land_chunk_feature`. The game sets how tall and wide things may be, and how often each comes.
- **Objects from basic blocks:** `physics/blocks.h`: solid boxes placed in the world (`blocks_add`, `blocks_remove`): bodies stand on
  them, bump their heads, are stopped by their sides (`blocks_collide`); shots are stopped (`blocks_on_path`). `render/shape.h`: a
  picture made of lines, boxes, fills, rings and triangles, written as a table (`shape_draw`).
- **The mouse:** `Input.mouse_x / mouse_y` in game units, `mouse_down`, `mouse_pressed`, `mouse_moved`, `mouse_seen`;
  `renderer_window_to_game`; `camera_to_world` turns it into a place in the world.
- **A HUD that can be moved:** `ui/hud.h`: nine anchors (corners, edges, centre); `hud_place`, `hud_text`. Keep the anchors in
  the tuning file and the HUD is rearranged without a rebuild of the code.

## 0.2 (2026-11-28)
**Must**
- **Images are listed, not coded.** Delete the game's `game/art.h` and `game/art.c`; add `game/art.def` with one
  `GAME_ART(ID, "assets/...png")` line for each image; include `"render/art.h"` where `"game/art.h"` was; take `game/art.c` out of
  `game.cmake`. The ids keep their names (`ART_<ID>`), and `art_get` / `art_dot` are unchanged. The ten achievement icons and the
  dot are the engine's now (optional files `assets/sprites/icon_<name>.png`).
- **`game.cmake` sets `NEON_GAME_ID`** (a short id: the game's folder in the build tree and the prefix of its test names). The
  game's executable, data and assets are in `<build>/<id>/`.
- **The engine builds every folder in `NEON_GAMES`** (it was one folder, `NEON_GAME_DIR`).
- **Default keys:** Left Ctrl fires (it was Space), Space is the new JUMP action; gamepad: X fires, A jumps. A game's HOW TO PLAY
  text must say so. Players' saved bindings are kept.

**May**
- `NEON_GAME_NEEDS_KIT` in `game.cmake`: the oldest engine the game builds with.
- `physics/ground.h`: land as a height map, bodies with gravity, slopes, jumps.
- `physics/tilemap.h`: rooms of cells written as text, walls, sliding, line of sight.
- `core/math.h`: `segment_point_distance` (did a fast shot pass through that?).
- `render/art.h`: `art_strip_frame` and `art_strip_draw` for an animated image (frames side by side); `art_path`.
- `ACTION_JUMP` (`input_pressed(in, ACTION_JUMP)`); in menus it confirms, like FIRE.
- A snapshot run (`NEON_SNAP`) reads no keyboard or gamepad and writes no player files.

## 0.1 (2026-11-28)
The first version a game could be built on: the engine in `src/`, a game in its own folder with `game.cmake`, `game/`, `data/`,
`tests/`; the manifest `game_info.h`, `tuning_list.h`, `events.def`, `stats.def`, `sounds.def`; the contract in `ARCHITECTURE.md`.
