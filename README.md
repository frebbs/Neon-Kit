# Neon Kit

A small engine for building 80s-arcade-style games in code, in **C17 with SDL3** (SDL_GPU on Vulkan), grown from two
finished games: [Neon Bulwark](https://github.com/frebbs/Neon-Bulwark) and [Neon Thicket](https://github.com/frebbs/Neon-Thicket).

> **Status: engine 0.14.** Three small games of three kinds are built on it and tested with it: a fixed shooter, a scrolling side view with gravity and generated land, and top-down rooms and mazes. Since 0.8 it also draws 3D worlds in perspective, with generated pictures on them and mouse-look, grown with Neon Skimmer (below). Next: players and agents (K3), then porting the two games it grew out of. [PLAN.md](PLAN.md) has the milestones, [ARCHITECTURE.md](ARCHITECTURE.md) the layout, [CHANGELOG.md](CHANGELOG.md) what each version changed.

## The example games
The engine ships with vector shapes and basic logic only: these are its own games, as they look out of the box. Art is a game's
business, added while it is built.

<p align="center">
  <img src="docs/media/arena-clip.webp" alt="The arena game: a stick man walks and shoots through a generated world" width="800"><br>
  <sub><b>arena/</b>: a side view with gravity. The land (hills, plateaus, pools, bridges) is generated as the camera follows the figure; crates break, walkers and flyers come in waves.</sub>
</p>

<table>
  <tr>
    <td width="50%"><img src="docs/media/arena-world.jpg" alt="The arena game"><br><sub><b>arena/</b>: trees and crates are made of basic parts; the HUD is placed by anchors.</sub></td>
    <td width="50%"><img src="docs/media/arena-wide.jpg" alt="The arena game zoomed out, its HUD along the bottom"><br><sub>The same game with two lines of its tuning file changed: zoomed out, the HUD along the bottom.</sub></td>
  </tr>
  <tr>
    <td><img src="docs/media/rooms-maze.jpg" alt="The rooms game: a generated map with chests"><br><sub><b>rooms/</b>: top-down. A map of rooms and corridors generated from a seed, several screens big; crawlers find the way round the walls; click to walk; a key to find and carry to a locked chest.</sub></td>
    <td><img src="docs/media/rooms-game.jpg" alt="The rooms game: a hand-made room"><br><sub>The same game's hand-made rooms: written as text, one screen each.</sub></td>
  </tr>
  <tr>
    <td><img src="docs/media/sample-game.jpg" alt="The sample game"><br><sub><b>sample/</b>: a fixed shooter, and the template a new game starts from.</sub></td>
    <td></td>
  </tr>
</table>

## Built on it: Neon Skimmer (3D)
The first game built on the engine from the start ([Neon Skimmer on GitHub](https://github.com/frebbs/Neon-Skimmer)),
made to find out what the engine lacks: a heavy thrust craft skims a generated
landscape that wraps at its edges, shooting a crimson blight off the land before it takes too much of it. Everything it
needed that another game could use came back into the engine: the 3D view and far-to-near drawing (`render3d/`, 0.8),
textured triangles, the atlas mode, billboards and mouse-look (0.9), its own actions and controls (0.10), its own
settings, analog triggers, 3D particles and the spreading grid that runs the blight (0.11). Its pictures are generated
(land textures, the landing pad, the trees) and laid on the projected land; the craft, the shots and the HUD stay neon
vectors. A game crosses five worlds of three sectors each, every sector a new land: VERDANT, DUNES, REEF, CRAGS and FROST,
each with its own land, colours, trees, wind and blight.

<p align="center">
  <img src="docs/media/skimmer-clip.webp" alt="Neon Skimmer: the craft shoots the crimson blight off a hillside" width="800"><br>
  <sub><b>Neon Skimmer</b>: mouse-look and aim, the height hold, shots falling where the box on the ground says; the map in the corner shows the blight across the world.</sub>
</p>

<p align="center">
  <img src="docs/media/skimmer-pictures-vs-vectors.webp" alt="The same moment with pictures and as neon vectors" width="800"><br>
  <sub>The same game, frame for frame: generated pictures on the land (left) and the neon wireframe every game keeps as its fallback (right).</sub>
</p>

<p align="center">
  <img src="docs/media/skimmer-worlds.jpg" alt="The five worlds of Neon Skimmer as neon vectors" width="800"><br>
  <sub>The five worlds as neon vectors: VERDANT, DUNES, REEF (top), CRAGS, FROST and a new world's intro (bottom). Exhaust trails under the craft (3D particles, 0.11).</sub>
</p>

<table>
  <tr>
    <td width="50%"><img src="docs/media/skimmer-blight.jpg" alt="The blight spreading over a ridge"><br><sub>The blight spreads tile by tile over the land (a spreading grid) and into the trees.</sub></td>
    <td width="50%"><img src="docs/media/skimmer-pad.jpg" alt="The craft over a landing pad by a forest"><br><sub>A landing pad: the blight never reaches it. The trees are pictures standing in the 3D view (billboards).</sub></td>
  </tr>
  <tr>
    <td><img src="docs/media/skimmer-hill.jpg" alt="Shooting the blight on a hillside"><br><sub>Textured tiles lit by their slope, drawn far to near with no depth buffer, in one draw run (the atlas mode).</sub></td>
    <td><img src="docs/media/skimmer-vectors.jpg" alt="The same scene as neon vectors"><br><sub>GRAPHICS set to VECTOR: the 3D world as neon lines.</sub></td>
  </tr>
</table>

## What's new
**0.14** (2026-11-28): the mouse wheel as a bindable input, aiming a falling shot at a moving target with a
target lock (`physics/aim3d.h`), a weapon rack with ammo and levels (`systems/rack.h`), and a tidy check that runs
on every core. Nothing a game made on 0.13 has to change.
**0.13** (2026-11-28): what the next 3D games need. Near-plane clipping, so a first-person view has no holes where
a wall passes the camera; full orientation (quaternions, a camera that rolls, meshes turned any way round, back-face
culling) for craft that bank and tumble; 3D collisions (balls, boxes, capsules, cylinders, rays, swept balls and
sliding along walls); and a renderer that only collects vertices, so a game can test its own drawing without a window.
All new files beside the old ones: nothing a game made on 0.12 has to change.
**0.12** (2026-11-28): the second acceptance test. Neon Bulwark, the other finished game the engine grew from, now builds
on it from its own repository with the same replay fingerprint. What it needed that any game could use: a benchmark
(`NEON_BENCH=1`: the game measures itself scene by scene), craft opened by achievements, helpers shared by a game's
tests, and a tuning list in parts. Nothing a game made on 0.11 has to change.
**0.11** (2026-11-28): a game's own settings on the settings screen (saved, in its words), analog triggers
(`input_amount`), 3D particles (sparks, glows, smoke sorted with the scene) and a spreading grid (`physics/spread.h`).
Nothing a game made on 0.10 has to change.
**0.10** (2026-11-28): the game decides its controls. A game lists its actions and axes, in its own words, with default
keys, pad buttons and mouse buttons; the engine handles every device, the rebinding and a controls screen laid out as a
table; mouse buttons are bindable. The controls screen can now be left with BACK or Esc. Nothing a game made on 0.9 has
to change.
**0.9** (2026-11-28): 3D games. Textured triangles, an atlas mode that keeps a textured, depth-sorted scene in one
draw run, billboards (upright pictures facing the camera), and mouse-look (a captured pointer and its motion per tick)
with the right stick. Nothing a game made on 0.8 has to change.
**0.8** (2026-11-28): 3D views. A perspective camera, drawing far to near without a depth buffer, and 3D vector
shapes, for a game that shows its world in perspective; taken from Neon Skimmer, a game built on the engine to find what it
lacks. Nothing a game made on 0.7 has to change.
**0.7** (2026-11-28): the acceptance test. Neon Thicket, the finished game the engine was first taken from, now builds on the
engine from its own repository and plays as it did (the same replay fingerprint). What it needed came back as optional parts:
streamed and 4K art, a game's own sounds and music, and a handful of hooks. Nothing a game made on 0.6 has to change.
**0.6** (2026-11-28): a cleaner line between engine and game. The engine keeps its own numbers, with defaults a game may
override, and owns the modes and difficulty levels; the words on its screens come from the game. A game made on 0.5 has two
things to change: [CHANGELOG.md](CHANGELOG.md) says what.
**0.5** (2026-11-28): point and click. The mouse works in every menu; an inventory with a row of slots; lines a character
says and names under the pointer. Nothing a game made on 0.4 has to change.
**0.4** (2026-11-28): top-down worlds. Tile maps up to 128 x 72 cells that a game can change; rooms and corridors generated
from a seed; path-finding round the walls, for enemies and for click-to-walk. Nothing a game made on 0.3 has to change.
**0.3** (2026-11-28): worlds bigger than the screen. A camera that follows and zooms; land with water and bridges, generated
chunk by chunk as the game moves; solid blocks and vector shapes to make objects from; the mouse; a HUD placed by anchors.
Nothing a game made on 0.2 has to change.
**0.2**: a game lists its images and the engine loads them, each with a vector fallback; gravity and land; rooms of cells; a
JUMP action; engine versions. [CHANGELOG.md](CHANGELOG.md) has every version, and what a game must and may do for each.

## Build and run
Needs SDL3, CMake, Ninja, a C17 compiler, Python 3 and `glslc` (shaderc), on Linux.
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/sample/neon_sample                    # the sample game: arrows or WASD move, Ctrl fires, Esc pauses
./build/arena/neon_arena                      # side view with gravity: walk, Space jumps, Ctrl or the mouse fires; the mouse aims
./build/rooms/neon_rooms                      # top-down rooms: walk eight ways, Ctrl fires the way you face
ctest --test-dir build --output-on-failure
```
Three games are built, one of each kind the engine is meant for: `sample/` (a fixed shooter, and the engine's test bed), `arena/` (a side view with gravity and uneven land) and `rooms/` (top-down rooms with walls). None ships art or music yet: they draw vector shapes, use the built-in synth and log the files they did not find.

## Making a game
**[docs/MAKING_A_GAME.md](docs/MAKING_A_GAME.md) is the guide**, written for a developer or an AI coding agent: which example to
start from, the files of a game, how a tick works, recipes, and how to test and look at the game.

In short: a game is a folder like `sample/`: its code and lists in `game/`, its numbers in `data/tuning.cfg`, its achievements in
`data/achievements.txt`, its tests in `tests/`, and a `game.cmake` naming its sources. Copy the nearest example, give it its own
names in `game/game_info.h` (the save folder above all) and `game.cmake`, and add its folder to the games CMake builds:
```sh
cmake -S . -B build -G Ninja -DNEON_GAMES="sample;/path/to/mygame"
```

## What it is

A code-first engine: no editor, no scripting language, no entity system. A game is C files and data files in its own
folder, which suits building with an AI coding agent. It started as the layer both games needed and rebuilt by copying:

- **Platform:** window, GPU renderer with HDR bloom, a vector font, a retro synth and a music mixer, input with rebinding
  for keyboard and gamepad.
- **Game kit:** a state stack, menus and toasts, an event bus, a tuning file that is baked into the build, save files,
  hi-score tables, data-driven achievements and lifetime stats.
- **Test and bot harness:** rules that run headless and deterministically (same seed + same inputs = same game), a
  replay fingerprint, and bots that play through the same input path as a person.
- **Asset pipeline and process:** scripts for generating, processing and recording every sprite, sound, music loop
  and video clip, the capture tools for README media, the publish kit that cleans a repo for GitHub, and the working
  rules and document set for building a game with an AI coding agent.

## Where it came from: two finished games
These pictures come from the two games this code was taken out of, [Neon Bulwark](https://github.com/frebbs/Neon-Bulwark) and
[Neon Thicket](https://github.com/frebbs/Neon-Thicket). Everything in them that is not the games' own art and rules is in the kit.

<p align="center">
  <img src="docs/media/thicket-gameplay.webp" alt="Neon Thicket: sprites, particles and bloom over an animated backdrop" width="720"><br>
  <sub>Sprites, particles and HDR bloom over an animated backdrop, with the HUD in the vector font (Neon Thicket).</sub>
</p>
<p align="center">
  <img src="docs/media/bulwark-sprites-vs-vectors.webp" alt="Neon Bulwark: the same boss fight drawn with sprites and with vectors" width="830"><br>
  <sub>One game, two renderers: the same fight drawn with sprites (left) and with neon vectors (right) (Neon Bulwark).</sub>
</p>

<table>
  <tr>
    <td width="50%"><img src="docs/media/bulwark-title.jpg" alt="Neon Bulwark title screen"><br><sub>Title menu: the state stack, menus and the glowing vector font (Neon Bulwark).</sub></td>
    <td width="50%"><img src="docs/media/thicket-launch.jpg" alt="Neon Thicket launch screen"><br><sub>Launch screen: mode, difficulty and craft, over an animated backdrop (Neon Thicket).</sub></td>
  </tr>
  <tr>
    <td><img src="docs/media/bulwark-achievements.jpg" alt="Neon Bulwark achievements screen"><br><sub>Achievements read from a data file, with icons and a scrolling list (Neon Bulwark).</sub></td>
    <td><img src="docs/media/thicket-stats.jpg" alt="Neon Thicket lifetime stats screen"><br><sub>Lifetime stats, kept in the save file (Neon Thicket).</sub></td>
  </tr>
  <tr>
    <td><img src="docs/media/bulwark-high-scores.jpg" alt="Neon Bulwark high-score tables"><br><sub>High-score tables, one for each mode and difficulty (Neon Bulwark).</sub></td>
    <td><img src="docs/media/thicket-how-to-play.jpg" alt="Neon Thicket how-to-play page"><br><sub>How-to-play pages: the screen is the kit's, the rows are the game's (Neon Thicket).</sub></td>
  </tr>
  <tr>
    <td><img src="docs/media/bulwark-boss-hive.jpg" alt="Neon Bulwark boss fight"><br><sub>A boss fight: sprites over a painted backdrop, a health bar and the HUD (Neon Bulwark).</sub></td>
    <td><img src="docs/media/thicket-surge.jpg" alt="Neon Thicket busy wave with a power-up active"><br><sub>A busy wave: many glowing sprites, timed power-up bars and bloom (Neon Thicket).</sub></td>
  </tr>
</table>

The art in the two games' pictures belongs to those games and is licensed under CC BY-NC 4.0 (see `assets/LICENSE` in each game); the kit's MIT licence does not cover it.

## Hardware
Built and tested on one machine: a Ryzen 9 9950X, 64 GB, a Radeon RX 7900 XT (20 GB), three 4K screens, Arch Linux with KDE on Wayland; assets are generated on the same GPU with a local ComfyUI. Details in [docs/HARDWARE.md](docs/HARDWARE.md).

## Licence
Code: MIT (see [LICENSE](LICENSE)).
