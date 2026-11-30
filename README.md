<h1 align="center">N E O N &nbsp; K I T</h1>

<p align="center"><b>An engine for arcade games written in code.</b><br>
Neon vectors, HDR bloom, 2D and 3D worlds, and everything a finished game needs round its rules.</p>

<p align="center">
  <img src="docs/media/kit-showreel.webp" alt="The engine's showreel: a row of barrels going off in a lit store room, a courtyard under the sky, a fighter diving through a station's dock and fighting by its ring, and a side view of generated hills" width="800"><br>
  <sub><b>The example games in this repository</b>, no image files: Neon Halls in the lit depth pass, Neon Orbit in 3D through the 2D batch, the arena in 2D.</sub>
</p>

<p align="center"><sub>C17 &middot; SDL3 &middot; SDL_GPU on Vulkan &middot; Linux &middot; no editor, no scripting &middot; engine 0.31</sub></p>

---

Neon Kit owns the window, the renderer, the sound, the menus, the settings, the save files, the controls and the test
runner. **A game is a folder of C files and data files**: its rules, its drawing and a few lists. There is no editor
and no scripting language, which makes it a good fit for building a game with an AI coding agent: everything is text,
everything is tested, and the same seed and the same input always give the same game.

Four published games run on it ([Neon Bulwark](https://github.com/frebbs/Neon-Bulwark),
[Neon Thicket](https://github.com/frebbs/Neon-Thicket), [Neon Skimmer](https://github.com/frebbs/Neon-Skimmer),
[Neon FPV](https://github.com/frebbs/Neon-FPV)), and five example games and three starters live in this repository.

## ▸ Three kinds of game

A game on Neon Kit is one of three kinds, by how it draws. Each has a **starter**, the smallest whole game of its kind
(`tools/new_game.py` copies one into a new repository: [Make a game](#-make-a-game)), example games that go further,
and a cookbook of recipes.

<table>
  <tr>
    <td width="33%"><img src="docs/media/starter-depth-gameplay.jpg" alt="The depth starter: a barrel goes off beside a walker by the red door in a lit room"><br><sub><b>3D depth</b>: the lit, depth-buffered pass: rooms of brushes, sun, shadows, the world kit. Starter <a href="starters/depth"><code>starters/depth</code></a>; example <a href="halls"><code>halls/</code></a>; <a href="docs/guide/cookbook-depth.md">the depth cookbook</a>.</sub></td>
    <td width="33%"><img src="docs/media/starter-projected-gameplay.jpg" alt="The projected starter: a swarm of pink drones over a neon grid, one going off, a shot hitting another beside a pillar"><br><sub><b>3D projected</b>: perspective through the 2D batch, drawn far to near, the neon-vector look. Starter <a href="starters/projected"><code>starters/projected</code></a>; example <a href="orbit"><code>orbit/</code></a>; <a href="docs/guide/cookbook-projected.md">the projected cookbook</a>.</sub></td>
    <td width="33%"><img src="docs/media/starter-2d-gameplay.jpg" alt="The 2D starter: the player shoots at enemies coming in from the edges of a room with L-shaped walls"><br><sub><b>2D</b>: flat, through the 2D batch. Starter <a href="starters/2d"><code>starters/2d</code></a>; examples <code>sample/</code>, <code>arena/</code>, <code>rooms/</code>; <a href="docs/guide/cookbook-2d.md">the 2D cookbook</a>.</sub></td>
  </tr>
</table>

## ▸ What the engine can do

### First-person worlds: the lit pass
A 3D game can draw with a depth buffer and light (`render3d/depth3d.h`, since 0.28): a game's solids with a sun and its
shadows, point lights, fog, patterned surfaces, a sky and clouds, as one HDR picture inside the frame, with the neon
lines and the HUD drawn over it. [Neon FPV](https://github.com/frebbs/Neon-FPV), a first-person shooter, is the game it
grew in.

<p align="center">
  <img src="docs/media/fpv-station.webp" alt="Neon FPV: the orbital station, lit by ceiling strips and glowing floor vents, monsters closing in on the plasma rifle" width="800"><br>
  <sub><b>Neon FPV</b> on its orbital station: light strips, glowing vents and the plasma rifle in the lit pass; the monsters find their way on the walking map.</sub>
</p>

<table>
  <tr>
    <td width="33%"><img src="docs/media/fpv-ruins.jpg" alt="Neon FPV: the forest under a ringed planet, purple crystal trees and stone ruins"><br><sub><b>Sky, clouds and fog</b>: the forest world of Neon FPV under its ringed planet.</sub></td>
    <td width="33%"><img src="docs/media/fpv-reactor.jpg" alt="Neon FPV: a monster in a reactor room lit orange by molten floor channels"><br><sub><b>Point lights</b>: a reactor room lit by its molten channels and the shots in flight.</sub></td>
    <td width="33%"><img src="docs/media/fpv-outpost.jpg" alt="Neon FPV: the desert outpost under a ringed planet, lamp posts and a lit hangar"><br><sub><b>Sun shadows</b> over the desert outpost, lamp posts from the world kit.</sub></td>
  </tr>
</table>

### Rooms of brushes, Quake's movement and the world kit
Rooms are built from convex brushes (`physics/brush3d.h`); doors and lifts are brushes that move
(`physics/mover3d.h`); a body walks, runs, jumps, crouches and climbs steps with Quake's movement
(`physics/pmove3d.h`); monsters find their way on a walking map (`systems/nav3d.h`). On top of those sits **the world
kit**: ready-made props (trees, bushes, grass, rocks, crates, barrels, pillars, arches, lamp posts that light, doors
and keycards, humanoid and four-legged rigs with walk, attack, hurt and death poses), doors with coloured keys,
pickups, explosive barrels that set each other off, and walkers that wander, chase and strike. [Neon Halls](halls) is
built from it.

<p align="center">
  <img src="docs/media/halls-courtyard.webp" alt="Neon Halls: through the red door into the courtyard, past trees and an arch, shooting walkers on the way to the green exit pad" width="800"><br>
  <sub><b>Neon Halls</b>: through the red door into the courtyard. The trees, lamp posts and arch are the kit's props; the walkers are its walkers.</sub>
</p>

<table>
  <tr>
    <td width="33%"><img src="docs/media/halls-gameplay.jpg" alt="A row of hazard barrels going off beside a walker in the store room"><br><sub><b>A chain of barrels</b> (<code>systems/hazards3d.h</code>): one shot, and the row goes off one after another.</sub></td>
    <td width="33%"><img src="docs/media/halls-alcove.jpg" alt="The alcove: the red keycard on the right, a hound and an ammo box"><br><sub><b>Keys, pickups, rigs:</b> the red keycard, an ammo box and a hound on four legs.</sub></td>
    <td width="33%"><img src="docs/media/halls-store.jpg" alt="The store room: hazard barrels, a walker, pillars, crates and the red door"><br><sub><b>Brush rooms, lit:</b> tiled walls, pillars with glowing bands, point lights and fog.</sub></td>
  </tr>
</table>

The recipes: [the 3D quick start](docs/guide/3d-quick-start.md), [the lit pass](docs/guide/3d-lit-pass.md),
[solids and movement](docs/guide/3d-solids-and-movement.md), [walkers and the walking map](docs/guide/3d-walkers-nav.md)
and [the world kit](docs/guide/3d-world-kit.md).

### 3D through the 2D batch: the neon-vector look
The engine also draws 3D worlds in perspective through the same 2D renderer, with no depth buffer: a camera, and one
that rolls; far-to-near drawing; 3D vector meshes lit and turned any way round; billboards; particles; clipping at the
camera's near plane; 3D collisions, aiming and a target lock. [Neon Orbit](orbit) flies every way up round a ring
station in open space.

<p align="center">
  <img src="docs/media/orbit-dive.webp" alt="Neon Orbit: the fighter dives through the dock in the station's hub, carrying three power cells" width="800"><br>
  <sub><b>Neon Orbit</b>: a dive through the dock. The walls reach past the camera and are cut at its near plane, so nothing vanishes as you pass.</sub>
</p>

<table>
  <tr>
    <td width="33%"><img src="docs/media/orbit-cockpit.jpg" alt="The cockpit view inside the dock"><br><sub><b>Cockpit view</b> inside the dock, through a camera that rolls.</sub></td>
    <td width="33%"><img src="docs/media/orbit-fight.jpg" alt="A raider in the lock brackets beside the ring station, the swarm on the hull"><br><sub><b>The lock</b> closing on a raider; the swarm, a spreading grid on the torus of the ring.</sub></td>
    <td width="33%"><img src="docs/media/orbit-roll.jpg" alt="The fighter rolled, the ring station standing on its side"><br><sub><b>Full orientation</b>: rolled a quarter turn, the station stands on its side.</sub></td>
  </tr>
</table>

### 3D landscapes that wrap
A wrapping height map with pads and outposts, props scattered over it, its tiles drawn with fog, a minimap, a radar
and a lock sight (since 0.25). [Neon Skimmer](https://github.com/frebbs/Neon-Skimmer), a heavy thrust craft over
generated worlds, is the game the 3D layer grew with.

<p align="center">
  <img src="docs/media/skimmer-worlds.webp" alt="Neon Skimmer: the craft over five generated worlds in turn, green hills, orange dunes, violet crags and white frost" width="800"><br>
  <sub><b>Neon Skimmer</b> over five of its generated worlds, each a height map that wraps at its edges.</sub>
</p>

### 2D: side views, top-down rooms, mazes
A side view with gravity: land as a height map with water and bridges, generated chunk by chunk from a seed, far
ridges in parallax, scenery placed by a repeatable hash. Top-down: tile maps up to 128 x 72 cells, rooms and corridors
generated from a seed, path-finding and flow fields round the walls, keys and chests.

<table>
  <tr>
    <td width="33%"><img src="docs/media/arena-world.jpg" alt="The arena: hills, pines and broad trees under a ringed planet"><br><sub><b>The arena</b>: a generated side view; dark fills with neon outlines hide far things behind near ones.</sub></td>
    <td width="33%"><img src="docs/media/rooms-maze.jpg" alt="The rooms example: a generated map with a key and chests"><br><sub><b>Rooms</b>: a generated map with a key to carry to a locked chest; click to walk there.</sub></td>
    <td width="33%"><img src="docs/media/starter-2d-flow.jpg" alt="A horde closing in on a player who stands still, in lines through the gaps in the walls"><br><sub><b>The flow field</b> (<code>physics/flow.h</code>): every enemy finds its way round the walls.</sub></td>
  </tr>
</table>

### Vectors first, pictures when a game has them
Every thing drawn has a vector shape. A picture is one optional line in a game's art list, and one setting switches
between the two, frame for frame. The engine and its example games ship no images at all.

<p align="center">
  <img src="docs/media/bulwark-sprites-vs-vectors.webp" alt="Neon Bulwark: the same boss fight drawn with sprites and with vectors" width="800"><br>
  <sub>One game, two looks: the same boss fight with sprites (left) and as neon vectors (right), in Neon Bulwark.</sub>
</p>

### Everything round the game
A title, a launch screen, pause, settings, accessibility, rebindable controls, how-to-play pages, achievements,
lifetime stats and high-score tables: a game supplies its words and its lists; the screens are the engine's.

<table>
  <tr>
    <td width="33%"><img src="docs/media/orbit-settings.jpg" alt="Neon Orbit's settings, with the game's own lines"><br><sub><b>Settings:</b> the engine's lines and the game's own (Neon Orbit).</sub></td>
    <td width="33%"><img src="docs/media/arena-controls.jpg" alt="The arena controls screen"><br><sub><b>Controls:</b> every action the game lists, rebindable on keys, mouse and pad.</sub></td>
    <td width="33%"><img src="docs/media/orbit-achievements.jpg" alt="Neon Orbit's achievements"><br><sub><b>Achievements</b> read from a data file, with progress and stats.</sub></td>
  </tr>
</table>

### The feature list

| | |
|---|---|
| **Drawing** | An SDL_GPU renderer that batches shapes; HDR bloom and an optional CRT filter; neon lines, rings, arcs and domes; a vector font; particles; a camera that follows, clamps, zooms and shakes; parallax ridges; a layered starfield; menu backdrops of drifting lights; sprites, animation strips, video loops from one atlas, streamed and 4K images, each with a vector fallback |
| **3D** | A perspective camera, and one that rolls; a chase camera; quaternions and steering; far-to-near drawing with no depth buffer; 3D vector meshes, lit and turned any way round, with back-face culling; near-plane clipping; billboards; textured triangles in one draw run; 3D particles; stars and dust round the camera; fog; a lit, depth-buffered pass of a game's own (sun and shadows, point lights, fog, sky and clouds, patterned surfaces) and posed solids for it |
| **Worlds** | Land as a height map with water and bridges, generated chunk by chunk; a wrapping 3D height map with pads and outposts, scattered props and its drawing; wrapping worlds; noise; solid blocks; walls of cells that chip and grow back; tile maps up to 128 x 72 cells, generated rooms and corridors, path-finding round the walls; a spreading grid (fire, blight, swarm); rooms of convex brushes, with doors and lifts that move; a walking map of a 3D world for monsters |
| **Physics** | Bodies with gravity, slopes and jumps; sliding along walls; 2D shot pools; 3D collisions (balls, boxes, capsules, cylinders, rays, swept balls); aiming a falling shot at a moving target, with a target lock; Quake's player movement (walk, run, jump, crouch, steps) through traces against brushes |
| **Controls** | Keyboard, gamepad and mouse (buttons and wheel); a game lists its own actions in its own words; rebinding on a controls screen built from that list; analog sticks and triggers; mouse-look; autofire |
| **Sound** | A mixer; a retro synth whose sounds are data; music streamed from OGG on its own thread; sounds played by the game's events, panned by where they happen |
| **Game kit** | A stack of screens; menus and toasts; an event bus; Classic, Endless, a Daily run and a Campaign of missions, four difficulties; the run's rules (points, combos, extra lives); a tuning file baked into the build and reloaded with a key while playing; save files; a game's own settings; an inventory, speech lines and labels for point and click; a weapon rack; a HUD with bars, a minimap, a radar and a lock sight; a reader for a game's own text files; a 3D world kit: props, doors and keys, pickups, explosive barrels, walkers |
| **Accessibility** | Reduced flashing, a colour aid (danger told by shape, not hue), a larger HUD, game speed, autofire |
| **Releases** | A Linux tarball of any game, with its own SDL 3 and a launcher that says why it did not start and what to install; `--check` and `--version`; built, tried on five distributions and published by GitHub Actions |
| **Tests and tools** | Rules that run headless and deterministic; a replay fingerprint that proves a refactor changed nothing; bots that play through the same input path as a person; a renderer that only collects vertices, for testing drawing; snapshot runs and one media tool for every game's README pictures and clips; a benchmark; zero warnings, clang-tidy, ASan and UBSan, and size limits on every file and function, all checked by the build |

[ARCHITECTURE.md](ARCHITECTURE.md) has the layout and what the engine asks of a game; [CHANGELOG.md](CHANGELOG.md)
has what each version added.

[ARCHITECTURE.md](ARCHITECTURE.md) has the layout and what the engine asks of a game; [CHANGELOG.md](CHANGELOG.md)
has what each version added.

## ▸ The example games

Each one is a folder beside the engine, built with it by the same CMake run. None ships art or music: they draw with
the engine, play the built-in synth and log the files they did not find. Leave one alone at its title and its bot plays
a demo.

| Game | Kind | What it is | Run it |
|---|---|---|---|
| [**Neon Orbit**](orbit) | 3D projected | A fighter that flies every way up round a ring station: raiders, bombers, a swarm on the hull, four weapons and a lock. The whole engine in one game; [its README](orbit/README.md) lists every engine part it uses and how it is built | `./build/orbit/neon_orbit` |
| [**Neon Halls**](halls) | 3D depth | A first-person walk through lit rooms and a courtyard: a red key, walkers, a chain of barrels. The world kit's example; [its README](halls/README.md) has the parts it uses | `./build/halls/neon_halls` |
| **Arena** (`arena/`) | 2D | A side view with gravity over a world generated as you walk; walkers, flyers, crates and pickups | `./build/arena/neon_arena` |
| **Rooms** (`rooms/`) | 2D | A hero seen from above, in hand-made rooms and generated maps, with keys, chests and click-to-walk | `./build/rooms/neon_rooms` |
| **Sample** (`sample/`) | 2D | A fixed shooter in about 1,200 lines: the smallest game, and the engine's test bed | `./build/sample/neon_sample` |
| **The starters** (`starters/`) | all three | The smallest whole game of each kind, with a bot, achievements and tests; `/* YOUR GAME:` marks where a new game makes it its own | `./build/starter_2d/neon_starter_2d`, `./build/starter_projected/neon_starter_projected`, `./build/starter_depth/neon_starter_depth` |

## ▸ Download and play

The [Releases page](../../releases) has the four example games as Linux tarballs:
`neon-orbit-<version>-linux-x86_64.tar.gz`, and the same for `neon-arena`, `neon-rooms` and `neon-sample`. Unpack
one and start the file named after the game (`./neon-orbit`, for example); nothing is installed, and the folder can
live anywhere. The releases are **alphas**: early builds of the examples, published to try the engine.

It needs a 64-bit (x86_64) PC, a Vulkan driver, and a distribution from 2022 or newer (glibc 2.35: Ubuntu 22.04,
Debian 12, Fedora 36 and later). `./neon-orbit --check` tests the computer without playing (exit code 0: it runs
here); the README in the folder says what each distribution needs, and the game says plainly what to install when
something is missing. Each release is started on five clean distributions before it is published.

## ▸ Games built on it

| Game | What it is | Where |
|---|---|---|
| **Neon Bulwark** | A fixed shooter with six bosses, bonus stages, power-ups and upgrades. One of the two finished games the engine was taken out of, now built on it with its rules unchanged | [github.com/frebbs/Neon-Bulwark](https://github.com/frebbs/Neon-Bulwark) ([Releases](https://github.com/frebbs/Neon-Bulwark/releases)) |
| **Neon Thicket** (archived) | Chains of light winding down through a crystal thicket; five groves and their guardians. The other of the two, ported the same way | [github.com/frebbs/Neon-Thicket](https://github.com/frebbs/Neon-Thicket) ([Releases](https://github.com/frebbs/Neon-Thicket/releases)) |
| **Neon Skimmer** (archived) | A 3D thrust-craft shooter over generated, wrapping worlds. The first game written on the engine from the start; most of the 3D layer grew with it | [github.com/frebbs/Neon-Skimmer](https://github.com/frebbs/Neon-Skimmer) ([Releases](https://github.com/frebbs/Neon-Skimmer/releases)) |
| **Neon FPV** (a working name; archived) | A first-person shooter with Quake's movement across three worlds, five kinds of monster and three weapons. The lit pass, the brushes, the movement, the walking map and the world kit grew in it | [github.com/frebbs/Neon-FPV](https://github.com/frebbs/Neon-FPV) ([Releases](https://github.com/frebbs/Neon-FPV/releases)) |

Each game lives in its own repository and builds the engine from a folder beside it. A change to the engine is not
done until every one of them still builds, passes its tests and (for the two ported games) replays exactly as before.

<table>
  <tr>
    <td width="25%"><img src="docs/media/bulwark-boss-helix.jpg" alt="Neon Bulwark: the Helix Dreadnought boss firing over a row of shields, a gas giant above"><br><sub><b>Neon Bulwark</b>: six bosses, bonus stages and upgrades.</sub></td>
    <td width="25%"><img src="docs/media/thicket-grove-11.jpg" alt="Neon Thicket: chains of glowing orbs winding down through a dark crystal grove full of mushrooms"><br><sub><b>Neon Thicket</b>: chains of light through crystal groves.</sub></td>
    <td width="25%"><img src="docs/media/skimmer-world-7.jpg" alt="Neon Skimmer: the craft over REEF, islands in a glowing sea, a target locked and the minimap"><br><sub><b>Neon Skimmer</b>: a thrust craft over wrapping worlds.</sub></td>
    <td width="25%"><img src="docs/media/fpv-outpost.jpg" alt="Neon FPV: the desert outpost under a ringed planet, the plasma rifle in hand"><br><sub><b>Neon FPV</b>: first person, three worlds, five kinds of monster.</sub></td>
  </tr>
</table>

## ▸ Build from source

Needs Linux, CMake 3.25+, Ninja, a C17 compiler (GCC or Clang), SDL3, Python 3, and `glslc` (shaderc) or
`glslangValidator`.
```sh
git clone https://github.com/frebbs/Neon-Kit.git neon-kit
cd neon-kit
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/orbit/neon_orbit                       # also ./build/halls/neon_halls, ./build/arena/neon_arena, ./build/rooms/neon_rooms, ./build/sample/neon_sample
                                               # and the starters: ./build/starter_2d/neon_starter_2d, ./build/starter_projected/..., ./build/starter_depth/...
ctest --test-dir build --output-on-failure     # the engine's tests and every example's
```
Each example's program lands in `build/<folder>/` (a starter's in `build/starter_<kind>/`). A Debug build (`-DCMAKE_BUILD_TYPE=Debug`) has ASan and UBSan
(`-DNEON_SANITIZE=OFF` turns them off), the debug scenes and the snapshot recorder; CLion opens the folder as it is.
The README pictures and clips are made by `tools/capture_media.py` from `docs/media/shots-<game>.cfg` with a media
build (`-DNEON_MEDIA=ON`): [docs/README_STANDARD.md](docs/README_STANDARD.md), section 4.

## ▸ Make a game

**[docs/MAKING_A_GAME.md](docs/MAKING_A_GAME.md) is the guide**, written for a developer or an AI coding agent. It is
the contents of its chapters in `docs/guide/`:
[start](docs/guide/01-start.md) (which example to start from),
[the files and the tick](docs/guide/02-files-and-tick.md), [rules and lists](docs/guide/03-rules-and-lists.md),
[controls and settings](docs/guide/04-controls-and-settings.md), [screens and HUD](docs/guide/05-screens-and-hud.md),
[2D recipes](docs/guide/06-2d-recipes.md), [3D recipes](docs/guide/07-3d-recipes.md),
[testing](docs/guide/08-testing.md), [engine work](docs/guide/09-engine-work.md) and
[releases](docs/guide/10-releases.md) (with how a game presents itself, [docs/README_STANDARD.md](docs/README_STANDARD.md)).
A first-person game starts at [the 3D quick start](docs/guide/3d-quick-start.md), then
[the 3D world kit](docs/guide/3d-world-kit.md) and the chapters it links (the lit pass, solids and movement, walkers).
[docs/reference/](docs/reference/README.md) lists every public header of the engine, layer by layer, with its types and
functions.

**Start with one command.** A game is always C; three starters, one for each kind of game, are the smallest whole
game of their kind, and `tools/new_game.py` makes a new repository from one:
```sh
tools/new_game.py ../my-game --kind depth --name "My Game"   # or --kind 2d, --kind projected; --list shows them
cd ../my-game && cmake --preset debug && cmake --build build && ./build/kit/my_game/my_game
```
The script takes a tenth of a second; configuring and building the new game takes about two more on a fast machine, and
it runs and passes its tests at once, before a line of its own code.

<table>
  <tr>
    <td width="50%"><img src="docs/media/new-game-title.jpg" alt="The title screen of a game just made by new_game.py, NEON DEMO in pink neon above the engine's menu"><br><sub><b>A new game, seconds old:</b> <code>tools/new_game.py ../neon-demo --kind depth --name "Neon Demo"</code>, built and started: its name on the title, its own save folder, empty scores, and the depth starter ready to play under it.</sub></td>
  </tr>
</table>

| Kind | How it draws | Starter | Example |
|---|---|---|---|
| **2d** | flat, through the 2D batch | [`starters/2d`](starters/2d) | `sample/`, `arena/`, `rooms/` |
| **projected** | 3D in perspective through the 2D batch, sorted far to near: the neon-vector look | [`starters/projected`](starters/projected) | `orbit/` |
| **depth** | 3D in the lit, depth-buffered pass: rooms, sun, shadows, the world kit | [`starters/depth`](starters/depth) | `halls/` |

The new folder gets the starter's code under the game's own names, a `CMakeLists.txt` that finds the engine beside it,
presets, a `CLAUDE.md` with the working rules for an AI agent, and the documents (README, CHANGELOG, DESIGN, HANDOVER,
TECH_DEBT, ENGINE_CANDIDATES). Then: the [cookbook](docs/guide/) of its kind ("I want X: use Y", with code copied from the
games), the [reference](docs/reference/README.md) (every function with its comment), and the [diagrams](docs/diagrams/).
**The promise:** a game that builds on one engine version keeps building on the next; new things are added beside the
old ones and are optional.

## ▸ What's new

The work since the last release (0.20.2), coming as the next alpha of the example games:

**0.31** (2026-11-30): geometry kept on the GPU in the lit pass: meshes drawn by instancing and a height-field
ground drawn round the eye in rings (a CPU-bound 3D frame of 6.4 ms falls to 1.7 ms); the benchmark says whether a
frame waits for the CPU or the GPU, and how full the depth pass is.

**0.30** (2026-11-30): bodies that find their way through a maze; changes to a generated world that last; HOW TO PLAY
shows the player's own keys and pictures of the game's vector shapes; the world kit's events through one table; a rig's
limb frames for things held in a hand; box traces that slide past slanted edges; the media recorder's frame rate and a
run that waits for the game's moment; clang-tidy over the tests; steadier views and livelier bots in the starters.

**0.29** (2026-11-29): a new game in one command (`tools/new_game.py`) from three starters, 2D, 3D projected and 3D depth;
the guide by kind of game with cookbooks and diagrams; every public header explains each function, and the reference is
per function; the engine's sources by part, with a layering test; fixes the header pass found.
**0.28** (2026-11-29): first-person worlds. The lit, depth-buffered pass with sun shadows, point lights, fog and a sky;
posed solids; rooms of brushes, doors and lifts that move, and Quake's movement; a walking map for monsters; the 3D
world kit and a new example game built from it, Neon Halls.
**0.24 to 0.27** (2026-11-29): the input between ticks for mouse-look, a game's own shaders, the 3D world pieces from
Neon Skimmer and Neon Orbit (a wrapping height map, props, a minimap, a radar, a lock sight), and pieces that grew in one
game moved into the engine.

Nothing a game made on 0.20 has to change. [CHANGELOG.md](CHANGELOG.md) has every version back to 0.2, and what a
game must and may do for each.

## ▸ How it is made

Neon Kit and the games on it are made by a human director and an AI coding agent working together: features are
proposed, built and tested by the agent, then played and approved by the director. The engine started as the layer two
finished games had both needed and had rebuilt by copying; it grows when a game needs something another game could
use, and pieces that grew in one game move into it. The plan and its milestones are in [PLAN.md](PLAN.md), the
shortcuts taken knowingly in [TECH_DEBT.md](TECH_DEBT.md). The code doubles as a way to learn C: every file starts by
saying its job, and the comments explain ownership, lifetimes and pointers for a reader with basic C.

The engine and its example games have no art or music files: every picture of them above is drawn by the engine (vectors
and the lit pass), every sound made by the synth. Built and tested on one machine: a Ryzen 9 9950X, 64 GB, a Radeon RX 7900 XT, three 4K
screens, Arch Linux with KDE on Wayland ([docs/HARDWARE.md](docs/HARDWARE.md)).

## ▸ Licence and credits

Code: MIT ([LICENSE](LICENSE)). Third-party code: [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md). The art in the
pictures of Neon Bulwark, Neon Thicket, Neon Skimmer and Neon FPV belongs to those games and is licensed under CC BY-NC 4.0 (see
`assets/LICENSE` in each, with every prompt, seed and model in `assets/SOURCES.md`); the MIT licence here does not
cover it.
