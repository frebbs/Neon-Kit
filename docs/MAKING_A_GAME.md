# Making a game on Neon Kit

A guide for a developer, or an AI coding agent, starting a new game on the engine. [ARCHITECTURE.md](../ARCHITECTURE.md) is the
reference for the layout and the contract; [the API reference](reference/README.md) lists every public header of `src/`;
this guide is the route through them. Read `CLAUDE.md` first for the working rules. Games are written in C (C17).

## Choose your kind
The engine makes three kinds of game. They share everything round the play (the screens, input, sound, saves, scores,
achievements, tuning, tests) and differ in how the world is drawn and which parts of `src/` they use.

- **2D**: flat. A fixed shooter's field, a side view with gravity, a top-down map. Neon lines, glows and sprites through
  the 2D batch, with a camera when the world is bigger than the screen. Examples: `sample/`, `arena/`, `rooms/`.
- **3D projected**: perspective drawn through the same 2D batch. Each point is projected on the CPU and everything is
  sorted far to near by the painter (`render3d/painter3d.h`): no depth buffer. The neon-vector look: glowing edges over
  dark faces, things in open space seen from outside, every way up if the camera rolls. Example: `orbit/`.
- **3D depth**: the engine's lit, depth-buffered pass (`render3d/depth3d.h`): solid shapes with a sun, shadows, point
  lights and fog, usually in first person. Levels of brushes, Quake's player movement, and the world kit's trees, rocks,
  crates, barrels, doors, pickups and walkers. Example: `halls/`.

| | 2D | 3D projected | 3D depth |
|---|---|---|---|
| How it draws | lines, fills and sprites in screen or world units (`render/renderer.h`, `render/neon.h`, `render/camera.h`) | points projected by a `View3` or `View3R`, queued in a `Painter3`, drawn far to near into the 2D batch, clipped at the near plane | its own GPU passes (sun shadows, a lit HDR pass with a depth buffer and 4x MSAA), handed to the 2D batch as one picture |
| What it costs | the least: no sorting, no 3D maths | CPU time per point and a sort each frame; the batch holds 65536 vertices (`renderer_stats`); overlapping solids seen from inside sort wrongly | GPU objects for the run (`depth3_init`, freed by `GAME_GPU_SHUTDOWN`), shadow maps, a bigger World (the walking map is about 4 MB) |
| Layers and headers | `render/`, `physics/` 2D (`ground.h`, `landgen.h`, `blocks.h`, `tilemap.h`, `mapgen.h`, `flow.h`), `ui/hud.h` | `render3d/` (`view3d.h`, `orient3d.h`, `painter3d.h`, `mesh3d.h`, `clip3d.h`, `particle3d.h`, `sky3d.h`, `chase3d.h`, `landdraw.h`), `physics/collide3d.h`, `aim3d.h`, `heightmap.h`, `scatter.h`, `ui/radar.h` | `render3d/depth3d.h`, `shape3d.h`, `props3d.h`, `physics/brush3d.h`, `mover3d.h`, `pmove3d.h`, `systems/nav3d.h`, `doors3d.h`, `pickups3d.h`, `hazards3d.h`, `walker3d.h`, `events3d.h` |
| Example | `sample/`, `arena/`, `rooms/` | `orbit/` (and Neon Skimmer, `../lander`) | `halls/` (and Neon FPV, `../3dFpvShooter`) |
| Starter | [`starters/2d/`](../starters/2d/) | [`starters/projected/`](../starters/projected/) | [`starters/depth/`](../starters/depth/) |
| Cookbook | [2D](guide/cookbook-2d.md) | [3D projected](guide/cookbook-projected.md) | [3D depth](guide/cookbook-depth.md) |
| Choose it when | the play is on a plane: shooters, platformers, top-down rooms | craft, rocks and lands in open space; the vector look; flying every way up | walking through rooms and yards seen from inside; solid lit things; a first-person shooter |

**Sprites and pictures are for 2D games** (decided 2026-11-30, engine 0.32). In a 3D game (projected or depth) the
sprite and billboard path is deprecated: draw vector shapes and meshes; a better 3D picture path may come later.
Nothing is removed: `render3d/billboard.h`, `view3_textured_triangle` and the renderer's atlas mode keep
working for the games that use them. A picture in a 3D game's menus and HOW TO PLAY (2D screens) is still fine.

What every kind shares is in [the cookbook for every kind](guide/cookbook-shared.md). The engine as parts (core, 2d, 3d,
the first-person kit) is drawn in [the parts](diagrams/parts.md).

## Make the game
[`tools/new_game.py`](../tools/new_game.py) makes a new game's repository from the starter of its kind:
```sh
tools/new_game.py --list
tools/new_game.py ../my-game --kind 2d --name "My Game"     # or --kind projected, --kind depth
```
`DIR` defaults to the current folder, which may already exist; nothing is overwritten. `--id`, `--exe`, `--save-org` and
`--save-app` change the names derived from `--name` (a warning names any other game on the machine with the same save
names); `--kit PATH` says where the engine is; `--no-git` skips `git
init`. Besides the starter's code it writes `CMakeLists.txt`, `CMakePresets.json`, `.gitignore`, `CLAUDE.md`,
`HANDOVER.md`, a README, `CHANGELOG.md`, `DESIGN.md`, `TECH_DEBT.md` and `ENGINE_CANDIDATES.md`. The new game builds
with `cmake -S . -B build` and runs as `build/kit/<id>/<exe>`. The build model, the steps by hand and the example games
are in [starting a game](guide/01-start.md); the picture is [making a new game](diagrams/new-game.md).

## Reading routes
**Every kind** starts the same way: [starting a game](guide/01-start.md), [the files of a game and a
tick](guide/02-files-and-tick.md), then the starter's code (its `/* YOUR GAME:` comments) and [the cookbook for every
kind](guide/cookbook-shared.md). Keep [testing](guide/08-testing.md) at hand from the first day.

- **2D:** [the 2D cookbook](guide/cookbook-2d.md), then [2D recipes](guide/06-2d-recipes.md) for the details; read
  `sample/`, then `arena/` (side view) or `rooms/` (top-down). [The rules, lists and
  numbers](guide/03-rules-and-lists.md), [controls](guide/04-controls-and-settings.md) and [screens and
  HUD](guide/05-screens-and-hud.md) as the game needs them.
- **3D projected:** [the projected cookbook](guide/cookbook-projected.md), then [3D recipes](guide/07-3d-recipes.md) (views,
  meshes, the painter, clipping, lands, sky, a chase camera, a radar); read `orbit/`, from `flight.c` and
  `scene_draw.c`. Mouse-look is in [controls](guide/04-controls-and-settings.md).
- **3D depth:** [the depth cookbook](guide/cookbook-depth.md), then the 3D chapters in this order: [the first-person
  quick start](guide/3d-quick-start.md), [the lit pass](guide/3d-lit-pass.md), [solids and
  movement](guide/3d-solids-and-movement.md), [walkers and their way](guide/3d-walkers-nav.md), [the world
  kit](guide/3d-world-kit.md); [3D recipes](guide/07-3d-recipes.md) for collisions and anything shared with the projected
  kind. Read `halls/`, from `world.c`, `level.c` and `scene_draw.c`.

Then, for every kind: [when the engine needs something new](guide/09-engine-work.md) and [releasing a
game](guide/10-releases.md).

## Diagrams
[The diagrams](diagrams/README.md): [the layers](diagrams/layers.md), [the parts](diagrams/parts.md), [a game and the
engine](diagrams/contract.md), [one tick](diagrams/tick.md), [one frame](diagrams/frame.md), [the three drawing
paths](diagrams/drawing-paths.md), [making a new game](diagrams/new-game.md). A diagram is a `mermaid` code block, checked
by `kit.docs` for its structure (a known type, paired quotes and brackets, every `subgraph` closed by `end`); a changed
diagram is also rendered once before it is committed (`npx -y @mermaid-js/mermaid-cli -i diagram.mmd -o diagram.png`)
and looked at.

## The chapters
The guide is in chapters, in `docs/guide/`. The first two are read in order; the cookbooks are tables and code to copy,
one per kind; the other chapters are RECIPES, one paragraph or section each, for one engine feature: what it is, how a
game uses it, a short example and the game that does it. A new engine feature adds its recipe to the chapter it belongs
in (and its title to the list below). `tools/check_docs.py` (ctest `kit.docs`) checks that each row lists its chapter's
titles, that every link resolves, that every snippet marked `<!-- from: path -->` is verbatim in that file, and that every
Mermaid diagram is well formed.

| Chapter | What is in it |
|---|---|
| [Starting a game](guide/01-start.md) | How a game is built; What you get, and what you write; The engine gives you; You write; Vectors first; New functionality goes into the engine; Make the game; The save names; Inside this repository; The example games; By hand |
| [The files of a game, and how a tick works](guide/02-files-and-tick.md) | The files of a game; How a tick works |
| [Cookbook: what every game has](guide/cookbook-shared.md) | I want ... (the table); The World and the engine; An event; A sound for an event; A tuned number; A lifetime stat; An achievement; Score, extra lives and a combo; Cheats and slowed runs; Actions and keys; A setting of the game's own; The game's names and hooks; The craft the player chooses; HOW TO PLAY; Pictures with a vector fallback; Music; A text file of the game's own; A test of the rules; A Debug scene to look at |
| [Cookbook: a 2D game](guide/cookbook-2d.md) | I want ... (the table); Pools with active flags; Drawing with neon lines, and a picture when there is one; A picture made of parts; Effects and screen shake; A camera that follows; The mouse, and a click to walk; Enemies that find the way; A room from rows of text; A generated map of rooms and corridors; Did a fast shot hit?; Land with gravity; Land generated as the game moves; Crates and platforms from blocks; Broken crates that stay broken; Far hills in parallax; A pool of 2D shots; Cover that is chipped away; Something that spreads; Stars streaming past; Things carried, and a click on them; The HUD on the screen's corners; A 2D frame; A demo bot |
| [Cookbook: a 3D projected game](guide/cookbook-projected.md) | I want ... (the table); The camera; A craft every way up; Meshes as data; Drawing a turned mesh; The painter: far to near; Walls the camera flies through; Effects: sparks, glows and smoke; Fog; Stars and dust; A camera that chases a craft; Screen shake for a 3D eye; Collisions and push-out; Fast shots that never pass through; Shots that lead a moving target; A target lock and its sight; Homing; A radar; A map of the whole world; A land of hills and sea; Drawing the land; Trees and rocks scattered over the land; Weapons with ammo and levels; Things carried; Mouse-look |
| [Cookbook: a 3D depth game](guide/cookbook-depth.md) | I want ... (the table); The World of a depth game; A level of brushes; Sweeping a box through the level; Fast traces in a big level; Drawing the brushes; The player's movement; The view between ticks; The lit pass, once a run; A frame of the lit pass; The sun, the sky, fog and shadows; Point lights; A sea with a boat bobbing on it; Trees, bushes, grass, mushrooms and rocks; Crates, pillars, wall panels, an arch and lamp posts; Doors and keys; Pickups: health, ammo and keys; Explosive barrels; Walkers: monsters that wander, chase and attack; The kit's events as the game's; Walking figures and their poses; The walking map; Starting a level: the pools filled from a list of things; A hitscan gun; A gun in hand, tracers and fireballs; The HUD over the lit pass; A demo bot in first person |
| [The rules, the lists and the numbers](guide/03-rules-and-lists.md) | The engine's numbers; The engine's words; A bigger game: its own sounds, music and big pictures; A game in its own repository; A tuned number; An event; A sound for it; Score, extra lives and a combo; A lifetime stat; An achievement; An enemy kind; Collected weapons; Marked scores; A craft opened by an achievement; A campaign; A text file of your own; Small shared helpers: use them instead of writing your own; The craft, and what the engine reads of them; How long a save file may grow; Streamed pictures by what is on screen; A one-time step at start-up; The Daily run's day |
| [Controls, settings and the mouse](guide/04-controls-and-settings.md) | The mouse wheel; Your own actions and controls; An analog control; The engine's own settings: the frame rate; Your own settings; Mouse-look; Mouse-look between ticks; The mouse; When the default controls change |
| [The screens round the game, and the HUD](guide/05-screens-and-hud.md) | The HUD somewhere else; The menus' backdrop of drifting lights; The performance overlay, and lines of your own; Words on screen; The screens' colours: a theme |
| [2D recipes: worlds, shots and pictures](guide/06-2d-recipes.md) | Screen shake; Land with gravity; Hills, water, bridges by hand; A world longer than the screen; Land generated as the game moves; An object made of blocks; Changes to a generated world that last; A picture made of parts; Depth behind a side-view world (parallax); How much fits; Something that spreads; More of the world on screen; A top-down world bigger than the screen; Enemies that come round the walls; click to walk; Point and click: look, pick up, use, talk; A room with walls; Did a fast shot hit something?; Shots in 2D; Where will it come down?; Cover that is chipped away; A sky of stars streaming past; A video loop; A picture for something (a sprite); An animated sprite |
| [3D recipes: views, meshes, collisions and lands](guide/07-3d-recipes.md) | A world in 3D perspective; Pictures in a 3D world; A GPU pass of your own: a depth buffer, your own shaders; Things that reach past the camera (first-person views); A thing that banks, loops or tumbles; Things that collide in 3D; Effects in a 3D world; Falling shots that hit; A land of hills, sea and landing pads that wraps round; Fog in a 3D scene; Trees, rocks or ruins scattered over the land; A map of the whole world, and a radar; Homing: turning towards a target; A sky round a 3D view; A camera that chases a craft |
| [A first-person game: the quick start](guide/3d-quick-start.md) | 1. Copy the template into a repository of its own; 2. Say it is a mouse-look game; 3. List the controls; 4. The player in the World; 5. Walls, floors and shots; 6. Draw it from the eye; 7. Give the menus the game's look; 8. Test it and look at it; Next chapters |
| [3D: a lit, depth-buffered pass](guide/3d-lit-pass.md) | What it is; How a game uses it; Meshes kept on the GPU (instancing); Many lights: points and spots, clustered; Ground kept on the GPU (a height field drawn in rings); Culling; Water: a sea round the eye, its waves shared with the rules; The shapes; Pictures for a pass of your own; A GPU pass of your own; Shaders; Tests; Debug speed |
| [3D: solids and movement](guide/3d-solids-and-movement.md) | How a trace works; Using them |
| [3D: walkers and their way](guide/3d-walkers-nav.md) | What it is; How a game uses it; Notes |
| [3D: the world kit](guide/3d-world-kit.md) | Props: draw a thing; Rigs: a walking figure; Something in a figure's hand; Doors and keys; Pickups; Explosive barrels; Walkers; The kit's events as the game's (`systems/events3d.h`); Testing |
| [Testing, looking and measuring](guide/08-testing.md) | Test it, and look at it; Testing what your drawing code draws; Measure the game; Is it the CPU or the GPU?; Which pass takes the time?; Memory: the GPU ledger, churn and leaks; Soak: does anything grow?; Done means |
| [When the engine needs something new, and moving to a newer engine](guide/09-engine-work.md) | When the engine needs something new; Put each new file in one part; The contract may change; keep no shim; Moving a game to a newer engine |
| [Releasing a game, and its README](guide/10-releases.md) | Releasing a game for Linux; The README and its media |

[CHANGELOG.md](../CHANGELOG.md) says what each engine version changes for a game; [RESTRUCTURE_PLAN.md](RESTRUCTURE_PLAN.md)
is a plan for splitting the engine into optional parts.
