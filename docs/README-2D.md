<h1 align="center">N E O N &nbsp; K I T &nbsp; 2 D</h1>

<p align="center"><b>Neon arcade games in 2D and projected 3D, written in C.</b><br>
Fixed shooters with six bosses, side views over generated hills, mazes that build themselves, and fighters flying
every way up round a ring station, all drawn as glowing vectors.</p>

<p align="center">
  <a href="MAKING_A_GAME.md"><b>Make a game</b></a> &nbsp;&middot;&nbsp;
  <a href="guide/cookbook-2d.md"><b>2D cookbook</b></a> &nbsp;&middot;&nbsp;
  <a href="guide/cookbook-projected.md"><b>Projected 3D cookbook</b></a> &nbsp;&middot;&nbsp;
  <a href="README-3D.md"><b>3D</b></a> &nbsp;&middot;&nbsp;
  <a href="reference/README.md">Reference</a> &nbsp;&middot;&nbsp;
  <a href="../README.md">The engine's front page</a>
</p>

<p align="center">
  <img src="media/kit-2d-showreel.webp" alt="The 2D and projected 3D showreel: pink drones going off over a neon grid, a field of a hundred enemies in a fixed shooter, a runner on neon hills under a ringed planet, a boss with a health bar going up, a fighter diving through a station's dock, a hero in a generated maze, a horde closing in round the walls, a boss's bullet storm through a CRT filter" width="800"><br>
  <sub><b>The showreel</b>, about 20 seconds, every frame drawn live by the engine: the projected starter's drones,
  Neon Bulwark's Endless swarm, the arena's hills, the Core Warden's end, Neon Orbit's dive, the rooms' generated map,
  the 2D starter's horde, the Helix Dreadnought through the CRT filter.</sub>
</p>

<p align="center"><sub>C17 &middot; SDL3 &middot; SDL_GPU on Vulkan &middot; Linux &middot; HDR bloom &middot; no editor, no scripting &middot; engine 0.34</sub></p>

---

Neon Kit makes three kinds of game. This page is for two of them, both drawn through the engine's 2D batch of glowing
lines, fills and sprites, with HDR bloom over everything:

- **2D**: flat. A fixed shooter's field, a side view with gravity, top-down rooms and mazes. A camera follows when the
  world is bigger than the screen.
- **Projected 3D**: real perspective, drawn through the same 2D batch. Every point is projected on the CPU and the
  scene is sorted far to near by a painter, with no depth buffer: glowing edges over dark faces, the neon-vector look of
  the vector arcades, every way up when the camera rolls.

The third kind, the lit and depth-buffered first-person pass, has its own page beside this one; the
[front page](../README.md) shows all three. Everything round the play (menus, settings, controls, saves, high scores,
achievements, sound, the tests) is the same for every kind.

## ▸ Bosses and big explosions

**Neon Bulwark** is a fixed shooter with six bosses, bonus stages and upgrades, and one of the two games the engine
was pulled out of. It is the engine's canary: every engine change is checked against its tests and its recorded games.
Each boss has phases, a health bar and attacks of its own; when one breaks, particles, shake and bloom do the rest.

<p align="center">
  <img src="media/bulwark-warden-kill.webp" alt="Neon Bulwark: the Core Warden, a pink winged boss, fires a beam down at the player's ship, takes its last hits and goes up in a flash, then the upgrade screen appears" width="800"><br>
  <sub><b>The Core Warden's end:</b> its beam, its last hits, the boss going up, and the upgrade to choose.</sub>
</p>

<table>
  <tr>
    <td width="50%"><img src="media/bulwark-hive.webp" alt="Neon Bulwark: the Hive Carrier, a golden moth-shaped boss, weaves across a red nebula launching drones while the player's ship fires up at it"><br><sub><b>The Hive Carrier:</b> it weaves over its nebula and launches drones.</sub></td>
    <td width="50%"><img src="media/bulwark-crt.webp" alt="Neon Bulwark: the Helix Dreadnought fires rings of orange bullets in spirals, seen through scanlines and a slight curvature"><br><sub><b>The Helix Dreadnought:</b> a bullet storm, through the CRT filter.</sub></td>
  </tr>
</table>

<table>
  <tr>
    <td width="25%"><img src="media/bulwark-boss-helix.jpg" alt="Neon Bulwark: the Helix Dreadnought boss firing over a row of shields, a gas giant above"><br><sub><b>Helix Dreadnought</b>, wave 16</sub></td>
    <td width="25%"><img src="media/bulwark-boss-prism.jpg" alt="Neon Bulwark: the Prism Lance, a crystal boss, firing a fan of shots over a purple nebula and a cratered moon"><br><sub><b>Prism Lance</b>, wave 12</sub></td>
    <td width="25%"><img src="media/bulwark-boss-stinger.jpg" alt="Neon Bulwark: the Stinger Frigate, a pink fighter-shaped boss, over a red nebula and gold shields"><br><sub><b>Stinger Frigate</b>, wave 20</sub></td>
    <td width="25%"><img src="media/bulwark-boss-bastion.jpg" alt="Neon Bulwark: the Bastion, a golden fortress boss, before a blue spiral galaxy and a ringed planet"><br><sub><b>Bastion</b>, wave 24</sub></td>
  </tr>
</table>

**Engine parts:** `render/particle.h` (explosions, sparks, debris), `render/shake.h` (screen shake, scaled by the
reduced-flashing setting), `render/postfx.h` (HDR bloom), `render/art.h` (a picture when there is one, a vector
shape when not), `systems/run.h` (points, combo, extra lives).
**Recipes:** [effects and screen shake](guide/cookbook-2d.md#effects-and-screen-shake),
[pools with active flags](guide/cookbook-2d.md#pools-with-active-flags),
[score, extra lives and a combo](guide/cookbook-shared.md#score-extra-lives-and-a-combo).
Neon Bulwark lives in [its own repository](https://github.com/frebbs/Neon-Bulwark); a new fixed shooter starts from the
[2D starter](../starters/2d), with `sample/` beside it.

## ▸ Swarms and chases

Fixed pools with active flags hold hundreds of enemies, shots and sparks with no allocation while playing. Formations
march and break, a combo climbs, and enemies that hunt find their way round walls on a flow field.

<p align="center">
  <img src="media/bulwark-endless.webp" alt="Neon Bulwark's Endless mode: a field of about a hundred glowing enemies in ranks over a blue nebula, the player's ship shooting holes in it, the combo and medal counters climbing" width="800"><br>
  <sub><b>Endless:</b> a generated wave of about a hundred enemies, the combo and the medals climbing.</sub>
</p>

<table>
  <tr>
    <td width="50%"><img src="media/bulwark-swarm.webp" alt="Neon Bulwark wave 6: five ranks of enemies marching side to side over shields, breaking up as the player shoots into them"><br><sub><b>Wave 6:</b> five ranks marching, broken up from below.</sub></td>
    <td width="50%"><img src="media/starter-2d-horde.webp" alt="The 2D starter: pink enemies come round L-shaped walls towards the player, who backs away firing, the camera following through the room"><br><sub><b>A horde in the 2D starter:</b> every enemy follows the room's flow field round the walls and keeps apart from the others.</sub></td>
  </tr>
</table>

**Engine parts:** `physics/shots2d.h` (a pool of shots drawn as streaks), `physics/flow.h` (the way to the player
from every cell), `physics/tilemap.h` (line of sight through walls), `core/math.h` (did a fast shot hit),
`render/camera.h` (a camera that follows, clamps and shakes).
**Recipes:** [enemies that find the way](guide/cookbook-2d.md#enemies-that-find-the-way),
[a pool of 2D shots](guide/cookbook-2d.md#a-pool-of-2d-shots),
[did a fast shot hit?](guide/cookbook-2d.md#did-a-fast-shot-hit),
[a camera that follows](guide/cookbook-2d.md#a-camera-that-follows).

## ▸ Parallax worlds

The arena is a side view with gravity: an armoured figure walks a world generated as it goes, hills and plateaus,
pools and bridges, trees, while far ridges slide slower behind. Walkers come over the hills, flyers dive from the sky,
crates break open into pickups.

<p align="center">
  <img src="media/arena-gameplay.webp" alt="The arena: a glowing figure runs over green neon hills firing at an angle, orange flyers diving from a violet sky with a ringed planet, far ridges and trees sliding past at different speeds" width="800"><br>
  <sub><b>The arena, wave 4:</b> flyers in the sky, walkers on the hills, three layers of ridges in parallax.</sub>
</p>

<table>
  <tr>
    <td width="50%"><img src="media/arena-world.jpg" alt="A side view with gravity: a runner on neon hills, walkers and flyers, far ridges in parallax"><br><sub><b>The arena's world:</b> land, trees and ridges all from one seed.</sub></td>
    <td width="50%"><img src="media/starter-2d-gameplay.jpg" alt="The 2D starter: the player shoots at enemies coming in from the edges of a room with L-shaped walls"><br><sub><b>The 2D starter:</b> a walled room bigger than the screen, the smallest whole 2D game.</sub></td>
  </tr>
</table>

**Engine parts:** `physics/ground.h` (land with gravity, slopes, water and bridges), `physics/landgen.h` (land made
chunk by chunk as the camera moves), `physics/blocks.h` (crates and platforms), `systems/worldchanges.h` (broken
crates stay broken), `render/parallax.h` (far hills that slide slower), `render/starfield.h` (stars streaming past).
**Recipes:** [land with gravity](guide/cookbook-2d.md#land-with-gravity),
[land generated as the game moves](guide/cookbook-2d.md#land-generated-as-the-game-moves),
[far hills in parallax](guide/cookbook-2d.md#far-hills-in-parallax).

## ▸ Generated levels

The same seed always gives the same level, so a generated map can be played, recorded and replayed. The rooms game
builds maps of rooms and corridors in ENDLESS and DAILY: a key lies in one room, a locked chest in another, and a
click walks the hero there round the walls.

<p align="center">
  <img src="media/rooms-run.webp" alt="The rooms game seen from above: the hero walks a generated map of violet-walled rooms, finds a chest locked, fetches the key from another room and comes back" width="800"><br>
  <sub><b>A generated map:</b> the chest is locked, the key is two rooms away, and the bot finds both.</sub>
</p>

<table>
  <tr>
    <td width="50%"><img src="media/rooms-maze.jpg" alt="A generated maze seen from above, the hero finding the way round its walls"><br><sub><b>Rooms and corridors</b> from a seed and the tuning file's rules.</sub></td>
    <td width="50%"><img src="media/skimmer-world-7.jpg" alt="Neon Skimmer: the craft over islands in a glowing sea, a target locked"><br><sub><b>Neon Skimmer</b> (archived): wrapping worlds of islands and sea, generated and drawn in projected 3D.</sub></td>
  </tr>
</table>

**Engine parts:** `physics/mapgen.h` (rooms and corridors from a seed), `physics/tilemap.h` (maps up to 128 x 72
cells, from rows of text or generated), `physics/flow.h` (the way round the walls), `physics/landgen.h` (a side
view's land), `physics/heightmap.h` and `physics/scatter.h` (a wrapping 3D land with props scattered over it),
`core/rng.h` and `core/noise.h` (randomness that replays).
**Recipes:** [a generated map of rooms and corridors](guide/cookbook-2d.md#a-generated-map-of-rooms-and-corridors),
[a room from rows of text](guide/cookbook-2d.md#a-room-from-rows-of-text),
[a land of hills and sea](guide/cookbook-projected.md#a-land-of-hills-and-sea).

## ▸ Projected 3D

Perspective through the 2D batch: a `View3` projects each point, a `Painter3` sorts what is queued far to near,
and the batch draws it, so the 3D scene gets the same bloom, glow and font as everything else. Meshes are data, lit by
the sun and turned any way round; walls the camera flies through are cut at its near plane.

<p align="center">
  <img src="media/orbit-dive.webp" alt="Neon Orbit: a fighter diving through a station's dock, the walls of neon lines rushing past" width="800"><br>
  <sub><b>Neon Orbit's dive</b> through the dock with three power cells. The walls reach past the camera and are cut at its near plane, so nothing vanishes as it passes.</sub>
</p>

<table>
  <tr>
    <td width="50%"><img src="media/orbit-fight.webp" alt="Neon Orbit: the fighter over a ring station of blue wireframe panels, red raiders closing in, a seeker missile going off in a burst of sparks, a purple gas giant behind"><br><sub><b>A fight by the ring:</b> raiders leading their shots, seekers, the swarm's red cells on the hull.</sub></td>
    <td width="50%"><img src="media/starter-projected-swarm.webp" alt="The projected starter: pink crystal drones over a blue neon grid between dark pillars, going off one after another in pink flashes and sparks, then WAVE CLEAR"><br><sub><b>The projected starter:</b> drones over the grid, shot down one after another.</sub></td>
  </tr>
</table>

<table>
  <tr>
    <td width="50%"><img src="media/starter-projected-gameplay.jpg" alt="The projected starter: a swarm of pink drones over a neon grid, one going off"><br><sub><b>A first-person walk</b> in projected 3D, as `tools/new_game.py --kind projected` makes it.</sub></td>
    <td width="50%"><img src="media/orbit-cockpit.jpg" alt="Neon Orbit from the cockpit: the neon edges of the dock's walls converging ahead, the HUD with speed, boost, shield, weapons and a radar"><br><sub><b>The cockpit view</b> inside the dock: the walls' edges cut at the near plane, the radar and the rack on the HUD.</sub></td>
  </tr>
</table>

**Engine parts:** `render3d/view3d.h` and `render3d/orient3d.h` (a camera, and one that rolls),
`render3d/painter3d.h` (far-to-near drawing), `render3d/mesh3d.h` and `render3d/mesh3d_oriented.h` (meshes as
data, lit, back faces culled), `render3d/clip3d.h` (near-plane clipping), `render3d/particle3d.h` (3D sparks and
smoke), `render3d/sky3d.h` (stars and dust stored nowhere), `render3d/chase3d.h` (a chase camera),
`render3d/landdraw.h` (drawing a land), `physics/collide3d.h` and `physics/aim3d.h` (collisions, leading shots, a
target lock), `ui/radar.h` and `ui/reticle.h`.
**Recipes:** [the painter: far to near](guide/cookbook-projected.md#the-painter-far-to-near),
[a craft every way up](guide/cookbook-projected.md#a-craft-every-way-up),
[walls the camera flies through](guide/cookbook-projected.md#walls-the-camera-flies-through),
[shots that lead a moving target](guide/cookbook-projected.md#shots-that-lead-a-moving-target).
[Neon Orbit's README](../orbit/README.md) lists every engine part it uses and where.

## ▸ The neon vector look

Every thing drawn has a vector shape first: neon lines and rings, glowing fills, a vector font. Drawn into a 16-bit
HDR target, a tube can be brighter than white, and the bloom pass makes it glow. A picture is an optional line in the
game's `art.def`; when the file is missing, the vector shape is drawn instead, so a game plays before it has any art.
A CRT filter (scanlines, colour fringing, a vignette) is one setting away.

<p align="center">
  <img src="media/bulwark-sprites-vs-vectors.webp" alt="The same Neon Bulwark boss fight drawn with sprites on the left and as neon vectors on the right, frame for frame" width="800"><br>
  <sub><b>Sprites and vectors:</b> the same boss fight, frame for frame, with pictures (left) and with the vector shapes alone (right).</sub>
</p>

<table>
  <tr>
    <td width="50%"><img src="media/thicket-grove-11.jpg" alt="Neon Thicket: chains of glowing orbs winding down through a dark crystal grove"><br><sub><b>Neon Thicket</b> (archived): chains of light through crystal groves, the other game the engine came from.</sub></td>
    <td width="50%"><img src="media/bulwark-vectors.jpg" alt="Neon Bulwark wave 6 drawn as vectors: ranks of glowing outlined enemies, pink shields and the cyan ship, one enemy bursting into sparks"><br><sub><b>Vectors only:</b> Neon Bulwark's ships and shields from their vector shapes (`NEON_VECTORS=1`).</sub></td>
  </tr>
</table>

**Engine parts:** `render/neon.h` (glowing lines, polygons, rings, arcs, domes), `render/renderer.h` (the batch and
its glow), `render/postfx.h` (HDR, bloom, tone mapping, the CRT filter), `render/shape.h` (a picture made of parts),
`render/art.h` (pictures with a vector fallback), `render/font.h` (the vector font).
**Recipes:** [drawing with neon lines, and a picture when there is one](guide/cookbook-2d.md#drawing-with-neon-lines-and-a-picture-when-there-is-one),
[a picture made of parts](guide/cookbook-2d.md#a-picture-made-of-parts),
[pictures with a vector fallback](guide/cookbook-shared.md#pictures-with-a-vector-fallback).

## ▸ Menus and screens

Every game gets the title, launch, pause, settings, controls, HOW TO PLAY, high scores, achievements and stats
screens, themed in its own colours and filled from its own lists: the actions and their keys, the modes, the craft,
the achievements. Keys, mouse and pad all work, and any action can be rebound.

<table>
  <tr>
    <td width="50%"><img src="media/bulwark-title.jpg" alt="The title screen of Neon Bulwark: the name in pink neon over a nebula, the menu below"><br><sub><b>Title:</b> the game's name in the vector font, its menu and best score.</sub></td>
    <td width="50%"><img src="media/arena-controls.jpg" alt="The controls screen of the arena, every action with its keys and pad buttons"><br><sub><b>Controls:</b> built from the game's own list of actions.</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="media/orbit-achievements.jpg" alt="The achievements screen of Neon Orbit"><br><sub><b>Achievements:</b> from the game's list, with progress.</sub></td>
    <td width="50%"><img src="media/orbit-settings.jpg" alt="The settings screen of Neon Orbit"><br><sub><b>Settings:</b> the engine's own and the game's, side by side.</sub></td>
  </tr>
</table>

**Engine parts:** `states/screens.h` and `states/howto.h` (the screens round the game), `ui/menu.h`,
`ui/theme.h`, `ui/toast.h`, `render/backdrop_lights.h` (menu backdrops of drifting lights), `input/input.h`
(actions, rebinding), `systems/achievements.h`, `systems/scores.h`, `systems/save.h`.
**Recipes:** [actions and keys](guide/cookbook-shared.md#actions-and-keys),
[a setting of the game's own](guide/cookbook-shared.md#a-setting-of-the-games-own),
[HOW TO PLAY](guide/cookbook-shared.md#how-to-play),
[an achievement](guide/cookbook-shared.md#an-achievement).

## ▸ Start one

**One command makes a new game** in its own repository, from the starter of its kind. It builds, runs, has a bot that
plays, and passes its tests before a line is written:

```sh
tools/new_game.py ../my-shooter --kind 2d --name "My Shooter"          # a walled room, enemies at the gates
tools/new_game.py ../my-vectors --kind projected --name "My Vectors"   # a walk over a neon grid in projected 3D
cd ../my-shooter && cmake --preset debug && cmake --build build && ./build/kit/my_shooter/my_shooter
```

| | 2D | Projected 3D |
|---|---|---|
| **Starter** | [`starters/2d`](../starters/2d): a top-down shooter in one walled room bigger than the screen | [`starters/projected`](../starters/projected): a first-person walk over a neon grid, drones closing in |
| **Examples** | `sample/` (a fixed shooter, the smallest game), `arena/` (a side view), `rooms/` (top-down rooms); Neon Bulwark | [`orbit/`](../orbit/README.md) (a fighter round a ring station) |
| **Cookbook** | [cookbook-2d.md](guide/cookbook-2d.md), then [2D recipes](guide/06-2d-recipes.md) | [cookbook-projected.md](guide/cookbook-projected.md), then [3D recipes](guide/07-3d-recipes.md) |
| **Engine parts** | core and 2d ([the reference, by part](reference/README.md#by-part)) | core and 3d |

Then follow [MAKING_A_GAME.md](MAKING_A_GAME.md): the files a game has, and a recipe for every engine feature, written
for a developer or an AI coding agent. What every kind shares is in [the cookbook for every
kind](guide/cookbook-shared.md).

## ▸ The games

| Game | Kind | What it is |
|---|---|---|
| **Neon Bulwark** | 2D | A fixed shooter with six bosses, bonus stages, upgrades and an Endless mode; sprites or vectors. The engine's canary. [github.com/frebbs/Neon-Bulwark](https://github.com/frebbs/Neon-Bulwark) |
| **Neon Thicket** (archived) | 2D | Chains of light through crystal groves. [github.com/frebbs/Neon-Thicket](https://github.com/frebbs/Neon-Thicket) |
| **Neon Skimmer** (archived) | Projected 3D | A thrust craft over generated, wrapping worlds; the projected 3D layer grew with it. [github.com/frebbs/Neon-Skimmer](https://github.com/frebbs/Neon-Skimmer) |
| [**Neon Orbit**](../orbit/README.md) | Projected 3D | A fighter flying every way up round a ring station: the engine's projected 3D example |
| **Arena**, **Rooms**, **Sample** | 2D | The examples in this repository: a generated side view; rooms and mazes from above; the smallest fixed shooter |

## ▸ The pictures on this page

Every clip and picture here is made by `tools/capture_media.py` from the shots files in `docs/media/`, in game time
on a throwaway profile, so the same file gives the same footage. With a media build that names Neon Bulwark:

```sh
cmake -S . -B build-media -G Ninja -DCMAKE_BUILD_TYPE=Release -DNEON_MEDIA=ON "-DNEON_GAMES=sample;arena;rooms;orbit;starters/2d;starters/projected;$PWD/../8bitGame"
cmake --build build-media
tools/capture_media.py docs/media/shots-2d.cfg build-media/bulwark/neon_bulwark        # the showreel
tools/capture_media.py docs/media/shots-bulwark.cfg build-media/bulwark/neon_bulwark   # Neon Bulwark's clips and stills
tools/capture_media.py docs/media/shots-arena.cfg build-media/arena/neon_arena         # and one per example and starter
```

[DEVELOPERS.md](../DEVELOPERS.md) has the rest (building, tests, scenes); [README_STANDARD.md](README_STANDARD.md) is
how the clips are sized and laid out.

## ▸ Licence and credits

Code: MIT ([LICENSE](../LICENSE)). The art in the pictures of Neon Bulwark, Neon Thicket and Neon Skimmer belongs to
those games and is licensed under CC BY-NC 4.0 (see `assets/LICENSE` in each); the MIT licence here does not cover
it. Everything else on this page is drawn by the engine from vector shapes, with no image files.
