<h1 align="center">N E O N &nbsp; K I T</h1>

<p align="center"><b>An engine for arcade games written in code.</b><br>
Neon vectors, HDR bloom, 2D and 3D worlds, and everything a finished game needs round its rules.</p>

<p align="center">
  <img src="docs/media/orbit-gameplay.webp" alt="Neon Orbit, the engine's 3D example: a fighter fights raiders beside a ring station while a magenta swarm spreads on its hull" width="800"><br>
  <sub><b>Neon Orbit</b>, the 3D example game in this repository: no image files, every line a vector.</sub>
</p>

<p align="center"><sub>C17 &middot; SDL3 &middot; SDL_GPU on Vulkan &middot; Linux &middot; no editor, no scripting &middot; engine 0.29</sub></p>

---

Neon Kit owns the window, the renderer, the sound, the menus, the settings, the save files, the controls and the test
runner. **A game is a folder of C files and data files**: its rules, its drawing and a few lists. There is no editor
and no scripting language, which makes it a good fit for building a game with an AI coding agent: everything is text,
everything is tested, and the same seed and the same input always give the same game.

Four published games run on it ([Neon Bulwark](https://github.com/frebbs/Neon-Bulwark),
[Neon Thicket](https://github.com/frebbs/Neon-Thicket), [Neon Skimmer](https://github.com/frebbs/Neon-Skimmer),
[Neon FPV](https://github.com/frebbs/Neon-FPV)), and
five example games and three starters live in this repository, from the smallest whole game of each kind to a 3D game
that uses as much of the engine as a game sensibly can.

## ▸ Three kinds of game

A game on Neon Kit is one of three kinds, by how it draws. Each has a **starter**, the smallest whole game of its kind
(`tools/new_game.py` copies one into a new repository: [Make a game](#-make-a-game)), an example game that goes
further, and a cookbook of recipes.

<table>
  <tr>
    <td width="33%"><img src="docs/media/starter-2d-gameplay.jpg" alt="The 2D starter: shots fly from the player at two enemies coming round an L-shaped wall"><br><sub><b>2D</b>: flat, through the 2D batch. Starter <a href="starters/2d"><code>starters/2d</code></a>; examples <code>sample/</code>, <code>arena/</code>, <code>rooms/</code>; <a href="docs/guide/cookbook-2d.md">the 2D cookbook</a>.</sub></td>
    <td width="33%"><img src="docs/media/starter-projected-gameplay.jpg" alt="The projected starter: a shot hits a pink drone beside two pillars on a neon grid"><br><sub><b>3D projected</b>: perspective through the 2D batch, drawn far to near, the neon-vector look. Starter <a href="starters/projected"><code>starters/projected</code></a>; example <code>orbit/</code>; <a href="docs/guide/cookbook-projected.md">the projected cookbook</a>.</sub></td>
    <td width="33%"><img src="docs/media/starter-depth-gameplay.jpg" alt="The depth starter: a walker flashes as it is hit beside the red door and a barrel in a lit room"><br><sub><b>3D depth</b>: the lit, depth-buffered pass: rooms of brushes, sun, shadows, the world kit. Starter <a href="starters/depth"><code>starters/depth</code></a>; example <code>halls/</code>; <a href="docs/guide/cookbook-depth.md">the depth cookbook</a>.</sub></td>
  </tr>
</table>

## ▸ Download and play

The [Releases page](../../releases) has the four example games as Linux tarballs:
`neon-orbit-<version>-linux-x86_64.tar.gz`, and the same for `neon-arena`, `neon-rooms` and `neon-sample`. Unpack
one and start the file named after the game (`./neon-orbit`, for example); nothing is installed, and the folder can
live anywhere. The releases are **alphas**: early builds of the examples, published to try the engine.

It needs a 64-bit (x86_64) PC, a Vulkan driver, and a distribution from 2022 or newer (glibc 2.35: Ubuntu 22.04,
Debian 12, Fedora 36 and later). `./neon-orbit --check` tests the computer without playing (exit code 0: it runs
here); the README in the folder says what each distribution needs, and the game says plainly what to install when
something is missing. Each release is started on five clean distributions before it is published.

## ▸ The example games

Each one is a folder beside the engine (`orbit/`, `halls/`, `arena/`, `rooms/`, `sample/`), built with it by the same CMake
run. None ships art or music: they draw vector shapes, play the built-in synth and log the files they did not find.
Leave one alone at its title and its bot plays a demo.

### Neon Orbit
`orbit/`: the engine's 3D example, and the whole engine in one game.

<p align="center">
  <img src="docs/media/orbit-dive.webp" alt="Neon Orbit: the fighter dives through the dock in the station's hub, carrying three power cells" width="800"><br>
  <sub>A dive through the dock with three cells. The walls reach past the camera and are cut at its near plane, so nothing vanishes as you pass; the swarm on the ring falls.</sub>
</p>

A fighter flies every way up (it yaws, pitches and rolls) round THE SPINDLE, a ring station in orbit round a gas giant.
Raiders hunt you, bombers dive at the ring and seed a swarm that spreads over its hull, mines arm when you come near,
and the smallest rocks leave power cells: carry them through the dock in the station's hub to scrub the swarm away.
Four weapons, a target lock, a radar, three fighters, three modes and seventeen achievements. The engine's 3D example.

**Controls:** the mouse turns, W / S thrust and brake, Q / E roll, the left button fires, the wheel picks a weapon,
Esc pauses. A gamepad works too. Leave it at the title and its bot plays.

<table>
  <tr>
    <td width="33%"><img src="docs/media/orbit-cockpit.jpg" alt="The cockpit view inside the dock"><br><sub><b>Cockpit view</b> inside the dock: a first-person tunnel through a camera that rolls (<code>view3r_line</code>, <code>view3r_triangle</code>).</sub></td>
    <td width="33%"><img src="docs/media/orbit-fight.jpg" alt="A raider in the lock brackets beside the ring station, the swarm on the hull"><br><sub><b>The lock</b> closing on a raider; the swarm, a spreading grid that wraps round the torus of the ring; the radar in the fighter's own axes.</sub></td>
    <td width="33%"><img src="docs/media/orbit-roll.jpg" alt="The fighter rolled, the ring station standing on its side"><br><sub><b>Full orientation</b>: rolled a quarter turn, the station stands on its side. Quaternions all the way down.</sub></td>
  </tr>
  <tr>
    <td width="33%"><img src="docs/media/orbit-launch.jpg" alt="The launch screen with the fighter's 3D shape"><br><sub><b>Launch:</b> the engine's screen, with the game's fighter drawn as its 3D mesh and its own line of numbers.</sub></td>
    <td width="33%"><img src="docs/media/orbit-title.jpg" alt="Neon Orbit title over the turning station"><br><sub><b>Title:</b> the menus over the station turning in 3D, from a camera that circles it and slowly rolls.</sub></td>
    <td width="33%"><img src="docs/media/orbit-how-to-play.jpg" alt="Neon Orbit's HOW TO PLAY page about flying"><br><sub><b>How to play:</b> pages of the game's own rows.</sub></td>
  </tr>
</table>

Run it from a build with `./build/orbit/neon_orbit`.

### What it uses

Every row is an engine part a game gets by including a header; the right-hand column is where Neon Orbit uses it.

| In the game | Engine part | In `orbit/game/` |
|---|---|---|
| A camera that banks with the fighter | `View3R`, a camera that rolls (`render3d/orient3d.h`), and a chase camera that follows a full orientation (`render3d/chase3d.h`) | `flight.c`, `scene_draw.c` |
| The fighter's turns, tumbling rocks | Quaternions and bases: `quat_mul`, `quat_nlerp`, `quat_to_basis` | `flight.c`, `rocks.c` |
| Fighters, raiders, bombers, mines, rocks, crates, cells | 3D vector meshes turned any way round, lit by the sun, with back-face culling (`mesh3d_oriented.h`) | `shapes.c`, `scene_draw.c` |
| The station, the ships, the effects in the right order | Far-to-near drawing with no depth buffer (`painter3d.h`) | `scene_draw.c` |
| Flying into the dock without holes | Near-plane clipping through a rolling camera (`clip3d.h`, new in 0.16) | `scene_draw.c` |
| Explosions, exhaust, sparks off the hull | 3D particles, drawn through the rolling camera (`particle3d.h`) | `flight.c`, `foes.c`, `arms.c` |
| Sliding along the ring, bouncing off rocks | Push-out for balls against boxes, capsules and balls (`physics/collide3d.h`) | `station.c`, `rocks.c` |
| Shots that never pass through a thin thing | Swept balls and rays (`collide3d.h`) | `arms.c`, `station.c` |
| Raiders leading their shots; the lock and its ring | `aim3_solution`, `aim3_lock_update`, `aim3_fire_direction` (`physics/aim3d.h`) | `foes.c`, `arms.c` |
| Raiders and seekers that turn towards a target | `vec3_turn_towards`, `vec3_steer_keep_speed` (`render3d/math3d.h`) | `foes.c`, `arms.c` |
| The radar, the lock brackets and the lead ring | `ui/radar.h`, `ui/reticle.h` | `hud_draw.c` |
| Far things fading into the dark | `fog3_linear` (`render3d/fog3d.h`) | `scene_draw.c` |
| The swarm on the hull | A spreading grid that wraps (`physics/spread.h`) | `station.c` |
| Four weapons with rounds and levels | A weapon rack (`systems/rack.h`) | `arms.c`, `loot.c` |
| Power cells in the cargo bay | An inventory and its row of slots (`ui/inventory.h`) | `loot.c`, `hud_draw.c` |
| The station's radio | Speech lines (`ui/speech.h`) | `world.c`, `loot.c`, `hud_draw.c` |
| Shield, rack and radar where the tuning file says | HUD anchors (`ui/hud.h`) | `hud_draw.c` |
| Stars and dust, stored nowhere | Hashed stars round a rolling camera and dust round the eye (`render3d/sky3d.h`) | `sky.c` |
| Points, the combo, extra lives, the screen's shake | The run's rules (`systems/run.h`) and screen shake (`render/shake.h`) | `world.c`, `foes.c`, `scene_draw.c` |
| Mouse-look, the wheel, analog triggers | `GAME_MOUSE_LOOK`, wheel bindings, `input_amount` (`input/input.h`) | `flight.c`, `actions.def` |
| Its own controls, in its own words | `game/actions.def`: actions, axes, default keys, pad and mouse | `actions.def` |
| Mouse speed, invert pitch, chase or cockpit, aim help | `game/settings.def` and `GAME_APPLY_SETTINGS` | `settings.def`, `world.c` |
| Title, launch, pause, settings, controls, how to play, scores, achievements, stats | The engine's screens, filled from the game's lists | `howto_pages.c`, `*.def`, `data/` |
| A fighter opened by an achievement; the launch screen's numbers | `GAME_SHIP_ACHIEVEMENT`, `GAME_SHIP_STATS` | `ship.c` |
| Debug views for footage and checks | `GAME_DEV_SCENE` and snapshot runs | `dev.c` |
| Every number in one file | The tuning file, baked in, reloaded with F7 | `data/tuning.cfg` |


### How it is built

About 4,400 lines of C in sixteen files and their headers, about 180 tuned numbers in one data file, seventeen achievements in another, and two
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

### Neon Halls
`halls/`: a first-person walk on foot, and the engine's example of its 3D world kit.

<p align="center">
  <img src="docs/media/halls-gameplay.webp" alt="Neon Halls: the bot sets off a row of hazard barrels in the store room, takes the red key from the alcove and walks to the red door" width="800"><br>
  <sub>A row of barrels goes off one after another, the red key is taken from the alcove, and the red door opens for it: rooms of brushes lit by the engine's depth-buffered pass.</sub>
</p>

A short first-person walk through a few rooms and a courtyard: find the red key in the store room's alcove, get past
the walkers and the explosive barrels, and reach the way out under the sky. The engine's example of its 3D world kit:
props, doors and keys, pickups, barrels and walkers, lit by the engine's own depth-buffered pass.

Walkers wander until they see you, then find their way round the walls; a row of hazard barrels goes off one after
another when one is shot; health and ammo lie about. Reach the green pad to get out.

**Controls:** the mouse looks and the left button fires; W A S D walk; Space jumps; Ctrl or C crouches; the arrows
look without a mouse. A gamepad: the sticks, the right trigger fires.

<table>
  <tr>
    <td width="33%"><img src="docs/media/halls-yard.jpg" alt="The courtyard under the sky: pine, palm, broadleaf and dead trees, an arch, lamp posts, mushrooms and the green exit pad"><br><sub><b>The courtyard:</b> trees, grass, mushrooms, lamp posts and an arch from the kit's props, the green pad of the way out beyond.</sub></td>
    <td width="33%"><img src="docs/media/halls-store.jpg" alt="The store room: hazard barrels by the wall, a walker, pillars, crates and the red door"><br><sub><b>The store room:</b> hazard barrels, a walker, pillars and crates; the red door to the courtyard is locked.</sub></td>
    <td width="33%"><img src="docs/media/halls-door.jpg" alt="The red door, close up, glowing"><br><sub><b>The red door:</b> a mover that opens only for a body carrying the red key (<code>systems/doors3d.h</code>).</sub></td>
  </tr>
  <tr>
    <td width="33%"><img src="docs/media/halls-alcove.jpg" alt="The alcove: the red keycard on the right, a hound and an ammo box"><br><sub><b>The alcove</b> under its red light: the keycard, an ammo box, and a hound on four legs.</sub></td>
    <td width="33%"><img src="docs/media/halls-title.jpg" alt="Neon Halls title screen"><br><sub><b>Title:</b> the engine's menu over drifting lights.</sub></td>
    <td width="33%"><img src="docs/media/halls-launch.jpg" alt="The Neon Halls launch screen, with the kit RANGER"><br><sub><b>Launch:</b> mode, difficulty and the kit you walk in.</sub></td>
  </tr>
  <tr>
    <td width="33%"><img src="docs/media/halls-how-to-play.jpg" alt="A HOW TO PLAY page of Neon Halls about walking"><br><sub><b>How to play:</b> the game's rows in the engine's pages.</sub></td>
    <td width="33%"><img src="docs/media/halls-achievements.jpg" alt="Neon Halls achievements, four of five unlocked"><br><sub><b>Achievements</b> from the game's data file.</sub></td>
    <td width="33%"><img src="docs/media/halls-high-scores.jpg" alt="The Neon Halls high-score table with the kit worn"><br><sub><b>High scores</b> with the game's word for its craft: KIT.</sub></td>
  </tr>
</table>

Run it from a build with `./build/halls/neon_halls`. In a Debug build `NEON_HALLS_VIEW=store|door|courtyard|alcove` opens
straight onto a room.

Every row is an engine part a game gets by including a header; the right-hand column is where Neon Halls uses it.

| In the game | Engine part | In `halls/game/` |
|---|---|---|
| Rooms seen from inside, lit, with shadows | The lit, depth-buffered pass (`render3d/depth3d.h`) | `world_draw.c` |
| Walls, floors and ceilings | Convex brushes and their faces and traces (`physics/brush3d.h`) | `level.c`, `scene_draw.c` |
| Walking, running, jumping, steps | Quake's movement (`physics/pmove3d.h`) | `world.c` |
| Trees, bushes, grass, mushrooms, rocks, crates, pillars, panels, an arch, lamp posts | The world kit's props (`render3d/props3d.h`) | `scene_draw.c` |
| The doors, the red key | Doors as movers with keys (`systems/doors3d.h`), the door slab and keycard props | `combat.c`, `scene_draw.c` |
| Health and ammo | A pickup pool (`systems/pickups3d.h`) and the pickup boxes | `combat.c`, `scene_draw.c` |
| A row of barrels going off one by one | Explosive barrels and chain blasts (`systems/hazards3d.h`) | `combat.c` |
| Walkers that wander, chase round walls and strike | Walkers (`systems/walker3d.h`) on a walking map (`systems/nav3d.h`), drawn as posed rigs | `combat.c`, `scene_draw.c` |

### Arena
`arena/`: a scrolling side view with gravity, over a world generated as you walk.

<p align="center">
  <img src="docs/media/arena-gameplay.webp" alt="The arena example: an armoured figure walks and fires through generated hills, trees and far ridges" width="800"><br>
  <sub>Far ridges slide at their own speeds; trees, bushes, grass and rocks are placed by a hash of where they stand, so nothing is stored.</sub>
</p>

A side view with gravity. An armoured figure walks a world generated as it goes: hills, plateaus, pools, bridges and
trees, with far ridges sliding past. Walkers and flyers come in waves; crates break open into pickups that spread or
speed up the gun for ten seconds. Lives, a combo, extra lives and twelve achievements. An example game of Neon Kit,
drawn in vectors only.

**Controls:** walk with the arrows or WASD, Space jumps, Ctrl or the left mouse button fires, the mouse aims at any
angle, Esc pauses. A gamepad works too. Leave it at the title and its bot plays.

<table>
  <tr>
    <td width="33%"><img src="docs/media/arena-world.jpg" alt="The arena: hills, pines and broad trees under a ringed planet"><br><sub><b>The world:</b> dark fills with neon outlines, so a far thing is hidden by a near one without a single image.</sub></td>
    <td width="33%"><img src="docs/media/arena-fight.jpg" alt="The arena: the figure fires at a walker on a hill"><br><sub><b>The fight:</b> slopes that are walked or are walls, shots at any angle with the mouse, HDR bloom on every line.</sub></td>
    <td width="33%"><img src="docs/media/arena-title.jpg" alt="The arena title screen"><br><sub><b>Title:</b> the engine's menu over drifting lights (<code>render/backdrop_lights.h</code>).</sub></td>
  </tr>
  <tr>
    <td width="33%"><img src="docs/media/arena-launch.jpg" alt="The arena launch screen"><br><sub><b>Launch:</b> mode, difficulty and the figure, drawn by the game.</sub></td>
    <td width="33%"><img src="docs/media/arena-how-to-play.jpg" alt="A HOW TO PLAY page of the arena"><br><sub><b>How to play:</b> the engine's pages, the game's rows.</sub></td>
    <td width="33%"><img src="docs/media/arena-high-scores.jpg" alt="The arena high-score table"><br><sub><b>High scores:</b> one table for every mode and difficulty.</sub></td>
  </tr>
</table>

Run it with `./build/arena/neon_arena`.

### Rooms
`rooms/`: a hero seen from above, in hand-made rooms and generated maps.

<p align="center">
  <img src="docs/media/rooms-gameplay.webp" alt="The rooms example: the hero walks a generated map of rooms and corridors, a key and chests on the way" width="800"><br>
  <sub>ENDLESS: a map of rooms and corridors generated from a seed, several screens big, crawlers finding the way round the walls.</sub>
</p>

A hero seen from above, in rooms of walls: hand-made rooms in CLASSIC, maps of rooms and corridors generated from a
seed in ENDLESS and DAILY. Crawlers find their way round the walls to reach you; a key lies in one room and a locked
chest in another. An example game of Neon Kit, drawn in vectors only.

**Controls:** walk eight ways with the arrows or WASD, Ctrl fires the way you face, a left click walks there round the
walls, the right button fires, Esc pauses. A gamepad works too.

<table>
  <tr>
    <td width="33%"><img src="docs/media/rooms-maze.jpg" alt="The rooms example: a generated map with a key and chests"><br><sub><b>A generated map</b> with a key to carry to a locked chest; click to walk there round the walls.</sub></td>
    <td width="33%"><img src="docs/media/rooms-game.jpg" alt="The rooms example: a hand-made room with crawlers"><br><sub><b>A hand-made room</b>, written as text in the code: one screen each.</sub></td>
    <td width="33%"><img src="docs/media/rooms-title.jpg" alt="The rooms title screen"><br><sub><b>Title:</b> the same engine screens, the game's own words.</sub></td>
  </tr>
  <tr>
    <td width="33%"><img src="docs/media/rooms-launch.jpg" alt="The rooms launch screen"><br><sub><b>Launch:</b> mode, difficulty and hero.</sub></td>
    <td width="33%"><img src="docs/media/rooms-how-to-play.jpg" alt="A HOW TO PLAY page of the rooms game"><br><sub><b>How to play:</b> the game's rows in the engine's page.</sub></td>
    <td width="33%"><img src="docs/media/rooms-achievements.jpg" alt="The rooms achievements"><br><sub><b>Achievements</b> from the game's data file.</sub></td>
  </tr>
</table>

Run it with `./build/rooms/neon_rooms`.

### Sample
`sample/`: the smallest game on the engine, and the template a new game starts from.

<p align="center">
  <img src="docs/media/sample-gameplay.webp" alt="The sample game: a ship at the bottom of the screen shoots waves of pods" width="800"><br>
  <sub>A fixed shooter in about 1,200 lines of C, comments included: the engine does the rest.</sub>
</p>

The smallest game on Neon Kit: a ship at the bottom of the screen, waves of enemies above it. It is the template a new
game starts from, and the engine's test bed, with the engine's menus, settings, high scores and achievements round it.

**Controls:** the arrows or WASD move, Ctrl fires, Esc pauses. A gamepad works too.

<table>
  <tr>
    <td width="33%"><img src="docs/media/sample-game.jpg" alt="The sample game: the ship below a wave of pods"><br><sub><b>The game:</b> a ship, pods, a score.</sub></td>
    <td width="33%"><img src="docs/media/sample-title.jpg" alt="The sample title screen"><br><sub><b>Title:</b> the menu, the best score and the achievements count.</sub></td>
    <td width="33%"><img src="docs/media/sample-launch.jpg" alt="The sample launch screen"><br><sub><b>Launch:</b> mode, difficulty and craft.</sub></td>
  </tr>
  <tr>
    <td width="33%"><img src="docs/media/sample-how-to-play.jpg" alt="The sample HOW TO PLAY page"><br><sub><b>How to play:</b> one page of rows.</sub></td>
    <td width="33%"><img src="docs/media/sample-achievements.jpg" alt="The sample achievements"><br><sub><b>Achievements:</b> eleven, from a text file.</sub></td>
    <td width="33%"><img src="docs/media/sample-high-scores.jpg" alt="The sample high-score table"><br><sub><b>High scores</b>, kept between sessions.</sub></td>
  </tr>
</table>

Run it with `./build/sample/neon_sample`.

### The starters
`starters/2d`, `starters/projected`, `starters/depth`: the smallest whole game of each kind, and what
`tools/new_game.py` copies. Each is a short game in its own right, with a bot, the engine's screens filled in its own
words, achievements and tests; `/* YOUR GAME:` comments mark where a new game makes it its own.

<table>
  <tr>
    <td width="33%"><img src="docs/media/starter-2d-gameplay.webp" alt="The 2D starter's bot shooting enemies that come into a walled room, wave 20"><br><sub><b>2D:</b> a top-down shooter in a walled room bigger than the screen; enemies come in at the gates and find their way round the walls on a flow field.</sub></td>
    <td width="33%"><img src="docs/media/starter-projected-gameplay.webp" alt="The projected starter's bot shooting drones between pillars on a neon grid"><br><sub><b>3D projected:</b> a walk over a neon grid between pillars, drones closing in; no depth buffer, every line sorted far to near.</sub></td>
    <td width="33%"><img src="docs/media/starter-depth-gameplay.webp" alt="The depth starter's bot takes the red key, opens the red door, crosses the yard and reaches the green exit pad"><br><sub><b>3D depth:</b> a lit room and a yard; take the red key, get past the walkers and the barrels, reach the green pad.</sub></td>
  </tr>
  <tr>
    <td width="33%"><img src="docs/media/starter-2d-flow.jpg" alt="Five enemies closing in on a player who stands still, through the gaps in the walls"><br><sub><b>The flow field</b> (<code>physics/flow.h</code>): every enemy finds its way round the walls to the player.</sub></td>
    <td width="33%"><img src="docs/media/starter-projected-field.jpg" alt="Pillars near and far over the grid, a pink burst between them"><br><sub><b>The painter's pass:</b> pillars near and far and a burst between them, all drawn back to front through the 2D batch.</sub></td>
    <td width="33%"><img src="docs/media/starter-depth-yard.jpg" alt="The yard under the sky: a shot at a walker, a pine, a rock, barrels and the green exit pad"><br><sub><b>The world kit</b> out of doors: a pine and a rock (props), barrels (hazards), a walker, the exit pad, the sky and its clouds.</sub></td>
  </tr>
</table>

Run them from a build with `./build/starter_2d/neon_starter_2d`, `./build/starter_projected/neon_starter_projected`
and `./build/starter_depth/neon_starter_depth`.

## ▸ What the engine can do

### Worlds that scroll, generated as you walk
A side view with gravity (the arena, above): land as a height map with water and bridges, generated chunk by chunk from
a seed; far ridges in parallax; scenery placed by a repeatable hash; bodies with slopes, jumps and walls.

### Worlds in 3D, with no depth buffer
The engine draws 3D worlds in perspective through the same 2D renderer: a camera, and one that rolls; far-to-near
drawing; 3D vector meshes lit and turned any way round; billboards; particles; clipping at the camera; 3D collisions;
and, since 0.25, the pieces of a whole 3D landscape: a wrapping height map with pads and outposts, scattered props,
land drawing with fog, a minimap, a radar and a lock sight. Neon Orbit (above) flies round a station in open space;
[Neon Skimmer](https://github.com/frebbs/Neon-Skimmer) is the game the 3D layer grew with, a heavy craft over
landscapes that wrap at their edges.

<p align="center">
  <img src="docs/media/skimmer-world-7.jpg" alt="Neon Skimmer: the craft over REEF, islands in a glowing sea, a target locked and the minimap" width="800"><br>
  <sub><b>Neon Skimmer</b> over REEF: a wrapping height map with its sea, scattered palms, the lock brackets and the minimap, all engine pieces since 0.25.</sub>
</p>

### Rooms you walk through: the lit pass and the world kit
Since 0.28 a 3D game can also draw with a depth buffer and light: the lit pass (`render3d/depth3d.h`) draws a game's
solids with a sun and its shadows, point lights, fog, patterned surfaces, a sky and clouds, as one HDR picture inside
the frame. Rooms are built from convex brushes (`physics/brush3d.h`), doors and lifts are brushes that move
(`physics/mover3d.h`), and a body walks, runs, jumps and climbs steps with Quake's movement (`physics/pmove3d.h`).
Monsters find their way on a walking map (`systems/nav3d.h`). On top of those sits **the world kit**: ready-made props
(trees, bushes, grass, rocks, crates, barrels, pillars, arches, lamp posts that light, doors and keycards, humanoid and
four-legged rigs with walk, attack, hurt and death poses), doors with coloured keys, pickups, explosive barrels that set
each other off, and walkers that wander, chase and strike. Neon Halls (above) is built from it; the recipes are
[the lit pass](docs/guide/3d-lit-pass.md), [solids and movement](docs/guide/3d-solids-and-movement.md),
[walkers and the walking map](docs/guide/3d-walkers-nav.md) and [the world kit](docs/guide/3d-world-kit.md).

<p align="center">
  <img src="docs/media/halls-courtyard.webp" alt="Neon Halls: through the red door into the courtyard, past trees and an arch, shooting walkers on the way to the green exit pad" width="800"><br>
  <sub><b>Neon Halls</b>: through the red door into the courtyard. Trees, lamp posts and the arch are the kit's props; the walkers are its walkers, finding their way on the walking map.</sub>
</p>

<table>
  <tr>
    <td width="50%"><img src="docs/media/halls-gameplay.jpg" alt="A row of hazard barrels going off beside a walker in the store room"><br><sub><b>A chain of barrels</b> (<code>systems/hazards3d.h</code>): one shot, and the row goes off one after another; the walker beside it flashes as it is hurt.</sub></td>
    <td width="50%"><img src="docs/media/halls-store.jpg" alt="The store room: hazard barrels, a walker, pillars, crates and the red door"><br><sub><b>Brush rooms, lit:</b> tiled walls, pillars with glowing bands, point lights and the fog of the lit pass.</sub></td>
  </tr>
</table>

### Top-down rooms and mazes
Tile maps up to 128 x 72 cells, rooms and corridors generated from a seed, path-finding round the walls, keys and
chests (the rooms example, above).

### Vectors first, pictures when a game has them
Every thing drawn has a vector shape. A picture is one optional line in a game's art list, and one setting switches
between the two, frame for frame. The engine and its example games ship no images at all.

<p align="center">
  <img src="docs/media/bulwark-sprites-vs-vectors.webp" alt="Neon Bulwark: the same boss fight drawn with sprites and with vectors" width="800"><br>
  <sub>One game, two looks: the same boss fight with sprites (left) and as neon vectors (right), in Neon Bulwark.</sub>
</p>

### Everything round the game
The parts every finished arcade game needs, and nobody wants to write twice: a title, a launch screen, pause,
settings, accessibility, rebindable controls, how-to-play pages, achievements, lifetime stats and high-score tables.
A game supplies its words and its lists; the screens are the engine's.

<table>
  <tr>
    <td width="33%"><img src="docs/media/orbit-achievements.jpg" alt="Neon Orbit's achievements"><br><sub><b>Achievements</b> read from a data file, with progress and stats (Neon Orbit).</sub></td>
    <td width="33%"><img src="docs/media/orbit-high-scores.jpg" alt="Neon Orbit's high-score table with the fighter flown"><br><sub><b>High scores</b> for every mode and difficulty, with the craft flown (Neon Orbit).</sub></td>
    <td width="33%"><img src="docs/media/orbit-settings.jpg" alt="Neon Orbit's settings, with the game's own lines"><br><sub><b>Settings:</b> the engine's lines and the game's own: mouse speed, view, aim help (Neon Orbit).</sub></td>
  </tr>
  <tr>
    <td width="33%"><img src="docs/media/arena-controls.jpg" alt="The arena controls screen"><br><sub><b>Controls:</b> every action the game lists, rebindable on keys, mouse and pad (the arena).</sub></td>
    <td width="33%"><img src="docs/media/arena-achievements.jpg" alt="The arena's achievements"><br><sub><b>Achievements</b> unlock as the game emits events (the arena).</sub></td>
    <td width="33%"><img src="docs/media/rooms-high-scores.jpg" alt="The rooms high-score table, with ROOM and HERO columns"><br><sub><b>The game's own words</b> in the engine's screens: ROOM and HERO in the rooms game's table.</sub></td>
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

## ▸ Games built on it

| Game | What it is | Where |
|---|---|---|
| **Neon Bulwark** | A fixed shooter with six bosses, bonus stages, power-ups and upgrades. One of the two finished games the engine was taken out of, now built on it with its rules unchanged | [github.com/frebbs/Neon-Bulwark](https://github.com/frebbs/Neon-Bulwark) ([Releases](https://github.com/frebbs/Neon-Bulwark/releases)) |
| **Neon Thicket** | Chains of light winding down through a crystal thicket; five groves and their guardians. The other of the two, ported the same way | [github.com/frebbs/Neon-Thicket](https://github.com/frebbs/Neon-Thicket) ([Releases](https://github.com/frebbs/Neon-Thicket/releases)) |
| **Neon Skimmer** | A 3D thrust-craft shooter over generated, wrapping worlds. The first game written on the engine from the start; most of the 3D layer grew with it | [github.com/frebbs/Neon-Skimmer](https://github.com/frebbs/Neon-Skimmer) ([Releases](https://github.com/frebbs/Neon-Skimmer/releases)) |
| **Neon FPV** (a working name) | A first-person shooter with Quake's movement across three worlds, five kinds of monster and three weapons. The lit pass, the brushes, the movement, the walking map and the world kit grew in it | [github.com/frebbs/Neon-FPV](https://github.com/frebbs/Neon-FPV) ([Releases](https://github.com/frebbs/Neon-FPV/releases)) |

Each game lives in its own repository and builds the engine from a folder beside it. A change to the engine is not
done until every one of them still builds, passes its tests and (for the two ported games) replays exactly as before.

### Neon Bulwark
<p align="center">
  <img src="docs/media/bulwark-boss-helix.jpg" alt="Neon Bulwark: the Helix Dreadnought fires a fan of shots over the shields" width="800"><br>
  <sub>A fixed shooter in the arcade tradition: waves, six bosses (here the Helix Dreadnought), shields that chip away, and sprites or vectors at the press of a setting.</sub>
</p>

### Neon Thicket
<p align="center">
  <img src="docs/media/thicket-grove-11.jpg" alt="Neon Thicket: chains of light wind down through a crystal grove" width="800"><br>
  <sub>Chains of light wind down through five crystal groves; shoot them apart before they reach the ground, and face a guardian at the end of each grove.</sub>
</p>

### Neon Skimmer
<p align="center">
  <img src="docs/media/skimmer-lock.jpg" alt="Neon Skimmer: the craft locks on to a seeder over the dunes" width="800"><br>
  <sub>A heavy thrust craft over five generated worlds that wrap at their edges: hold off the blight, lock on, and pick from five weapons.</sub>
</p>

### Neon FPV
<p align="center">
  <img src="docs/media/fpv-outpost.jpg" alt="Neon FPV: the desert outpost under a ringed planet, a zombie in a lit hangar, lamp posts and glowing fungus, the plasma rifle in hand" width="800"><br>
  <sub>A first-person shooter drawn in the lit pass: the outpost under a ringed planet, sun shadows, lamp posts and fungus from the world kit, Quake's movement, and monsters that find their way on the walking map.</sub>
</p>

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
it runs and passes its tests at once, before a line of its own code:

<table>
  <tr>
    <td width="50%"><img src="docs/media/new-game-title.jpg" alt="The title screen of a game just made by new_game.py, NEON DEMO in pink neon above the engine's menu"><br><sub><b>A new game, seconds old:</b> <code>tools/new_game.py ../neon-demo --kind depth --name "Neon Demo"</code>, built and started. Its name on the title, its own save folder, empty scores.</sub></td>
    <td width="50%"><img src="docs/media/new-game-gameplay.webp" alt="First-person walk through a lit room and the red door into a yard with trees, barrels and a glowing exit"><br><sub><b>And it plays:</b> the depth starter's room, key door and yard, under the new game's name, ready to be made its own.</sub></td>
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

**0.29** (2026-11-29): a new game in one command (`tools/new_game.py`) from three starters, 2D, 3D projected and 3D depth;
the guide by kind of game with cookbooks and diagrams; every public header explains each function, and the reference is
per function; the engine's sources by part, with a layering test; fixes the header pass found (events between ticks in
the world kit, a long title, buffer sizes, range checks).
**0.28** (2026-11-29): first-person worlds. A lit, depth-buffered 3D pass with sun shadows, point lights, fog and a sky;
posed solids; rooms of brushes, doors and lifts that move, and Quake's movement; a walking map for monsters; the 3D
world kit (props, doors and keys, pickups, explosive barrels, walkers) and a new example game built from it, Neon Halls.
The guide is now in chapters, with a 3D quick start and an API reference of every public header; the screens round the
game take a colour theme; saved controls follow a game's new default keys; the craft earned are saved by position.
**0.27** (2026-11-29): the input between ticks, so a first-person view turns with the mouse every drawn frame.
**0.26** (2026-11-29): a game's own GPU work: its own shaders, built and shipped beside the engine's.
**0.25** (2026-11-29): the 3D world pieces. A wrapping height map with pads and outposts, props scattered over it, its
tiles drawn with fog, a minimap, a radar and a lock sight, all taken from Neon Skimmer and Neon Orbit.
**0.24** (2026-11-29): pieces that grew in one game, now the engine's: walls of cells, pools of 2D shots, a layered
starfield, stars and dust round a 3D camera, a chase camera, video loops from an atlas, steering, a text-file reader.
**0.20 to 0.23** (2026-11-29): Linux releases tried on five distributions and published by GitHub Actions; the run's
rules and screen shake; one README standard and one media tool; shared helpers every game had copied.

Nothing a game made on 0.20 has to change. [CHANGELOG.md](CHANGELOG.md) has every version back to 0.2, and what a
game must and may do for each.

## ▸ How it is made

Neon Kit and the games on it are made by a human director and an AI coding agent working together: features are
proposed, built and tested by the agent, then played and approved by the director. The engine started as the layer two
finished games had both needed and had rebuilt by copying; it grows when a game needs something another game could
use, and pieces that grew in one game move into it. The plan and its milestones are in [PLAN.md](PLAN.md), the
shortcuts taken knowingly in [TECH_DEBT.md](TECH_DEBT.md). The code doubles as a way to learn C: every file starts by
saying its job, and the comments explain ownership, lifetimes and pointers for a reader with basic C.

The engine and its example games have no art or music files: every picture of them above is drawn in vectors, every
sound made by the synth. Built and tested on one machine: a Ryzen 9 9950X, 64 GB, a Radeon RX 7900 XT, three 4K
screens, Arch Linux with KDE on Wayland ([docs/HARDWARE.md](docs/HARDWARE.md)).

## ▸ Licence and credits

Code: MIT ([LICENSE](LICENSE)). Third-party code: [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md). The art in the
pictures of Neon Bulwark, Neon Thicket, Neon Skimmer and Neon FPV belongs to those games and is licensed under CC BY-NC 4.0 (see
`assets/LICENSE` in each, with every prompt, seed and model in `assets/SOURCES.md`); the MIT licence here does not
cover it.
