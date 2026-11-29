<h1 align="center">N E O N &nbsp; K I T</h1>

<p align="center"><b>An engine for arcade games written in code.</b><br>
Neon vectors, HDR bloom, 2D and 3D worlds, and everything a finished game needs round its rules.</p>

<p align="center">
  <img src="docs/media/orbit-hero.webp" alt="Neon Orbit, the engine's 3D example: a fighter locks on to raiders beside a ring station with a magenta swarm on its hull" width="800"><br>
  <sub><b>Neon Orbit</b>, the 3D example game in this repository: no image files, every line a vector.</sub>
</p>

<p align="center"><sub>C17 &middot; SDL3 &middot; SDL_GPU on Vulkan &middot; no editor, no scripting &middot; Linux &middot; engine 0.19</sub></p>

---

Neon Kit owns the window, the renderer, the sound, the menus, the settings, the save files, the controls and the test
runner. **A game is a folder of C files and data files**: its rules, its drawing and a few lists. There is no editor
and no scripting language, which is what makes it a good fit for building a game with an AI coding agent: everything
is text, everything is tested, and the same seed and the same input always give the same game.

Three published games run on it ([Neon Bulwark](https://github.com/frebbs/Neon-Bulwark),
[Neon Thicket](https://github.com/frebbs/Neon-Thicket), [Neon Skimmer](https://github.com/frebbs/Neon-Skimmer)), and
four example games live in this repository. The newest of them shows the engine at its fullest.

## ▸ Neon Orbit: the whole engine in one game

A fighter flies every way up (it yaws, pitches and **rolls**) round THE SPINDLE, a ring station in orbit round a gas
giant, seen from a camera that banks with it. It is one small game, `orbit/`, built to use as much of the engine as a
game sensibly can, and to show how those parts fit together. Run it with `./build/orbit/neon_orbit`; leave it at the
title and its bot plays.

- **Raiders** hunt you and fire where you are going to be, not where you are.
- **Bombers** dive at the ring. One that reaches it seeds a **swarm** that spreads over the hull, cell by cell. If the
  swarm holds a third of the ring, the station is lost.
- **Mines** drift in clusters and arm when you come near: keep moving, or shoot them first.
- **Rocks** tumble past and break into smaller ones. The smallest leave **power cells**; carry them through the
  **dock** in the station's hub and each one scrubs a patch of the swarm off the hull.
- Four weapons in a rack (pulse, fan, seeker, flak), crates that fill and upgrade them, a **target lock** whose ring
  shows where to aim, a radar, the station's radio, three fighters, three modes and seventeen achievements.

<p align="center">
  <img src="docs/media/orbit-clip.webp" alt="Neon Orbit: the fighter dives through the dock in the station's hub, carrying three power cells" width="800"><br>
  <sub>A dive through the dock with three cells. The walls reach past the camera and are cut at its near plane, so nothing vanishes as you pass; the swarm falls from 17% to 9%.</sub>
</p>

<table>
  <tr>
    <td width="33%"><img src="docs/media/orbit-cockpit.jpg" alt="The cockpit view inside the dock"><br><sub><b>Cockpit view</b> inside the dock: a first-person tunnel through a camera that rolls (<code>view3r_line</code>, <code>view3r_triangle</code>).</sub></td>
    <td width="33%"><img src="docs/media/orbit-fight.jpg" alt="A raider in the lock brackets over the gas giant"><br><sub><b>The lock</b> closing on a raider, a seeker on its way, the swarm on the ring, the radar in the fighter's own axes.</sub></td>
    <td width="33%"><img src="docs/media/orbit-ring.jpg" alt="The ring's hull with the swarm on it"><br><sub><b>The swarm</b>: a spreading grid laid on the ring. A ring's surface is a torus, so the grid wraps both ways.</sub></td>
  </tr>
  <tr>
    <td><img src="docs/media/orbit-roll.jpg" alt="The fighter rolled a quarter turn, the station on its side"><br><sub><b>Full orientation</b>: rolled a quarter turn, the station stands on its side. Quaternions all the way down.</sub></td>
    <td><img src="docs/media/orbit-launch.jpg" alt="The launch screen with the fighter's 3D shape"><br><sub><b>The engine's launch screen</b>, with the game's fighter drawn as its 3D mesh and its own line of numbers.</sub></td>
    <td><img src="docs/media/orbit-title.jpg" alt="Neon Orbit title over the turning station"><br><sub><b>The menus</b> over the station turning in 3D, from a camera that circles it and slowly rolls.</sub></td>
  </tr>
</table>

### What it uses

Every row is an engine part a game gets by including a header; the right-hand column is where Neon Orbit uses it.

| In the game | Engine part | In `orbit/game/` |
|---|---|---|
| A camera that banks with the fighter | `View3R`, a camera that rolls (`render3d/orient3d.h`) | `scene_draw.c` |
| The fighter's turns, tumbling rocks | Quaternions and bases: `quat_mul`, `quat_nlerp`, `quat_to_basis` | `flight.c`, `rocks.c` |
| Fighters, raiders, bombers, mines, rocks, crates, cells | 3D vector meshes turned any way round, lit by the sun, with back-face culling (`mesh3d_oriented.h`) | `shapes.c`, `scene_draw.c` |
| The station, the ships, the effects in the right order | Far-to-near drawing with no depth buffer (`painter3d.h`) | `scene_draw.c` |
| Flying into the dock without holes | Near-plane clipping through a rolling camera (`clip3d.h`, new in 0.16) | `scene_draw.c` |
| Explosions, exhaust, sparks off the hull | 3D particles, drawn through the rolling camera (`particle3d.h`) | `flight.c`, `foes.c`, `arms.c` |
| Sliding along the ring, bouncing off rocks | Push-out for balls against boxes, capsules and balls (`physics/collide3d.h`) | `station.c`, `rocks.c` |
| Shots that never pass through a thin thing | Swept balls and rays (`collide3d.h`) | `arms.c`, `station.c` |
| Raiders leading their shots; the lock and its ring | `aim3_solution`, `aim3_lock_update`, `aim3_fire_direction` (`physics/aim3d.h`) | `foes.c`, `arms.c`, `hud_draw.c` |
| The swarm on the hull | A spreading grid that wraps (`physics/spread.h`) | `station.c` |
| Four weapons with rounds and levels | A weapon rack (`systems/rack.h`) | `arms.c`, `loot.c` |
| Power cells in the cargo bay | An inventory and its row of slots (`ui/inventory.h`) | `loot.c`, `hud_draw.c` |
| The station's radio | Speech lines (`ui/speech.h`) | `world.c`, `loot.c`, `hud_draw.c` |
| Shield, rack and radar where the tuning file says | HUD anchors (`ui/hud.h`) | `hud_draw.c` |
| Stars and dust, stored nowhere | A repeatable hash (`parallax_hash01`) | `sky.c` |
| Mouse-look, the wheel, analog triggers | `GAME_MOUSE_LOOK`, wheel bindings, `input_amount` (`input/input.h`) | `flight.c`, `actions.def` |
| Its own controls, in its own words | `game/actions.def`: actions, axes, default keys, pad and mouse | `actions.def` |
| Mouse speed, invert pitch, chase or cockpit, aim help | `game/settings.def` and `GAME_APPLY_SETTINGS` | `settings.def`, `world.c` |
| Title, launch, pause, settings, controls, how to play, scores, achievements, stats | The engine's screens, filled from the game's lists | `howto_pages.c`, `*.def`, `data/` |
| A fighter opened by an achievement; the launch screen's numbers | `GAME_SHIP_ACHIEVEMENT`, `GAME_SHIP_STATS` | `ship.c` |
| Debug views for footage and checks | `GAME_DEV_SCENE` and snapshot runs | `dev.c` |
| Every number in one file | The tuning file, baked in, reloaded with F7 | `data/tuning.cfg` |

### How it is built

About 3,300 lines of C in sixteen files, 181 tuned numbers in one data file, seventeen achievements in another, and two
test programs that fly whole games without a window. Every file starts by saying its job.

| File | Its job |
|---|---|
| `world.h`, `world.c` | The state of a game (plain data in fixed arrays: no `malloc`) and the order of a tick; waves, score, the combo, the shield, the game's end |
| `flight.c` | The controls and motion of the fighter; the camera, moved in the tick so tests can see it |
| `station.c` | The ring, hub, dock and spokes as shapes; pushing things out of them; the swarm's grid on the torus |
| `foes.c`, `rocks.c` | Raiders, bombers and mines; rocks that tumble and break |
| `arms.c`, `loot.c` | The rack, the lock, shots and bolts; cells, crates and the dock |
| `shapes.c` | The meshes and their palettes, as data |
| `scene_draw.c`, `hud_draw.c`, `sky.c` | Drawing: the 3D scene in one sorted list, the HUD, the planet and stars |
| `demo_bot.c`, `dev.c`, `backdrop.c`, `ship.c` | The demo pilot, the debug views, the menus' 3D backdrop, the three fighters |

**One tick** (`world_update`, 60 a second) runs the same steps in the same order, so a seed and the inputs always
replay the same game: the fighter flies, its weapons and the lock work, shots and bolts fly and hit, foes fly and fire,
rocks tumble, cells and crates are picked up and the dock is checked, the ring turns and the swarm spreads, the camera
follows. The rules never draw or play a sound: they **emit events**, and the engine turns those into sounds,
achievements and stats.

Turning about the fighter's own axes is three small quaternions, multiplied on the right (`flight.c`):
```c
Quat q = f->q;
q = quat_mul(q, quat_from_axis_angle(vec3(0.0f, 1.0f, 0.0f), t.x));   /* yaw about its up     */
q = quat_mul(q, quat_from_axis_angle(vec3(1.0f, 0.0f, 0.0f), t.y));   /* pitch about its right */
q = quat_mul(q, quat_from_axis_angle(vec3(0.0f, 0.0f, 1.0f), -t.z));  /* roll about its nose   */
f->q = quat_normalise(q);
```
A raider's shot, led to where the fighter will be (`foes.c`):
```c
const Aim3Shot shot = { tune.bolt_speed, 0.0f, tune.bolt_life };   /* no gravity in space */
if (!aim3_solution(from, f->vel, p->pos, p->vel, shot, &dir)) return;
```
And the whole 3D scene, drawn far to near through the rolling camera (`scene_draw.c`):
```c
painter3_clear(&painter);
queue_panels(&view, spin);           /* the ring's hull panels that face the camera */
queue_hub(&view);                    /* the hub and the dock's walls                */
queue_moving(w, &view, alpha);       /* foes, rocks, shots, pickups, the fighter, particles */
painter3_sort(&painter);
for (int k = 0; k < painter.count; k++) draw_item(w, r, &view, &painter.items[k], alpha);
```

**How it is checked.** `ctest` runs the engine's tests built with the game and its own: the fighter's turns about its
own axes, a half-pulled trigger giving half the thrust, the station's shapes and the hull's cells, the swarm spreading
across the torus's seams and being shot off, a bomber seeding the ring, the lock, the rack and crates, docking, the
shield and rocks, every closed mesh facing outwards, whole frames drawn into a renderer that only collects vertices
(none dropped, every one a real number, from inside the dock with the camera rolled too), and the demo bot flying two
minutes with the achievements and stats listening. In a Debug build the debug views
(`NEON_ORBIT_VIEW=dock|ring|roll|dive|fight`) open straight onto a scene, and snapshot runs save its frames.

## ▸ Everything else it can do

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
3D collisions; Neon Orbit, above, uses them all. [Neon Skimmer](https://github.com/frebbs/Neon-Skimmer) is the game the 3D layer grew with: a heavy craft over a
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
| **3D** | A perspective camera, and one that rolls; quaternions; far-to-near drawing with no depth buffer; 3D vector meshes, lit and turned any way round, with back-face culling; near-plane clipping for first-person views, through either camera; billboards; textured triangles in one draw run (an atlas mode); 3D particles |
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

Needs SDL3, CMake 3.25+, Ninja, a C17 compiler, Python 3 and `glslc` (shaderc) or `glslangValidator`, on Linux.
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/orbit/neon_orbit      # 3D: the mouse turns, W / S thrust and brake, Q / E roll, the left button fires, the wheel picks a weapon
./build/arena/neon_arena      # side view with gravity: walk, Space jumps, Ctrl or the mouse fires; the mouse aims
./build/rooms/neon_rooms      # top-down rooms: walk eight ways, Ctrl fires the way you face; click to walk
./build/sample/neon_sample    # the template: arrows or WASD move, Ctrl fires, Esc pauses
ctest --test-dir build --output-on-failure
```
The example games ship no art or music: they draw vector shapes, use the built-in synth and log the files they did
not find. Leave one alone at its title and its bot plays a demo.

**To play without building:** the [Releases](../../releases) page has a Linux tarball of each example game. Unpack it
and run the file named after the game, `./neon-orbit` for example; it needs a 64-bit PC with a Vulkan driver and a
distribution from 2022 or newer, and says what to install when something is missing. `./neon-orbit --check` tests the
computer without playing. Any game on the engine can be released the same way
([docs/MAKING_A_GAME.md](docs/MAKING_A_GAME.md), section 11).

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
**0.20.1** (2026-11-29): a release's README says what the game is (its `ABOUT.md`), how to run it and what to install
on each main distribution; it is also the GitHub Release's notes, and a tag such as `v0.20.1-alpha` makes a pre-release.
**0.20** (2026-11-29): Linux releases. Any game on the engine can be packed as a tarball that a player unpacks and runs,
with its own SDL 3 and a launcher that says plainly why it did not start and what to install; the releases are built,
tried on five distributions and published by GitHub Actions. The program reads `--version` and `--check`.
Nothing a game made on 0.19.1 has to change.
**0.19.1** (2026-11-29): a mesh with no points draws nothing instead of reading a depth it never wrote;
`tools/check_games.sh` builds and tests every game on the engine in one build and compares their replay fingerprints.
Nothing a game made on 0.19 has to change.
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
