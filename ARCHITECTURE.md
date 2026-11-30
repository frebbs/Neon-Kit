# Architecture

How the code is laid out and how a game plugs into the kit. [docs/MAKING_A_GAME.md](docs/MAKING_A_GAME.md) is the step-by-step
guide to starting a game (its chapters are in `docs/guide/`); [docs/reference/](docs/reference/README.md) lists every public
header, one page a layer; [PLAN.md](PLAN.md) has the milestones; [docs/IMPORT.md](docs/IMPORT.md) says where the code came from.

## Diagrams
Pictures of this page, in Mermaid (shown as diagrams on GitLab and GitHub, plain text to read anywhere):
[docs/diagrams/](docs/diagrams/README.md) has [the layers](docs/diagrams/layers.md), [the parts](docs/diagrams/parts.md),
[a game and the engine](docs/diagrams/contract.md), [one tick](docs/diagrams/tick.md), [one frame](docs/diagrams/frame.md),
[the three drawing paths](docs/diagrams/drawing-paths.md) and [making a new game](docs/diagrams/new-game.md).

## Two parts
| Part | Where | What |
|---|---|---|
| **The kit** | `src/`, `tools/`, `tests/`, `assets/shaders/` | Everything the games share. It names no game, and the words its screens print come from the game: a test (`kit.words`, `tools/check_words.py`) keeps game words out of its strings. Its nouns for a stage and for what the player chooses default to WAVE and CRAFT; a game replaces them (`core/words.h`). |
| **A game** | its own folder; here `sample/`, `arena/`, `rooms/`, `orbit/` and `halls/` | Its rules, drawing, lists, data and tests. |

The kit is **compiled together with one game**. The game supplies its lists as header files that the kit includes, so there is
no ready-made kit library, only "the kit built for this game". CMake's `NEON_GAMES` lists the game folders to build (default
`sample;arena;rooms`); each gets its own copy of the engine (`neon_core_<id>`), its executable and tests, and everything it needs at
run time in `<build>/<id>/`. Another game is added with `-DNEON_GAMES="sample;/path/to/mygame"`.

| Game | What it is |
|---|---|
| `sample/` | The template and the engine's test bed: a ship, drifting pods, waves, lives, a combo. It uses every part of the contract, so it stays as it is. |
| `arena/` | **Side view with gravity, scrolling.** An armoured figure (limbs that bend at the knee and the elbow) walks, jumps and fires through a world generated as he goes: hills, plateaus, pools, bridges, crates to break, platforms. Behind it, vectors only: a sky, a planet, three ridges of far hills in parallax, trees, bushes, rocks and grass placed by a hash of where they stand (`game/scenery.c`). The camera follows; the mouse aims; walkers and flyers come in waves; pickups give timed weapons. The game being built on the engine. |
| `orbit/` | **3D, every way up.** A fighter flies with yaw, pitch and roll (mouse-look, a camera that rolls with it) round a ring station in orbit round a gas giant. Raiders hunt it and lead their shots; bombers dive at the ring and seed a swarm that spreads over the hull, a torus whose grid wraps both ways; mines arm when it comes near; rocks tumble and break. Shooting the swarm off, or flying power cells from broken rocks through the dock in the station's hub, cleans the hull. A weapon rack, a target lock with a lead ring, a radar, the station's radio; walls clipped at the camera when it flies into the dock. The engine's 3D example. |
| `halls/` | **3D, first person, on foot.** A short walk through brush rooms and a courtyard: a door locked with a red key that lies in a side alcove, health and ammo, explosive barrels in a row, walkers (a shambling humanoid and a hound) that wander until they see the player and then find their way round walls by the walking map, trees, bushes, rocks, lamp posts and an arch under the sky; Quake's movement, mouse-look, a hitscan gun; lit by the engine's depth-buffered pass. The engine's example of the 3D world kit: nearly all of it is `render3d/props3d.h`, `systems/doors3d.h`, `pickups3d.h`, `hazards3d.h`, `walker3d.h`, `nav3d.h` and `physics/pmove3d.h`. |
| `rooms/` | **Top-down.** CLASSIC: three hand-made rooms, one screen each. ENDLESS and DAILY: a generated map of rooms and corridors several screens big, a camera, chests to open, one of them locked with a key to find, carry and use; the hero says what he finds. Crawlers find the way round the walls; the mouse turns the hero, a click walks him there, the right button fires. |

`sample/` is the **fixed shooter** of the five, `orbit/` the one in 3D that flies, and `halls/` the one that walks in first person. Together they cover the kinds of arcade game the engine is meant for.

## The kit's layers (`src/`)
| Folder | Job |
|---|---|
| `render` | SDL_GPU renderer, post-effects (bloom, CRT), shaders, textures, the GPU ledger (`gpu_ledger.h`: every GPU object made and released through `gpu_create_...` / `gpu_release_...`, counted by kind and tag, alive, peak, made in the last frame; the leak check at shutdown), `gpu_staging.h` (a transfer buffer kept for uploads, cycled: a steady frame makes no GPU object), the vector font, neon lines and circles of straight pieces (`neon.h`: `neon_ring`, `neon_ngon`, `neon_arc`, `neon_dome`, each keeping the angle sums of the game it came from), the particle pool; `shake.h`: screen shake from "trauma" (`Shake`: knocks add it, each tick fades it, `shake_offset` gives the offset for `camera_begin` or `renderer_set_offset`; two wobbles and an optional floor as style fields, the cap passed in); `color.h`: `color_lerp`; `backdrop_lights.h`: the menus' drifting motes, fireflies and spores, pure functions of the clock, drawn from a style a game fills; `art.h`: a game's images by id, with animation strips; `camera.h`: a view onto a world bigger than the screen (follow, clamp, zoom, world to screen and back); `shape.h`: pictures made of lines, boxes and rings; `parallax.h`: ridges of far hills from a seed that slide slower than the world, and the repeatable hash for scattering looks-only things; `starfield.h`: a flat sky of star layers streaming past with twinkle, warp streaks, shooting stars, comets and dust, all from hashes (a style and a view the game owns); `atlas_clip.h`: a video clip played from one atlas of frames (its grid file, the frame for a time, half-texel cell coordinates, a crossfade between frames); textured triangles and the atlas mode (`renderer.h`) for pictures on 3D surfaces; `renderer_collect.c`: the renderer's collecting mode for headless tests (`renderer_begin_collect`: vertices and runs go into a caller-owned array, no GPU) and the helpers that inspect a batch (bounds, run sizes, run textures, a GPU-free test texture) |
| `render3d` | 3D views drawn through the 2D renderer: `math3d.h` (Vec3), `view3d.h` (a perspective camera with yaw and pitch: project, depth, culling), `painter3d.h` (a list of things to draw, sorted far to near, since there is no depth buffer), `mesh3d.h` (3D vector shapes as data, turned, scaled and lit), `billboard.h` (upright pictures facing the camera, `billboard3_draw_roll` through a camera that rolls; like `view3_textured_triangle` and the atlas mode, deprecated for 3D games since 0.32: vector shapes and meshes instead), `particle3d.h` (sparks, glows and smoke in the world, sorted with the scene), `clip3d.h` (near-plane clipping: a segment or triangle cut where it passes the camera, texture coordinates carried through, with `view3_line`, `view3_triangle`, `view3_textured_triangle` and the opt-in `mesh3_draw_clipped`, so a first-person view has no holes), `orient3d.h` (full orientation: a quaternion and a right / up / forward basis with yaw, pitch and roll, and `View3R`, a camera that can roll, beside `View3`; clipping, particles and billboards have `view3r_` / `_roll` forms for it), `mesh3d_oriented.h` (a `Mesh3` turned by a basis through either camera, with optional back-face culling), `shake3d.h` (the screen shake as a move of the camera's eye along its right and up), `fog3d.h` (depth fog: `fog3_linear` with a floor, `fog3_linear_reach` by shares of the reach), `landdraw.h` (a `physics/heightmap.h` land drawn through a `View3`: the visible tiles queued into a `Painter3` at their unwrapped places, one tile drawn in the look a game's callback gives, a shadow and an aim marker laid on the ground), `sky3d.h` (hashed stars all round a `View3R`, an even point on a sphere, dust in boxes round the eye), `chase3d.h` (a camera that eases after a craft with a full orientation, or sits rigid in it, blended between ticks); `math3d.h` also turns a direction or a velocity towards a target (`vec3_turn_towards`, `vec3_steer_keep_speed`, `vec3_steer_set_speed`). Optional: a 2D game never includes them. The batch they all draw into has a fixed size: `renderer_stats` (`render/renderer.h`) says how full a frame is and how much it had to drop |
| `input` | keyboard, gamepad and mouse; actions, rebinding; the mouse's motion per tick and a captured pointer for mouse-look (`GAME_MOUSE_LOOK`), the right stick; game-defined actions and axes; how far a trigger is pulled (`input_amount`); the mouse wheel as bindings and `Input.wheel`; `input_autofire`: an action held for the player (Settings > Accessibility), pressed on the tick it goes down or on every tick |
| `physics` | world building that knows no game. `ground.h`: land as a height map with gravity, slopes, jumps, water and bridges, in a window that slides along a long world. `landgen.h`: land generated chunk by chunk from a seed. `blocks.h`: solid boxes to make objects from. `tilemap.h`: maps of cells with walls, sliding, line of sight and room for a body to walk straight, that a game can change. `mapgen.h`: rooms and corridors generated from a seed. `flow.h`: the way to a target from every cell, round the walls (a breadth-first search), for a point or a square body that it keeps off a maze's corners. `spread.h`: something spreading from cell to cell (a blight, fire). `aim3d.h`: aiming a falling shot at a moving target, and a target lock. `aim2d.h`: where a straight 2D flight reaches a height. `cellwall.h`: walls of cells with hit points, chipped by box hits, erased by boxes and blasts, growing back, sliding. `shots2d.h`: a fixed pool of 2D shots (first free slot) drawn as streaks, hot streaks or colour-aid arrows. `wrap.h`: a world that wraps round (a torus): a place put back inside, the short way from a to b, the copy nearest a point, in each of the float forms the games use, and for grid cells. `heightmap.h`: a wrapping height map of up to 256 x 256 corners from a seed (fractal noise stretched and shaped, a sea level, a flat home pad and outposts on dry land), with the height under a point, sea, pad and near-pad questions. `scatter.h`: props scattered over a height map by a density noise (not in the sea, on steep ground, by pads or where a game's callback says), into a caller-owned array, and a coarse grid so a hit test looks only at the spots round a point (upright cylinders, wrapping). `collide3d.h`: 3D collision questions (overlap, closest point, ray, swept ball and push-out for balls, axis-aligned boxes, capsules, triangles, level ground and upright cylinders), with no state, no drawing and no allocation. Pure functions of their arguments: the game passes its own numbers |
| `audio` | mixer, WAV and OGG music with a loader thread, the synth, event to sound |
| `ui` | menus (keys, gamepad and mouse) and toasts; `theme.h`: the colours of the screens round the game by role (`UiTheme`, `ui_theme()`), changed by a game's `GAME_UI_THEME`; `hud.h`: nine anchors for putting HUD items on the screen's corners and edges, the large HUD's sizes (`hud_size`, `hud_grow`) and a framed bar for a share (`hud_bar`, `HudBarStyle`, with an optional low blink that respects REDUCE FLASHING); `inventory.h`: things carried and the row of slots that shows them, with a capacity and, optionally, one always in hand to cycle through and use; `speech.h`: a line of words over a character, a name under the pointer; `blip.h`: `HudBlip` (a world place, a colour, a size) for `minimap.h` (the whole wrapping world in a HUD corner: a block query, grid corners, world places, blips, a frame) and `radar.h` (centred on a craft in its own axes, blips clamped to the rim with a stalk for height, segments of the world); `reticle.h`: the target-lock sight (brackets closing in, the locked colour and word, the lead ring) for an `Aim3Lock`; `perf_overlay.h`: the performance overlay (F12 or SETTINGS: PERFORMANCE, every build: fps, average and p99 frame, CPU, swapchain and pacer waits, the depth pass's counts, a frame-time graph, the game's own lines) |
| `core` | the App and main loop, the event bus, RNG, paths, tuning, snapshots, `heapcount.h` (SDL's allocations counted, installed first in `main`: allocations a frame, blocks alive, RSS, VRAM), `sort.h` (`sort_array`: a heapsort that never allocates), the soak run (`bench_soak.c`: `NEON_BENCH_SOAK`, STABLE / GROWING / CHURNING), Debug scenes (also in a Release build configured with `-DNEON_MEDIA=ON`: `NEON_DEV_SCENES`, `core/app.h`), the benchmark (`bench.h`: `NEON_BENCH=1`; CPU or GPU bound from the swapchain wait and frame fences, `NEON_BENCH_GPU=1` for the GPU's own ms through `render/renderer_timing.c`, the depth pass's peaks through `renderer_report_pass`, its culling counts through `renderer_report_cull`, `NEON_BENCH_PARTS=1` for each part's share of the frame); `startup.h`: the command line (`--version`, `--check`) and a plain message, a dialog and an exit code for the step of the start that failed; `math.h` (vectors, boxes, the distance from a point to a segment for fast shots, `vec2_turn_towards` for a homing turn, `smoothstepf`, `approachf`, `ease_share`); `hash.h`: repeatable "random" numbers from whole numbers (the engine's `hash_01`, and the two other hashes the games were built with); `noise.h`: smooth value noise in octaves on a power-of-two grid that wraps; `pacing.h`: the player's frame-rate cap and vsync (the present mode, a deadline timer that does not drift, the frame snapped to whole ticks, nothing drawn while the window is hidden, a lower cap unfocused; off in an unattended run) |
| `systems` | save file (with a game's own settings), key-value files, score tables, achievements, stats; `rack.h`: a rack of weapons with ammo and levels; `worldchanges.h`: what the player changed in a world made from a seed (a chunk, a thing's number in it, its new state; sorted, a fixed 4096, forgetting the farthest, the oldest or nothing when full: the arena's broken crates); `lineparse.h`: the pieces of a reader for a game's own text files (lines without comments, words, comma items, whole and decimal numbers, keywords, the first mistake with its line); `run.h`: the run's rules every arcade game repeats (points times the difficulty, rounded; an extra life every N points up to a most; the combo, one more per quick hit or by a table of hits; a slowed or cheated run stays marked), which return what changed so the game emits its own events |
| `states` | the screens: title, launch, play, pause, settings, accessibility, controls, achievements, high scores, name entry, demo, how to play |

`physics` also has a 3D brush world, for a first-person game made of solid blocks (moved in from Neon FPV; recipe:
docs/guide/3d-solids-and-movement.md): `brush3d.h` (convex solids of planes, their faces, points inside, Quake-style box
traces, with the axis bevels and the edge bevels a cut finds, so a box slides past a slanted edge as close as it can), `mover3d.h` (brushes moved by an offset, traced by shifting the move back, with hit numbers of their own: doors,
lifts, without their rules), `brushgrid3d.h` (a grid so a trace tests only the brushes near its move, same results) and
`pmove3d.h` (Quake's player movement through a trace callback, its numbers in a `PmoveTuning`).

A layer includes only layers above it in this table, plus the game's contract headers. `core` is two things: its base (`math.h`, `rng`, `hash.h`, `noise`, `config.h`, `paths`, `tuning`, `events`, `startup`, `words.h`) sits under `render`, included by every layer, and the App (`app`, `app_dev.c`, `bench`, `snap`) sits over `states`: it holds the renderer, the input, the audio, the save, the scores and the screen stack, and the screens include it in turn ([the layers diagram](docs/diagrams/layers.md)). Two exceptions: `render3d/landdraw.h` reads `physics/heightmap.h`, the land it draws (`physics` itself uses only `render3d/math3d.h` from `render3d`), and `core/tuning.c` reads its file with `systems/kvfile.h`.

**The walking map (`systems/nav3d.h`, `nav3d.c`, `nav3d_flow.c`):** a map of where a box-shaped body can stand and
step in a 3D world (columns of nodes at several heights, links by step and drop, forbidden spots and barriers left out,
edge costs), built from the world through the game's callbacks (`Nav3dWorld`: a box trace, the floors under a point,
optionally a forbidden test, a block's area and barrier boxes) and the game's numbers (`Nav3dConfig`), whole or a few
blocks a tick; six kept flow fields searched only as far as needed and resumed under a per-tick budget, and a
straight-walk check. Plain fixed-size data owned by the caller; it knows no game's level or tuning. Recipe:
[docs/guide/3d-walkers-nav.md](docs/guide/3d-walkers-nav.md); tested headless by `<id>.nav3d` (a tiny world of boxes).

**The lit 3D pass (`render3d`, beside the painter's).** `depth3d.h`: a depth-buffered pass of its own on the frame's command
buffer (reversed infinite depth, 4x MSAA, per-pixel sun, ambient, and many point and spot lights clustered by `depth3d_lights.c`, fog, patterns, sun shadows in two
cascades from `depth3d_shadow.c`, triplanar detail pictures from `depth3d_detail.c`, see-through and veils), drawn into the
scene as one HDR picture so bloom and tone mapping apply; a collecting mode and pure camera, projection and sun maths for
headless tests; `Depth3Look` holds what the shaders draw with (the patterns' sizes and colours, the sky's, the clouds'),
the engine's values by `depth3_look_default`, a game's own by `depth3_set_look`. `shape3d.h`: posed solids for it
(`Frame3`, boxes, tapers, prisms, spikes, quads and streaks facing the eye, soft veils). It reaches the renderer only through
`renderer_gpu`, `renderer_frame_commands`, `renderer_scene_width` and `renderer_is_collecting` (`render/renderer.h`, for any
game's own pass), and loads its pictures with `render/texture_array.h` (files to one array texture, mipmaps on the CPU, a
flat layer for a missing file). Its shaders are the engine's `kit_depth3d.*` and `kit_shadow3d.*`; a game's own shader may
not be named `kit_...`, and the engine's shaders are copied beside each game by name. Optional: a game that never calls
`depth3_init` pays nothing. Guide: docs/guide/3d-lit-pass.md.
**Geometry kept on the GPU, beside the streamed vertices.** `depth3d_mesh.h`: retained meshes (a GPU vertex buffer each,
made once) drawn as instances, one instanced draw per mesh in the main and the shadow pass, from a fixed per-frame instance
list; made lazily by the first mesh, so a game without meshes pays nothing. `depth3d_terrain.h`: ground kept on the GPU,
a wrapping height field (a float texture with a level per ring size) drawn as nested rings of one fixed grid round the eye
(geometry clipmaps: snapped, morphing at their edges), heights and normals read in the vertex shader; its CPU side
(levels, rings, the vertex arithmetic) in `depth3d_terrain.c`, the GPU side in `depth3d_terrain_gpu.c`. `depth3d_water.h`: a sea
round the eye on the ground's rings and index lists, its Gerstner waves placed in the vertex shader and shaded per pixel,
drawn blended last in the main pass (never in the shadow pass); the same waves on the CPU for the rules
(`depth3_water_height_at`, `_normal_at`) in `depth3d_water.c`, the GPU side in `depth3d_water_gpu.c`. The files of the pass share their uniform
blocks, pipeline makers and the hooks `depth3_end` calls through the private `depth3d_internal.h`.

**The 3D world kit (`render3d/props3d.h`; `systems/doors3d.h`, `pickups3d.h`, `hazards3d.h`, `walker3d.h`).** Ready-made
things for a 3D game, each look from a params struct with an engine default (`props3_*_default`) and the caller's colours,
each shape from a seed (`props3_hash01`): trees (broadleaf, pine, palm, dead), bush, grass, mushroom, rock, crate,
barrel (plain and hazard-striped), wall panel, pillar, arch, door slab, keycard, health and ammo boxes, a lamp post that
returns its light, and two posed rigs (a humanoid and a quadruped; walk, attack, hurt and dead poses that mix; the
`props3_humanoid_limbs` / `props3_quadruped_limbs` forms hand back every part's frame, so a game hangs its own things on a
limb, and with no Depth3 only work the frames out), drawn
with `shape3d.h` into a Depth3 (`props3d.c`: the plants and rocks and the shared pieces in `props3d_parts.h`;
`props3d_build.c`; `props3d_rig.c`). Their rules are pure, fixed pools with events out: doors as movers that open for
a body that may pass (keys as a small bit set, `Keys3`), wait, never close on a body (a box list), and answer the walking
map's barrier question; a pickup pool with a collect test and a callback for whether a body wants it; explosive barrels
whose fuses and chain blasts do not depend on the pool's order, damage by falloff through a callback, solid in traces;
and a walker (idle, wander, chase, attack, hurt, dead) moved by `pmove3d.h` through the game's trace, finding its way on
a `nav3d.h` map, its numbers per kind in a `Walker3Config`, its randomness its own. Generalised from Neon FPV; guide:
[docs/guide/3d-world-kit.md](docs/guide/3d-world-kit.md); the example: `halls/`. The four event lists become a game's
events through a table (`systems/events3d.h`, decided 2026-11-29: every first-person game wrote the same four loops):
one `Events3Row` a kit event (system, kind, a type or `EVENTS3_ANY`) gives the game's event, its value and an optional
act (the game's rule, run first; it may change the value); `events3_doors` / `_pickups` / `_hazards` / `_walkers`
read a list once after its tick. Used by `halls/` and `starters/depth`; test `<id>.events3d`.

## Parts
The layers say what a file does; the **parts** say which kind of game needs it. Each part is a source list in
`CMakeLists.txt` (`NEON_KIT_PART_CORE`, `_2D`, `_3D`, `_FPS`), not a folder: a header keeps its path whatever its part.
Every game is still compiled with all four (`NEON_KIT_SOURCES` is their union; the linker leaves out what a game never
calls). A part includes only the headers of the parts it needs: `kit.parts` (`tools/check_parts.py`) reads the lists and
every `#include` in `src/`, fails on a file in no list or in two, and on an include across the lines, unless the pair is
one of its written exceptions, each with its reason. `tools/check_parts.py --list` prints each header's part
(`core/app.h core`), one per line.

| Part | Folders and files | Needs | Who needs it | Starter kind |
|---|---|---|---|---|
| **core** | `core/`, `input/`, `audio/`, `states/`, `main.c`; `systems/` kvfile, save, rack, run, achievements, stats, scores, lineparse; `ui/` menu, toast, theme, hud, inventory, speech; `render/` shader, texture, renderer (and renderer_collect), postfx, gpu_ledger, gpu_staging, neon, font, art, shake, backdrop_lights, particle, color.h; `physics/wrap.h`, `render3d/math3d.h` (the `Vec3` maths: header only, needing only `core/math.h`, and `wrap.h`'s two `Vec3` forms use it) | nothing | every game | all three |
| **2d** | `physics/` ground, landgen, blocks, tilemap, flow, mapgen, spread, cellwall, shots2d, aim2d.h; `render/` camera, shape, parallax, starfield, atlas_clip | core | side views, top-down rooms, fixed shooters (`sample`, `arena`, `rooms`) | 2d: core + 2d |
| **3d** | `render3d/` view3d, painter3d, mesh3d, billboard, clip3d, particle3d, orient3d, mesh3d_oriented, sky3d, chase3d, landdraw, fog3d.h, shake3d.h; `physics/` aim3d, collide3d, heightmap, scatter; `ui/` minimap, radar, reticle, blip.h | core | any game drawn in perspective (`orbit`, and `halls` with fps) | projected: core + 3d |
| **fps** (the first-person kit) | `render3d/` depth3d, depth3d_shadow, depth3d_detail, depth3d_mesh, depth3d_terrain (and depth3d_terrain_gpu, depth3d_internal.h, depth3d_terrain_internal.h), depth3d_water (and depth3d_water_gpu, depth3d_water_internal.h), shape3d, props3d (and props3d_build, props3d_rig, props3d_parts.h); `render/texture_array` (only the lit pass loads array textures); `physics/` brush3d, mover3d, brushgrid3d, pmove3d; `systems/` nav3d (and nav3d_flow), doors3d, pickups3d, hazards3d, walker3d, events3d | core, 3d | first-person games walking through a lit world (`halls`) | depth: core + 3d + fps |

No include crosses the lines: the list of written exceptions in `tools/check_parts.py` is empty since 2026-11-29
(TD-026), and stays so (a new crossing is cured by moving the function, [docs/RESTRUCTURE_PLAN.md](docs/RESTRUCTURE_PLAN.md)).
The two it held were cured so: `render3d/math3d.h` is in core's list (the part is the list's, not the folder's), so
`physics/wrap.h` (core) includes core; `render3d/sky3d.c` scatters its stars by `core/hash.h`'s `hash_01` (the same
numbers `render/parallax.h`'s `parallax_hash01` gives, so the sky is unchanged). (The landdraw exception of the layers
above is no exception here: `landdraw` and `heightmap` are both in 3d.)

## A game's folder
```
sample/
  game.cmake          its id, its executable's name, its source list, its tests (and helpers they share: NEON_GAME_TEST_SOURCES), the engine version it needs; optionally its own shaders (NEON_GAME_SHADERS) and NEON_GAME_TIDY_TESTS (clang-tidy reads its tests)
  game/               its code and its manifest (below)
  data/tuning.cfg     every tuned number (baked into the build)
  data/achievements.txt
  assets/             sprites, backgrounds, music, sfx (optional: the example games ship none and draw vectors)
  tests/              its own tests (they link the kit's tests/test_common.c)
```

## The contract: what a game must supply
**Manifest (lists the kit includes, "X-macros"):**
| File | Gives the kit |
|---|---|
| `game/game_info.h` | the game's name, window title and save folder |
| `game/tuning_list.h` | the name, range and meaning of every one of the game's tuned numbers (the engine's own are in `core/tuning_kit_list.h`); a long list may be split into `game/tuning_list_<part>.h` files it includes |
| `game/events.def` | the game's own events, after the kit's ten (`core/events.h`) |
| `game/stats.def` | the game's own lifetime stats, after the kit's (`systems/stats.h`) |
| `game/sounds.def` | which sound each of its events plays |
| `game/art.def` | its images, one `GAME_ART(ID, "path")` line each, all optional: the engine (`render/art.h`) loads those whose files exist and `art_get` returns NULL for the rest, so everything has a vector shape |

**Headers and functions the kit calls:**
| Header | The kit uses |
|---|---|
| `game/world.h` | `World`, `GameSetup`, `WorldPhase` (`PHASE_PLAYING`, `PHASE_GAME_OVER`); `world_start / update / draw`, `world_hiscore_counts`, `world_set_speed`, `world_music_intensity`, `world_apply_autofire`, `world_cheat_set_immortal / skip_wave / clear_wave`; the fields marked "kit" in the sample's `world.h` |
| `game/demo_bot.h` | `demo_bot_input`: the scripted player of the attract mode |
| `game/backdrop.h` | `backdrop_draw`, `backdrop_draw_title`: what moves behind the menus |
| `game/modes.def` | the game's name and one line for each of the engine's three modes, and for `CAMPAIGN` if it offers one (0.17: a mode left out is never offered, `game_mode_offered / step`; `core/game_mode.h` owns `GameMode`, `game_mode_name / about / daily_seed`; `core/difficulty.h` owns the four levels and `difficulty_profile`, with the numbers in the tuning files) |
| `game/tuning_list.h`, `data/tuning.cfg` | the game's own numbers, and any of the engine's defaults it changes (`core/tuning_kit_list.h`, `core/tuning_kit.cfg`) |
| `game/game_info.h` | the name, the save folder; optionally `GAME_WORD_WAVE / WAVES / CRAFT` |
| `game/ship.h` | `ShipType` (its craft, `SHIP_COUNT` of them, the first always open; the save file keeps the others by position, `ship_<n>_unlocked`, so their names are the game's: 0.28), `ship_def` (a `ShipDef` holding at least `name`, `about`, `unlock_text`, `color`, and `speed`, `shot_speed`, `extra_shots` for the launch screen's line unless the game has `GAME_SHIP_STATS`), `ship_unlocked_by`, `ship_draw` |
| `states/howto.h` (kit) | the game defines `game_howto_pages`; a row may be a KEYS row, `HOWTO_KEYS_OF(ACTION_X)`, printed from the player's current bindings (0.30) |

**Optional lists** (a game without one gets the default in `src/defaults/game/`; the engine includes each through a one-line wrapper that `neon_add_game` writes into the build folder, `<build>/<id>/lists/game/`, naming the game's list or the default, and a `CONFIGURE_DEPENDS` glob of the four names re-runs the configure when one appears or goes, so a list added to a built folder is compiled in by the next build: `kit.optional_lists`, TD-020):
| List | What it adds |
|---|---|
| `game/sfx.def` | the game's own sounds, designed as data: `GAME_SFX(ID, "name", { design })`, `GAME_SFX_IMPORTANT(ID)` |
| `game/music.def` | its music tracks: `GAME_MUSIC(ID, "stem")` (default: one, `MUSIC_GAME`) |
| `GAME_ART_STREAMED` lines in `game/art.def` | big images streamed in and out, with 4K files |
| `game/actions.def` | its ACTIONS and AXES (input/input.h): each action's save name, the controls screen's words, flags, default keys, pad buttons and mouse button; each axis from two actions and a stick; optionally `#define GAME_CONTROLS_VERSION n` (0.28: a save made under an older one gets the new default bindings). The engine keeps only pause, the menu keys and the developer keys; without the list a game gets the default one (`src/defaults/game/actions.def`: move four ways, FIRE, JUMP, DASH, USE) |
| `game/settings.def` | its own SETTINGS (systems/save.h): save name, words, how many values, default, the words for each value or a bar. Shown on the settings screen, saved as `game_<name>`, handed to `GAME_APPLY_SETTINGS` |

**Optional hooks:** a game names a function of its own in `game/game_info.h` and the engine calls it. Every engine file that asks
`#ifdef GAME_...` includes that header (the `kit.words` test checks, because a file that did not would find the hook off).
| Macro | The game's function answers |
|---|---|
| `GAME_MUSIC_WANTED(world, want[5])` | which track plays and which to have ready |
| `GAME_ART_WANTED(world, in_menus, want, max)` | which streamed images are wanted now (`in_menus`: the title's picture is on screen) |
| `GAME_ART_WANTED_ON(world, view, want, max)` | the same, told what is on screen: a `const ScreenView *` (`states/state.h`, `state_view`): the top, bottom and shown screens, a game shown, a game waiting under the menus (paused under SETTINGS), the menus' backdrop or the title's picture shown. Used instead of `GAME_ART_WANTED` when a game names both |
| `GAME_SOUND_FOR_EVENT(event, &id, &volume)` | a sound that depends on the event's value, or silence |
| `GAME_DAILY_SEED(date)` | the Daily run's seed, for a game that shipped with its own |
| `GAME_DAILY_LOCAL_DAY` | (no function) the Daily's day is the player's own date, not UTC's (`game_mode_daily_local`, `core/game_mode.h`); the screens then print the date without "UTC" |
| `GAME_STARTED_UP(save_folder)` | (no answer) once, in `app_init` before any player file is read: the save folder (ending in `/`), or NULL in an unattended run; for files brought over from an older version of the game (`app_started_up`, `core/app_hooks.c`) |
| `GAME_DEMO_MODE` | the mode the attract-mode demo plays |
| `GAME_SHIP_STATS(def, text, size)` | the launch screen's line of numbers about a craft |
| `GAME_SHIP_ACHIEVEMENT(ship)` | the achievement that opens a craft (its id, or NULL): the craft is earned once it is unlocked |
| `GAME_BENCH_SCENES(&count)`, `GAME_BENCH_FRAME(world, scene, seconds)` | the benchmark's scenes (a table of `BenchScene`, `core/bench.h`), and what keeps the running scene heavy, once a frame |
| `GAME_ACHIEVEMENT_ICON(event)` | the default icon of an achievement on one of its events |
| `GAME_APPLY_SETTINGS(world, values)` | the values of its own settings (`game/settings.def`), after every change and every start of a game |
| `GAME_READ_STATS(world, stats)` | what the player has done before (the stats, read-only; a stat labelled `""` is a record kept off the stats screen), at the start of every played game: a campaign's open missions |
| `GAME_SCORE_MARK(world)`, `GAME_SCORE_MARK_WORD(mark)` | the mark a run's high-score entry carries (0..99, 0: none; `ScoreEntry.mark`, kept in scores.cfg), and the word the table shows beside the craft for a mark (or NULL) |
| `GAME_NO_JUMP`, `GAME_MOUSE_LOOK` | (no function) SPACE fires; no JUMP key or row |
| `GAME_FRAME_INPUT(world, input)` | (no answer) every drawn frame of play, before `world_draw`: the App's `Input` (const), whose `mouse_dx_pending` / `mouse_dy_pending` are the mouse's motion since the last tick; the game keeps what its drawing needs in drawing-only fields of the World (a first-person view that turns with the mouse between ticks). The rules must not read them |
| `GAME_HOWTO_PICTURE(r, row, x, y, size, time)` | HOW TO PLAY: draws a row's vector shape while its image is not loaded (true: drawn; false: the screen draws a dot) (0.30) |
| `GAME_UI_THEME(theme)` | (no answer) the colours of the engine's screens: the game changes the roles it wants in the `UiTheme` it is given, filled with the defaults (`ui/theme.h`); called once, before the first screen is drawn |
| `GAME_GPU_SHUTDOWN(gpu)` | (no answer) the game releases GPU objects of its own (a pass of its own: pipelines, buffers, render targets), called at shutdown after the GPU is idle and before the renderer and the device go; made with `render/gpu_ledger.h`'s wrappers they are counted, and anything alive after the engine's own releases is logged as a leak (exit code 3 in a Debug build and in unattended runs) |
| `GAME_DEV_KEYS(world, input)`, `GAME_DEV_SCENE(world, stage)`, `GAME_DEV_HELP` | Debug builds: its own cheat keys, scene variables and help lines; with `GAME_DEV_SCENE_ALWAYS` (no function) the scene hook is called without `NEON_SCENE` too |
| `GAME_SNAP_READY(world)` | Debug and media builds: true when the moment a snapshot run should start from has come (a const World); until then nothing is saved and the run's times do not run (`core/snap.h`, `snap_wait`) |
| `GAME_PERF_LINES(world, lines, max)` | up to `max` lines of its own for the performance overlay (`char lines[][PERF_LINE_LEN]`, `ui/perf_overlay.h`), returns how many; called twice a second while the overlay shows (0.32) |
| `GAME_WORD_WAVE / WAVES / CRAFT` | (no function) the screens' nouns |

The contract is what the two source games share today, not a designed interface: it changes as the ports (K5, K6) and game 3 show
what a game really needs. Known rough edges are in [TECH_DEBT.md](TECH_DEBT.md).

## Versions
The engine has a version (`VERSION` in `CMakeLists.txt`; the top entry of [CHANGELOG.md](CHANGELOG.md) is the current one). A game notes the one it was last built with
(`NEON_GAME_NEEDS_KIT` in `game.cmake`: documentation; a newer one than the engine's is a warning). [CHANGELOG.md](CHANGELOG.md)
lists, for each version, what a game must change and what it may now use. The rule (decided 2026-11-30): the contract may
change, and no compatibility shim is kept; a change to it updates the examples, the starters and the canary in the same
branch, and says in the migration notes (TECH_DEBT.md) what an older game does.

**Releases:** `tools/release/package.sh <game folder>` makes a game's Linux release: a Release build, its tests, `cmake
--install` of the game's component (the program in `game/` with its shaders, data and assets, the files and folders
`NEON_GAME_RELEASE_FILES` names at the same paths from the top: `tools/release/release_files.cmake`), SDL in `lib/` (the program's RPATH is `$ORIGIN/../lib`), the licences, the launcher
(`tools/release/launcher.sh`) and a README (`tools/release/README.md`, starting with the game's `ABOUT.md`: also the
GitHub Release's notes), checked to need no library but glibc's and SDL, then packed. The versions the
program prints come from `<build>/<id>/generated/neon_version.h` (`NEON_GAME_VERSION`, by default the top-level project's
version). `.github/workflows/linux-release.yml` does it on GitHub for any game, and `release.yml` for the examples here.

**Media:** a game's README pictures and clips come from `tools/capture_media.py` and the game's list of shots
(`docs/media/shots.cfg`; here `docs/media/shots-<game>.cfg`), run against a Debug build or a Release build with
`-DNEON_MEDIA=ON`; the README's layout is [docs/README_STANDARD.md](docs/README_STANDARD.md). A shot may run another program of the
same build (`exe:`), so a `join` cuts between games: the engine's showreel (`docs/media/shots-kit.cfg`).

**What ships:** the engine and its example games draw vectors only. Sprites, music and other art belong to a game and are added
while it is being built; the engine's part is to make that a one-line change with a fallback.

## Rules that hold everywhere
- **The world is deterministic.** `world_update` is a pure function of the seed and the inputs; it never draws, plays a sound or
  touches the window. It emits events; the App hands them to the listeners (sounds, achievements, stats, craft unlocks).
- **No malloc in the game loop.** Pools are fixed arrays with `active` flags, embedded in the `World`.
- **Numbers live in `tuning.cfg`**, checked against `tuning_list.h` and baked in at build time; a Debug build re-reads the file with F7.
- **Everything has a vector fallback.** A missing image or music file is logged and the game carries on.
- **A snapshot run is unattended.** Started with `NEON_SNAP`, the game reads no keyboard or gamepad and writes no save, score,
  achievement or stats file (`App.unattended`), so it can be run beside someone's work and their saves. A benchmark
  (`NEON_BENCH`) and a `--check` run are unattended too. A recording's clock is fixed at 1/`NEON_SNAP_FPS` s a frame
  (30 unless set), and a game's `GAME_SNAP_READY` hook can hold the run until its moment (`core/snap.h`).
- **A failed start says why.** Each step of `app_init` that can fail records its reason with `startup_fail` (the first one
  counts); `main` turns it into a message, a dialog and an exit code from 10 to 16 (`core/startup.h`).

## Tests
`ctest` runs, for each game, the kit's tests built with it (`<id>.systems`, `<id>.achievements`, `<id>.physics`, `<id>.render3d`, `<id>.run`: the run's rules and the shake replayed against a copy of the games' old code, every value compared), `<id>.parts` (the pieces moved in from one game: `tests/test_parts.c`), `<id>.helpers` (the shared helpers, most checked bit for bit against a copy of the game code they came from), `<id>.brush3d` (brushes, traces, movers, the brush grid against a scan of every brush, Quake's movement in a tiny brush world), `<id>.props3d` (every prop and rig in a collecting Depth3: drawn, deterministic by seed, fewer faces when low, inside its size), `<id>.doors3d`, `<id>.pickups3d`, `<id>.hazards3d` and `<id>.walker3d` (the world kit's rules in tiny worlds: keys and bodies at doors, collecting and respawning, a chain of barrels in two pool orders, a walker going round a wall by the walking map), `<id>.events3d` (the kit's event lists through a table: matching by system, kind and type, acts before emits, the values and places promised), `<id>.world3d` (the height map, scatter, land drawing, fog, minimap, radar and lock sight, against copies of Neon Skimmer's land, trees, land drawing and map and of the orbit example's radar and sight: every height, pad, tree, hit, queued tile and vertex), `<id>.land3d` (the same pieces put together as a game would, the source of the projected cookbook's land recipes: `tests/test_land3d.c`), the game's own
(`sample.sample`, `arena.arena`, `rooms.rooms`, `orbit.orbit`, `orbit.orbit_parts`, `halls.halls`, and the starters' `starter_2d.starter_2d`, `starter_projected.starter_projected`, `starter_depth.starter_depth`), the tuning bake's refusal of a broken file, and the size limits (`tools/check_sizes.py`, which also checks the
game's folder), and, for a game whose folder has `docs/media/shots.cfg`, `<id>.shots` (the media tool reads its shots file). Eleven test the engine alone: `kit.capture_media` (`tools/capture_media.py` reads a shots file as meant, refuses each kind of mistake and checks a JPEG's and a WebP's size from bytes, with no game or display: `tests/check_capture_media.py`; the example games' `docs/media/shots-<game>.cfg` read cleanly), `kit.release_files` (a game's release files keep their paths and replace
none of the release's own parts: `tests/check_release_files.cmake`), `kit.words`, `kit.api_reference` (every public header's page in
`docs/reference/` is what its comments say: `tools/api_index.py`, whose `--write` makes the pages from each header's opening block, Example and the comment above each declaration), `kit.api_index_parse` (that generator reads a made-up header as meant), `kit.docs` (links, anchors, verbatim snippets, the contents table and the structure of every Mermaid diagram: `tools/check_docs.py`), `kit.parts` (every file in one part, includes that follow the parts: `tools/check_parts.py`), `kit.new_game` (`tools/new_game.py` makes and configures a game from every starter, and warns when the save names it is given are another game's: `tests/check_new_game.py`), `kit.tuning_parts` with `kit.tuning_parts_missing` (the bake reads a list
split into parts), and `kit.tuning_override` (a game's value for one of the engine's numbers replaces the default:
`tests/check_tuning_override.cmake`). The engine's tests take nothing for granted about a game's lists: no event, number or sound of a particular name.

clang-tidy (`cmake --build build --target tidy`, `.clang-tidy`) reads the tests as well as the code (decided 2026-11-29, TD-019):
the kit's `tests/*.c` once for each game that builds them, and the `tests/*.c` of each game whose `game.cmake` sets
`NEON_GAME_TIDY_TESTS` (optional, so a game whose tests were never analysed is not failed by the change; every game in
this repository and every starter sets it). A check the next lines rely on (a
pointer they read through) is a `REQUIRE` (`tests/test_common.h`: count the failure and leave the test function), so a
failed test reports instead of crashing, and the analyser sees the same.

`<id>.depth3d` (`tests/test_depth3d.c`) checks the lit 3D pass with no GPU: the camera, projection and sun shadow maths,
the collecting mode's marks (casters, see-through, detail, the material code), the look, the shapes and veils, retained
meshes drawn into a collecting pass (their instances' transform and normals), the ground's levels and rings (their
edges meeting with no cracks), the array
texture's sizes and mipmaps, the detail pictures' preparation, and every call being safe with no GPU.

## The gate: the starters and one canary
Decided 2026-11-30: the compatibility surface is the three starters, not every game built on the engine.
`tools/check_games.sh <build> [<before>]` is the gate, run once at the end of an engine change: one build folder with the
examples here, the three starters as they are and as games generated from them by `tools/new_game.py`, and the canary,
one game from its own repository; one `ctest` run (`NEON_CHECK_JOBS` threads, 12 unless set); and the canary's replay
fingerprints compared with an earlier run's.

| Game | Folder | Role |
|---|---|---|
| Neon Bulwark | `../8bitGame` | the canary: its tests, and `neon_bulwark_replay` (7 lines that must not change) |
| Neon Thicket | `../neon-thicket` | archived: a sample, outside the gate |
| Neon Skimmer | `../lander` | archived: a sample, outside the gate |
| Neon FPV | `../3dFpvShooter` | archived: a sample, outside the gate |

Each finds the engine beside it (`../neon-kit`) or where `-DNEON_KIT_DIR=` says. A sample is allowed to lag and is fixed
when it is next worked on (TECH_DEBT.md's migration notes say how). The script looks for the canary beside the main working
tree, also when run from a linked git worktree elsewhere (`git rev-parse --git-common-dir`); `NEON_CHECK_GAMES`
("/path/a;/path/b") replaces the list.
