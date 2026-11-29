<h1 align="center">N E O N &nbsp; K I T</h1>

<p align="center"><b>An engine for arcade games written in code.</b><br>
Neon vectors, HDR bloom, 2D and 3D worlds, and everything a finished game needs round its rules.</p>

<p align="center">
  <img src="docs/media/skimmer-clip.webp" alt="Neon Skimmer, a 3D game built on Neon Kit: a craft shoots a crimson blight off a neon landscape" width="800">
</p>

<p align="center"><sub>C17 &middot; SDL3 &middot; SDL_GPU on Vulkan &middot; no editor, no scripting &middot; Linux &middot; engine 0.19</sub></p>

---

Neon Kit owns the window, the renderer, the sound, the menus, the settings, the save files, the controls and the test
runner. **A game is a folder of C files and data files**: its rules, its drawing and a few lists. There is no editor
and no scripting language, which is what makes it a good fit for building a game with an AI coding agent: everything
is text, everything is tested, and the same seed and the same input always give the same game.

Four games run on it today: two finished 2D shooters ([Neon Bulwark](https://github.com/frebbs/Neon-Bulwark),
[Neon Thicket](https://github.com/frebbs/Neon-Thicket)), a 3D thrust-craft game
([Neon Skimmer](https://github.com/frebbs/Neon-Skimmer), above) and the four small example games in this repository,
one of them in 3D.

## ▸ What it can do

### Worlds that scroll, generated as you walk

<p align="center">
  <img src="docs/media/arena-clip.webp" alt="The arena example: an armoured figure walks and fires through generated hills, trees and far ridges" width="800"><br>
  <sub><b>arena/</b>, one of the example games, exactly as it ships: no image files, only vectors.</sub>
</p>

A side view with gravity. The land (hills, plateaus, pools, bridges) is generated chunk by chunk from a seed as the
camera follows the figure; far ridges slide past at their own speeds (parallax); trees, bushes, grass and rocks are
placed by a repeatable hash of where they stand, so nothing is stored and everything is the same when you come back.
The figure's legs and arms bend at the knee and the elbow; crates break, walkers and flyers come in waves.

<table>
  <tr>
    <td width="50%"><img src="docs/media/arena-world.jpg" alt="The arena: a plateau, pines and broad trees under a ringed planet"><br><sub>Dark fills with neon outlines: a far thing is hidden by a near one without a single image.</sub></td>
    <td width="50%"><img src="docs/media/arena-fight.jpg" alt="The arena: the figure fires downhill at walkers while a flyer dives"><br><sub>Slopes that are walked or are walls, shots at any angle with the mouse, HDR bloom on every line.</sub></td>
  </tr>
</table>

### Worlds in 3D, with no depth buffer

Since 0.8 the engine draws 3D worlds in perspective through the same 2D renderer: a camera, far-to-near drawing, 3D
vector shapes, billboards, particles, clipping at the camera, full orientation (quaternions, a camera that rolls) and
3D collisions. [Neon Skimmer](https://github.com/frebbs/Neon-Skimmer) is the game it grew with: a heavy craft over a
landscape that wraps at its edges, five worlds, three craft, five weapons, enemies with a target lock.

<p align="center">
  <img src="docs/media/skimmer-enemies.webp" alt="Neon Skimmer: a hunter's attack run, the lock brackets and the lead sight" width="800"><br>
  <sub><b>Neon Skimmer:</b> a hunter's attack run. The brackets lock, and a ring shows where a falling shot will meet it (<code>physics/aim3d.h</code>).</sub>
</p>

<table>
  <tr>
    <td width="33%"><img src="docs/media/skimmer-dunes.jpg" alt="DUNES"><br><sub><b>DUNES:</b> no sea, no shelter, a wind that pushes.</sub></td>
    <td width="33%"><img src="docs/media/skimmer-reef.jpg" alt="REEF"><br><sub><b>REEF:</b> islands in a glowing sea.</sub></td>
    <td width="33%"><img src="docs/media/skimmer-crags.jpg" alt="CRAGS"><br><sub><b>CRAGS:</b> high peaks and narrow valleys.</sub></td>
  </tr>
  <tr>
    <td><img src="docs/media/skimmer-frost.jpg" alt="FROST"><br><sub><b>FROST:</b> ice fields; the blight spreads tile by tile (<code>physics/spread.h</code>).</sub></td>
    <td><img src="docs/media/skimmer-lock.jpg" alt="The target lock"><br><sub><b>Target lock</b> on a hunter, the map and the weapon rack in the HUD.</sub></td>
    <td><img src="docs/media/skimmer-craft.jpg" alt="The craft among trees"><br><sub><b>3D vector shapes</b> lit by their slope: the craft, pines, a crystal.</sub></td>
  </tr>
</table>

### A fighter that flies every way up

`orbit/` is the engine's 3D example in this repository, and its showcase: a fighter that yaws, pitches and **rolls**
round a ring station in orbit round a gas giant, seen from a camera that banks with it. Raiders hunt it and lead
their shots; bombers dive at the ring and seed a swarm that spreads over its hull; mines arm as it comes near; rocks
tumble and break into smaller ones, the smallest leaving power cells to fly through the dock in the station's hub.
Almost every part of the engine is in it, and the tests drive it all headless.

<p align="center">
  <img src="docs/media/orbit-clip.webp" alt="Neon Orbit: the fighter dives through the dock in the station's hub, carrying three power cells" width="800"><br>
  <sub><b>Neon Orbit:</b> a dive through the station's dock with three power cells. The walls reach past the camera and are cut at its near plane (<code>view3r_line</code>, <code>view3r_triangle</code>); the cells scrub the swarm off the hull.</sub>
</p>

<table>
  <tr>
    <td width="33%"><img src="docs/media/orbit-ring.jpg" alt="The ring's hull with the swarm on it"><br><sub><b>The swarm</b> on the ring: a spreading grid (<code>physics/spread.h</code>) laid on a torus, so it wraps both ways.</sub></td>
    <td width="33%"><img src="docs/media/orbit-fight.jpg" alt="A raider in the lock brackets"><br><sub><b>The lock</b> closing on a foe, the ring where to aim, arrows to bombers off the screen, the radar in the fighter's own axes.</sub></td>
    <td width="33%"><img src="docs/media/orbit-title.jpg" alt="Neon Orbit title screen over the turning station"><br><sub><b>The menus</b> over the station turning in 3D, from a camera that circles it and rolls.</sub></td>
  </tr>
</table>

### Vectors first, pictures when a game has them

Every thing drawn has a vector shape. A picture is one optional line in a game's art list, and one setting switches
between the two, frame for frame. The engine and its example games ship no images at all.

<p align="center">
  <img src="docs/media/skimmer-pictures-vs-vectors.webp" alt="Neon Skimmer: the same moment with generated pictures and as neon vectors" width="800"><br>
  <sub>The same frames with generated pictures on the land (left) and as neon vectors (right) (Neon Skimmer).</sub>
</p>
<p align="center">
  <img src="docs/media/bulwark-sprites-vs-vectors.webp" alt="Neon Bulwark: the same boss fight drawn with sprites and with vectors" width="800"><br>
  <sub>One game, two looks: the same boss fight with sprites and with vectors (Neon Bulwark).</sub>
</p>

### Top-down rooms and mazes

<table>
  <tr>
    <td width="50%"><img src="docs/media/rooms-maze.jpg" alt="The rooms example: a generated map with chests"><br><sub><b>rooms/</b>: a map of rooms and corridors generated from a seed, several screens big. Crawlers find the way round the walls; click to walk; a key to carry to a locked chest.</sub></td>
    <td width="50%"><img src="docs/media/rooms-game.jpg" alt="The rooms example: a hand-made room"><br><sub>The same game's hand-made rooms, written as text in the code: one screen each.</sub></td>
  </tr>
</table>

### Everything round the game

The parts every finished arcade game needs, and nobody wants to write twice: a title, a launch screen, pause,
settings, accessibility, rebindable controls, how-to-play pages, achievements, lifetime stats and high-score tables.
A game supplies its words and its lists; the screens are the engine's.

<table>
  <tr>
    <td width="50%"><img src="docs/media/bulwark-title.jpg" alt="Neon Bulwark title screen"><br><sub>A title menu in the glowing vector font; keys, gamepad and mouse (Neon Bulwark).</sub></td>
    <td width="50%"><img src="docs/media/thicket-launch.jpg" alt="Neon Thicket launch screen"><br><sub>Launch: mode, difficulty and craft, over an animated backdrop (Neon Thicket).</sub></td>
  </tr>
  <tr>
    <td><img src="docs/media/bulwark-achievements.jpg" alt="Neon Bulwark achievements"><br><sub>Achievements read from a data file, with icons and progress (Neon Bulwark).</sub></td>
    <td><img src="docs/media/thicket-how-to-play.jpg" alt="Neon Thicket how-to-play page"><br><sub>How-to-play pages: the screen is the engine's, the rows are the game's (Neon Thicket).</sub></td>
  </tr>
  <tr>
    <td><img src="docs/media/bulwark-high-scores.jpg" alt="Neon Bulwark high-score tables"><br><sub>High-score tables for every mode and difficulty, and a Daily run from the date (Neon Bulwark).</sub></td>
    <td><img src="docs/media/thicket-stats.jpg" alt="Neon Thicket lifetime stats"><br><sub>Lifetime stats, kept between sessions (Neon Thicket).</sub></td>
  </tr>
</table>

## ▸ The feature list

| | |
|---|---|
| **Drawing** | An SDL_GPU renderer that batches shapes; HDR bloom and an optional CRT filter; neon lines; a vector font; particles; a camera that follows, clamps and zooms; shapes made of lines, boxes and rings; parallax ridges; sprites, animation strips, streamed and 4K images, each with a vector fallback |
| **3D** | A perspective camera (and one that rolls); far-to-near drawing with no depth buffer; 3D vector meshes, lit and turned any way round, with back-face culling; near-plane clipping for first-person views; billboards; textured triangles in one draw run (an atlas mode); 3D particles |
| **Worlds** | Land as a height map with water and bridges, generated chunk by chunk; solid blocks; tile maps up to 128 x 72 cells, generated rooms and corridors, path-finding round the walls; a spreading grid (fire, blight) |
| **Physics** | Bodies with gravity, slopes and jumps; sliding along walls; 3D collisions (balls, boxes, capsules, cylinders, rays, swept balls); aiming a falling shot at a moving target, with a target lock |
| **Controls** | Keyboard, gamepad and mouse (buttons and wheel); a game lists its own actions in its own words; rebinding on a controls screen built from that list; analog sticks and triggers; mouse-look |
| **Sound** | A mixer; a retro synth whose sounds are data; music streamed from OGG on its own thread; sounds played by the game's events, panned by where they happen |
| **Game kit** | A stack of screens; menus and toasts; an event bus; three modes (Classic, Endless, a Daily run) and four difficulties; a tuning file baked into the build and reloaded with a key while playing; save files; a game's own settings; an inventory, speech lines and labels for point and click; a weapon rack |
| **Accessibility** | Reduced flashing, a colour aid (danger told by shape, not hue), a larger HUD, game speed, autofire |
| **Tests and tools** | Rules that run headless and deterministic; a replay fingerprint that proves a refactor changed nothing; bots that play through the same input path as a person; a renderer that only collects vertices, for testing drawing; snapshot runs that save frames and clips; a benchmark; zero warnings, clang-tidy, ASan and UBSan, and size limits on every file and function, all checked by the build |

[ARCHITECTURE.md](ARCHITECTURE.md) has the layout and what the engine asks of a game; [CHANGELOG.md](CHANGELOG.md)
has what each version added.

## ▸ Games built on it

| Game | What it is | Where |
|---|---|---|
| **Neon Skimmer** | A 3D thrust-craft shooter over generated, wrapping worlds. The first game written on the engine from the start; most of the 3D layer grew with it | [github.com/frebbs/Neon-Skimmer](https://github.com/frebbs/Neon-Skimmer) |
| **Neon Bulwark** | A fixed shooter with six bosses, bonus stages, power-ups and upgrades. One of the two finished games the engine was taken out of, now built on it with its rules unchanged | [github.com/frebbs/Neon-Bulwark](https://github.com/frebbs/Neon-Bulwark) |
| **Neon Thicket** | Chains of light winding down through a crystal thicket; five groves and their guardians. The other of the two, ported the same way | [github.com/frebbs/Neon-Thicket](https://github.com/frebbs/Neon-Thicket) |
| **orbit/**, **arena/**, **rooms/**, **sample/** | The example games here: a fighter that flies every way up round a ring station (3D), a scrolling side view with gravity, top-down rooms and mazes, and a fixed shooter that is the template a new game starts from | this repository |

Each game lives in its own repository and builds the engine from a folder beside it. A change to the engine is not
done until every one of them still builds, passes its tests and (for the two ported games) replays exactly as before.

<p align="center">
  <img src="docs/media/thicket-gameplay.webp" alt="Neon Thicket: sprites, particles and bloom over an animated backdrop" width="720"><br>
  <sub>Neon Thicket: sprites, particles and bloom over an animated backdrop.</sub>
</p>

<table>
  <tr>
    <td width="33%"><img src="docs/media/bulwark-boss-hive.jpg" alt="Neon Bulwark boss fight"><br><sub><b>Neon Bulwark:</b> a boss fight, its health bar and the HUD.</sub></td>
    <td width="33%"><img src="docs/media/thicket-surge.jpg" alt="Neon Thicket: a busy wave with a power-up active"><br><sub><b>Neon Thicket:</b> a busy wave with timed power-up bars.</sub></td>
    <td width="33%"><img src="docs/media/sample-game.jpg" alt="The sample game"><br><sub><b>sample/</b>: the fixed shooter a new game starts from.</sub></td>
  </tr>
</table>

## ▸ Build and run

Needs SDL3, CMake 3.25+, Ninja, a C17 compiler, Python 3 and `glslc` (shaderc), on Linux.
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/arena/neon_arena      # side view with gravity: walk, Space jumps, Ctrl or the mouse fires; the mouse aims
./build/rooms/neon_rooms      # top-down rooms: walk eight ways, Ctrl fires the way you face; click to walk
./build/sample/neon_sample    # the template: arrows or WASD move, Ctrl fires, Esc pauses
./build/orbit/neon_orbit      # 3D: the mouse turns, W / S thrust and brake, Q / E roll, the left button fires, the wheel picks a weapon
ctest --test-dir build --output-on-failure
```
The example games ship no art or music: they draw vector shapes, use the built-in synth and log the files they did
not find. Leave one alone at its title and its bot plays a demo.

## ▸ Make a game

**[docs/MAKING_A_GAME.md](docs/MAKING_A_GAME.md) is the guide**, written for a developer or an AI coding agent: which
example to start from, the files of a game, how a tick works, a recipe for every engine feature, and how to test and
look at the game.

In short: copy the nearest example. A game is its code and lists in `game/`, its numbers in `data/tuning.cfg`, its
achievements in `data/achievements.txt`, its tests in `tests/`, and a `game.cmake` naming its sources and the engine
version it needs. Give it its own names in `game/game_info.h` and build it with the engine:
```sh
cmake -S . -B build -G Ninja -DNEON_GAMES="sample;/path/to/mygame"
```
A game in its own repository does the same from its side with a few lines of CMake (the three games above are the
worked examples). **The promise:** a game that builds on one engine version keeps building on the next; new things are
added beside the old ones and are optional.

## ▸ What's new
**0.19** (2026-11-29): a spreading grid of up to 256 x 256 cells (`physics/spread.h`). Nothing a game made on 0.18
has to change.
**0.18** (2026-11-29): a mark on a high-score entry, so one table can tell apart runs played with help
(`GAME_SCORE_MARK`, `GAME_SCORE_MARK_WORD`). Nothing a game made on 0.17 has to change.
**0.17** (2026-11-29): a fourth mode, a campaign of missions a game makes by hand, with its own score tables; the
modes a game offers come from its `modes.def`; records kept in the stats file but not shown, and the `GAME_READ_STATS`
hook. Nothing a game made on 0.16 has to change.
**0.16** (2026-11-29): a 3D example game, and what it needed. Neon Orbit (`orbit/`): a fighter that flies every way
up round a ring station, built to show the engine's parts together. For it the engine draws clipped lines and
triangles and 3D particles through a camera that rolls (`view3r_line`, `view3r_triangle`, `particle3_draw_roll`).
Nothing a game made on 0.15 has to change.
**0.15** (2026-11-28): scenery for side-view worlds. `render/parallax.h`: ridges of far hills from a seed that slide
slower than the world, and a repeatable hash for scattering looks-only things. The arena example uses both: a sky, a
ringed planet, three ridges, three kinds of tree, bushes, rocks and grass, and an armoured figure with limbs that bend
in place of its stick man. Nothing a game made on 0.14 has to change.
**0.14** (2026-11-28): the mouse wheel as a bindable input, aiming a falling shot at a moving target with a
target lock (`physics/aim3d.h`), a weapon rack with ammo and levels (`systems/rack.h`), and a tidy check that runs
on every core. Nothing a game made on 0.13 has to change.
**0.13** (2026-11-28): what the next 3D games need. Near-plane clipping, so a first-person view has no holes where
a wall passes the camera; full orientation (quaternions, a camera that rolls, meshes turned any way round, back-face
culling) for craft that bank and tumble; 3D collisions (balls, boxes, capsules, cylinders, rays, swept balls and
sliding along walls); and a renderer that only collects vertices, so a game can test its own drawing without a window.
All new files beside the old ones: nothing a game made on 0.12 has to change.

[CHANGELOG.md](CHANGELOG.md) has every version back to 0.2, and what a game must and may do for each.

## ▸ How it is made

Neon Kit and the games on it are made by a human director and an AI coding agent working together: features are
proposed, built and tested by the agent, then played and approved by the director. The engine started as the layer two
finished games had both needed and had rebuilt by copying; it grows only when a game needs something another game
could use. The plan and its milestones are in [PLAN.md](PLAN.md), the shortcuts taken knowingly in
[TECH_DEBT.md](TECH_DEBT.md). The code doubles as a way to learn C: every file starts by saying its job, and the
comments explain ownership, lifetimes and pointers for a reader with basic C.

Built and tested on one machine: a Ryzen 9 9950X, 64 GB, a Radeon RX 7900 XT, three 4K screens, Arch Linux with KDE on
Wayland ([docs/HARDWARE.md](docs/HARDWARE.md)).

## ▸ Licence

Code: MIT ([LICENSE](LICENSE)). The art in the pictures of Neon Bulwark, Neon Thicket and Neon Skimmer belongs to those
games and is licensed under CC BY-NC 4.0 (see `assets/LICENSE` in each); the MIT licence here does not cover it.
