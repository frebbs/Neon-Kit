# Making a game on Neon Kit

A guide for a developer, or an AI coding agent, starting a new game on the engine. [ARCHITECTURE.md](../ARCHITECTURE.md) is the
reference for the layout and the contract; [the API reference](reference/README.md) lists every public header of `src/`;
this guide is the route through them. Read `CLAUDE.md` first for the working rules.

The guide is in chapters, in `docs/guide/`. Read the first two in order; after that, each chapter is a set of
RECIPES, one paragraph each, for one engine feature: what it is, how a game uses it, a short example and the game
that does it. A new engine feature adds its recipe to the chapter it belongs in (and its title to the list below).

| Chapter | What is in it |
|---|---|
| [Starting a game](guide/01-start.md) | What you get, and what you write; Pick the example nearest to your game; Start the game; The engine gives you; You write; Vectors first; New functionality goes into the engine |
| [The files of a game, and how a tick works](guide/02-files-and-tick.md) | The files of a game; How a tick works |
| [The rules, the lists and the numbers](guide/03-rules-and-lists.md) | The engine's numbers; The engine's words; A bigger game: its own sounds, music and big pictures; A game in its own repository; A tuned number; An event; A sound for it; Score, extra lives and a combo; A lifetime stat; An achievement; An enemy kind; Collected weapons; Marked scores; A craft opened by an achievement; A campaign; A text file of your own; Small shared helpers: use them instead of writing your own; The craft, and what the engine reads of them; How long a save file may grow |
| [Controls, settings and the mouse](guide/04-controls-and-settings.md) | The mouse wheel; Your own actions and controls; An analog control; Your own settings; Mouse-look; Mouse-look between ticks; The mouse; When the default controls change |
| [The screens round the game, and the HUD](guide/05-screens-and-hud.md) | The HUD somewhere else; The menus' backdrop of drifting lights; Words on screen; The screens' colours: a theme |
| [2D recipes: worlds, shots and pictures](guide/06-2d-recipes.md) | Screen shake; Land with gravity; Hills, water, bridges by hand; A world longer than the screen; Land generated as the game moves; An object made of blocks; A picture made of parts; Depth behind a side-view world (parallax); How much fits; Something that spreads; More of the world on screen; A top-down world bigger than the screen; Enemies that come round the walls; click to walk; Point and click: look, pick up, use, talk; A room with walls; Did a fast shot hit something?; Shots in 2D; Where will it come down?; Cover that is chipped away; A sky of stars streaming past; A video loop; A picture for something (a sprite); An animated sprite |
| [3D recipes: views, meshes, collisions and lands](guide/07-3d-recipes.md) | A world in 3D perspective; Pictures in a 3D world; A GPU pass of your own: a depth buffer, your own shaders; Things that reach past the camera (first-person views); A thing that banks, loops or tumbles; Things that collide in 3D; Effects in a 3D world; Falling shots that hit; A land of hills, sea and landing pads that wraps round; Fog in a 3D scene; Trees, rocks or ruins scattered over the land; A map of the whole world, and a radar; Homing: turning towards a target; A sky round a 3D view; A camera that chases a craft |
| [A first-person game: the quick start](guide/3d-quick-start.md) | 1. Copy the template into a repository of its own; 2. Say it is a mouse-look game; 3. List the controls; 4. The player in the World; 5. Walls, floors and shots; 6. Draw it from the eye; 7. Give the menus the game's look; 8. Test it and look at it; Next chapters |
| [Testing, looking and measuring](guide/08-testing.md) | Test it, and look at it; Done means; Testing what your drawing code draws; Measure the game |
| [When the engine needs something new, and moving to a newer engine](guide/09-engine-work.md) | When the engine needs something new; Moving a game to a newer engine; Do not break the games built on it |
| [Releasing a game, and its README](guide/10-releases.md) | Releasing a game for Linux; The README and its media |
| [3D: a lit, depth-buffered pass](guide/3d-lit-pass.md) | the engine's own depth-buffered 3D pass with sun, shadows and point lights |
| [3D: solids and movement](guide/3d-solids-and-movement.md) | convex solids, box traces, movers and doors, a first-person player's movement |
| [3D: walkers and their way](guide/3d-walkers-nav.md) | a walking map for monsters over a level of solids |
| [3D: the world kit](guide/3d-world-kit.md) | Props: draw a thing; Rigs: a walking figure; Doors and keys; Pickups; Explosive barrels; Walkers; Testing |

**Where to start:** a 2D game, [Starting a game](guide/01-start.md) then [The files of a game](guide/02-files-and-tick.md);
a first-person game, [the 3D quick start](guide/3d-quick-start.md). [CHANGELOG.md](../CHANGELOG.md) says what each engine
version changes for a game; [RESTRUCTURE_PLAN.md](RESTRUCTURE_PLAN.md) is a plan for splitting the engine into optional parts.
