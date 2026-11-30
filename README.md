<h1 align="center">N E O N &nbsp; K I T</h1>

<p align="center"><b>An engine for arcade games, written in C.</b><br>
From two finished games to a lit 4 km city with its own people in three days, one version at a time.</p>

<p align="center">
  <a href="docs/MAKING_A_GAME.md"><b>Make a game</b></a> &nbsp;&middot;&nbsp;
  <a href="DEVELOPERS.md"><b>For developers</b></a> &nbsp;&middot;&nbsp;
  <a href="CHANGELOG.md">Changelog</a> &nbsp;&middot;&nbsp;
  <a href="docs/reference/README.md">Reference</a>
</p>

<p align="center">
  <img src="docs/media/world-hero.jpg" alt="Dusk over a city avenue: towers on both sides with their windows lighting up, street lamps glowing along the sidewalks, a violet sky at the end of the road" width="900"><br>
  <sub><b>Dusk downtown</b>, drawn live by the engine: 3,500 buildings, their windows coming on with the evening, lamps that light the street. No image files.</sub>
</p>

<p align="center"><sub>C17 &middot; SDL3 &middot; SDL_GPU on Vulkan &middot; Linux &middot; no editor, no scripting &middot; engine 0.33</sub></p>

---

## ▸ About

Neon Kit owns everything round a game's rules: the window, the renderer, the sound, the menus, the settings, the save
files, the controls and the test runner. **A game is a folder of C files and a few lists.** There is no editor and no
scripting language: everything is text, everything is tested, and the same seed and the same input always give the
same game. That makes it a good fit for building with an AI coding agent, which is how it is built.

**How it grew**, each step a game asking for something the engine did not have yet:

1. **Two games.** Neon Bulwark and Neon Thicket, two finished neon arcade shooters, shared their engine by copying it.
2. **An engine** (0.1 to 0.12, 28 November). The shared layer was pulled out into Neon Kit and both games were
   ported back onto it, replaying their recorded games bit for bit.
3. **3D through vectors** (0.8 to 0.16). Perspective drawn through the 2D batch: wrapping worlds, a camera that rolls,
   a fighter round a ring station.
4. **First person** (0.20 to 0.29, 29 November). A lit, depth-buffered pass with sun shadows, rooms of brushes,
   Quake's movement, a walking map for monsters, a world kit; Linux releases; a new game in one command.
5. **A living city** (0.30 to 0.33, 30 November). Geometry kept on the GPU, culling, thousands of lights, a frame-rate
   cap, a GPU memory ledger: enough to draw a 4 km city with its citizens, its wildlife, its weather and its nights.

<p align="center">
  <img src="docs/media/kit-showreel.webp" alt="The showreel: a city avenue at dusk and then at night, rooms lit by hundreds of moving coloured lights, rain on an avenue with a citizen under an umbrella, a plaza with stalls and a fountain, a row of barrels going off, grazing animals on a hillside, a fighter diving through a station's dock, a side view of neon hills" width="900"><br>
  <sub><b>The showreel</b>, every frame drawn by the engine: Neon World's city by dusk, night and rain, its plaza and its herds; Neon Halls' many lights and chain of barrels; Neon Orbit's dive; the arena's side view.</sub>
</p>

<p align="center"><sub><b>33 versions in three days</b> &nbsp;&middot;&nbsp; 40,000 lines of commented C &nbsp;&middot;&nbsp; 205 engine tests, run with every game &nbsp;&middot;&nbsp; zero art files in the engine</sub></p>

## ▸ What it can do

### Light, and a lot of it

Sun shadows in two cascades, HDR bloom, fog and a sky that turns from day to dusk to night. Since 0.32 the lit
pass takes **up to 4,096 point and spot lights a frame**, shades the 1,024 that matter most, and sorts them into a 3D
grid of the screen so each pixel only adds up the lights that reach it. A building's windows glow by the copy, so one mesh lights a whole skyline.

<table>
  <tr>
    <td width="50%"><img src="docs/media/world-night.webp" alt="A city avenue at night: towers with scattered lit windows, street lamps casting pools of light, the road's yellow lines"><br><sub><b>Night downtown:</b> lit windows from each building's seed, a light under every street lamp near the eye.</sub></td>
    <td width="50%"><img src="docs/media/halls-lights.webp" alt="A dark room lit by many small coloured lights moving about, a magenta spotlight sweeping across a wall"><br><sub><b>400 moving lights</b> in Neon Halls by night (<code>NEON_HALLS_LIGHTS=400</code>): points and sweeping spots.</sub></td>
  </tr>
</table>

### Weather and time

A day that passes, clouds, rain, mist and lightning. The air, the sun's colour, the shadows' length and
the lamps all follow the hour.

<table>
  <tr>
    <td width="50%"><img src="docs/media/world-storm.webp" alt="Rain falling down a grey avenue between tall buildings, a citizen walking towards the camera under an umbrella"><br><sub><b>Rain:</b> the city goes grey, the citizens put up umbrellas or hurry home.</sub></td>
    <td width="50%"><img src="docs/media/world-skyline.jpg" alt="Towers under a violet dusk sky, their windows lighting up floor by floor, neon trims along the roofs"><br><sub><b>Dusk:</b> the towers' windows coming on, their neon trims lit.</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/media/world-plaza.jpg" alt="The old town's plaza in late afternoon: a market stall with glowing goods, the fountain, towers behind under a soft sky"><br><sub><b>The plaza at five</b> in the afternoon...</sub></td>
    <td width="50%"><img src="docs/media/world-fountain.jpg" alt="The same plaza at night: the fountain's orb glowing, lamps along the paving, the city's lit towers all round"><br><sub><b>...and after dark</b>, the fountain glowing, the towers lit all round.</sub></td>
  </tr>
</table>

### A city that lives

Neon World, the engine's test bed for 3D, is a 4 km city round an old town: roads with lane markings and signals,
3,500 buildings of twelve kinds, a harbour and an airfield. **1,500 citizens** each have a home, a job and a routine
by the hour; they find their way on the city's walk graph, wait for the green man, step round you and stop to greet
you. Far ones cost almost nothing: thousands are simulated in under a millisecond a tick.

<table>
  <tr>
    <td width="50%"><img src="docs/media/world-citizens.webp" alt="A plaza on a sunny afternoon: market stalls with glowing goods, a fountain, citizens walking, towers behind"><br><sub><b>The old town's plaza</b> in the afternoon, the city's towers behind.</sub></td>
    <td width="50%"><img src="docs/media/world-crossing.jpg" alt="A wide junction by day: zebra crossings, traffic signals, towers on every corner"><br><sub><b>A junction</b> with its crossings, its signals and their green wave.</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/media/world-shopfront.jpg" alt="A shop at night, its windows glowing warm, lamp posts either side"><br><sub><b>A shop at night</b>, lit from inside.</sub></td>
    <td width="50%"><img src="docs/media/world-shop.jpg" alt="Inside a shop: shelves of glowing goods and a keeper behind the counter"><br><sub><b>Walk in:</b> a keeper behind the counter.</sub></td>
  </tr>
</table>

### Wildlife with minds of their own

Herds follow a leader, graze the best grass, rest in the shade at midday, go down to the shore to drink and bed down
together at night. The one that sees you first raises the alarm, it spreads through the herd, and they remember where
they were frightened. Birds perch on lamps and roofs, peck about the plaza and scatter when someone walks by.

<p align="center">
  <img src="docs/media/world-wildlife.webp" alt="Long-legged grazers walking across a green meadow in the morning, the city's towers on the horizon" width="800"><br>
  <sub><b>A herd in the morning</b>, the city on the horizon.</sub>
</p>

### Things that go bang

Chains of explosive barrels in first person, bosses that break apart in a fixed shooter, sparks, smoke, screen shake
and bloom. Every game can be drawn as neon vectors, and as pictures when it has them.

<table>
  <tr>
    <td width="50%"><img src="docs/media/halls-gameplay.jpg" alt="A row of barrels going off one after another beside a walker in a lit store room"><br><sub><b>A chain of barrels</b> in Neon Halls: one shot sets off the row.</sub></td>
    <td width="50%"><img src="docs/media/bulwark-sprites-vs-vectors.webp" alt="The same boss fight drawn with sprites and as neon vectors, side by side"><br><sub><b>A boss fight</b> in Neon Bulwark, with sprites and as vectors.</sub></td>
  </tr>
</table>

### Fast, and kept honest

Meshes and the ground stay on the GPU, drawn by instancing; what the camera and the shadow maps cannot see is culled.
A CPU-bound 3D frame of 6.4 ms fell to 1.7 ms when the geometry moved to the GPU. The player picks the frame rate (60 by
default). Every GPU object goes through a ledger, so a leak fails a Debug run; a steady frame allocates nothing;
a soak run proves that memory stays flat for minutes on end. Press F12 in any game for the numbers.

### Every kind of arcade game

Three kinds, by how they draw, each with a starter (the smallest whole game of its kind), example games and a cookbook.

<table>
  <tr>
    <td width="33%"><img src="docs/media/starter-depth-gameplay.jpg" alt="The depth starter: a barrel goes off beside a walker by the red door in a lit room"><br><sub><b>3D depth:</b> the lit, depth-buffered pass. <a href="starters/depth">Starter</a>, <a href="halls">Neon Halls</a>, <a href="docs/guide/cookbook-depth.md">cookbook</a>.</sub></td>
    <td width="33%"><img src="docs/media/orbit-dive.webp" alt="A fighter diving through a station's dock, the walls of neon lines rushing past"><br><sub><b>3D projected:</b> neon vectors in perspective. <a href="starters/projected">Starter</a>, <a href="orbit">Neon Orbit</a>, <a href="docs/guide/cookbook-projected.md">cookbook</a>.</sub></td>
    <td width="33%"><img src="docs/media/arena-world.jpg" alt="A side view with gravity: a runner on neon hills, walkers and flyers, far ridges in parallax"><br><sub><b>2D:</b> side views, rooms and mazes. <a href="starters/2d">Starter</a>, examples <code>arena/</code>, <code>rooms/</code>, <code>sample/</code>, <a href="docs/guide/cookbook-2d.md">cookbook</a>.</sub></td>
  </tr>
  <tr>
    <td width="33%"><img src="docs/media/starter-projected-gameplay.jpg" alt="The projected starter: a swarm of pink drones over a neon grid, one going off"><br><sub><b>The projected starter</b>, as <code>new_game.py</code> makes it.</sub></td>
    <td width="33%"><img src="docs/media/starter-2d-gameplay.jpg" alt="The 2D starter: the player shoots at enemies coming in from the edges of a room with L-shaped walls"><br><sub><b>The 2D starter</b>: a room, enemies, a bot that plays.</sub></td>
    <td width="33%"><img src="docs/media/rooms-maze.jpg" alt="A generated maze seen from above, the hero finding the way round its walls"><br><sub><b>Rooms:</b> a generated maze and a way round its walls.</sub></td>
  </tr>
</table>

### Everything round the game

Menus with keys, mouse and pad, rebinding from the game's own list of actions, settings, achievements, high scores,
HOW TO PLAY pages with the player's own keys, a launch screen, accessibility (reduced flashing, a colour aid, a larger
HUD, game speed): every game gets them, themed in its colours.

<table>
  <tr>
    <td width="33%"><img src="docs/media/orbit-settings.jpg" alt="The settings screen of Neon Orbit"><br><sub><b>Settings</b></sub></td>
    <td width="33%"><img src="docs/media/orbit-achievements.jpg" alt="The achievements screen of Neon Orbit"><br><sub><b>Achievements</b></sub></td>
    <td width="33%"><img src="docs/media/arena-controls.jpg" alt="The controls screen of the arena, every action with its keys and pad buttons"><br><sub><b>Controls</b>, from the game's own list</sub></td>
  </tr>
</table>

## ▸ Make your own game

**One command makes a new game**, in its own repository, that builds, runs and passes its tests before you have written
a line:

```sh
tools/new_game.py ../my-game --kind depth --name "My Game"     # or --kind projected, --kind 2d
cd ../my-game && cmake --preset debug && cmake --build build && ./build/kit/my_game/my_game
```

<table>
  <tr>
    <td width="50%"><img src="docs/media/new-game-title.jpg" alt="The title screen of a game just made by new_game.py, NEON DEMO in pink neon above the engine's menu"><br><sub><b>A game seconds old:</b> its name on the title, its own save folder, the starter ready to play under it.</sub></td>
    <td width="50%">
      <b>Then follow the guide.</b><br><br>
      <a href="docs/MAKING_A_GAME.md"><b>docs/MAKING_A_GAME.md</b></a>: the files a game has and a recipe for every
      engine feature, written for a developer or an AI agent.<br><br>
      <a href="docs/guide/3d-quick-start.md">The 3D quick start</a> for a first-person game;
      the cookbooks, "I want X: use Y", for <a href="docs/guide/cookbook-depth.md">depth</a>,
      <a href="docs/guide/cookbook-projected.md">projected</a> and <a href="docs/guide/cookbook-2d.md">2D</a>;
      <a href="docs/reference/README.md">the reference</a>, every public function with its comment.
    </td>
  </tr>
</table>

The new folder comes with presets, a `CLAUDE.md` of working rules for an AI agent, and its documents (README,
CHANGELOG, DESIGN, HANDOVER, TECH_DEBT, ENGINE_CANDIDATES). When a game needs something another game could use, it goes
into the engine, and every game gets it.

## ▸ Games built on it

| Game | What it is | |
|---|---|---|
| **Neon World** | The engine's test bed for 3D: a 4 km city, its people, its wildlife and its weather. Each new 3D feature is built for it first, and its pictures fill this page | not published |
| **Neon Bulwark** | A fixed shooter with six bosses, bonus stages and upgrades; one of the two games the engine came from. Every engine change is checked against it | [github.com/frebbs/Neon-Bulwark](https://github.com/frebbs/Neon-Bulwark) |
| **Neon Thicket** (archived) | Chains of light through crystal groves; the other of the two | [github.com/frebbs/Neon-Thicket](https://github.com/frebbs/Neon-Thicket) |
| **Neon Skimmer** (archived) | A thrust craft over generated, wrapping worlds: the 3D layer grew with it | [github.com/frebbs/Neon-Skimmer](https://github.com/frebbs/Neon-Skimmer) |
| **Neon FPV** (archived) | A first-person shooter: the lit pass, the brushes and the walking map grew in it | [github.com/frebbs/Neon-FPV](https://github.com/frebbs/Neon-FPV) |

<table>
  <tr>
    <td width="25%"><img src="docs/media/bulwark-boss-helix.jpg" alt="Neon Bulwark: the Helix Dreadnought boss firing over a row of shields, a gas giant above"><br><sub><b>Neon Bulwark</b></sub></td>
    <td width="25%"><img src="docs/media/thicket-grove-11.jpg" alt="Neon Thicket: chains of glowing orbs winding down through a dark crystal grove"><br><sub><b>Neon Thicket</b></sub></td>
    <td width="25%"><img src="docs/media/skimmer-world-7.jpg" alt="Neon Skimmer: the craft over islands in a glowing sea, a target locked"><br><sub><b>Neon Skimmer</b></sub></td>
    <td width="25%"><img src="docs/media/fpv-outpost.jpg" alt="Neon FPV: a desert outpost under a ringed planet, the plasma rifle in hand"><br><sub><b>Neon FPV</b></sub></td>
  </tr>
</table>

## ▸ Try the examples

The [Releases page](../../releases) has the example games as Linux tarballs (alphas): unpack one and start it, nothing
is installed. It needs a 64-bit PC, a Vulkan driver and a distribution from 2022 or newer; `--check` tests the
computer without playing. To build them yourself, and everything else for working on the engine, see
**[DEVELOPERS.md](DEVELOPERS.md)**.

| Game | Kind | What it is |
|---|---|---|
| [**Neon Orbit**](orbit) | 3D projected | A fighter flying every way up round a ring station; [its README](orbit/README.md) lists every engine part it uses |
| [**Neon Halls**](halls) | 3D depth | A first-person walk through lit rooms and a courtyard, the world kit's example; [its README](halls/README.md) |
| **Arena**, **Rooms**, **Sample** | 2D | A generated side view; rooms and mazes seen from above; the smallest game, a fixed shooter |

## ▸ How it is made

A human director and an AI coding agent: features are proposed, built and tested by the agent, then played and
approved by the director. The engine grows when a game needs something another game could use. The code doubles as a
way to learn C: every file starts by saying its job, and the comments explain ownership, lifetimes and pointers.
Everything drawn above is drawn by the engine: no image files, and every sound comes from its synth. Built and tested
on one machine ([docs/HARDWARE.md](docs/HARDWARE.md)).

## ▸ Licence and credits

Code: MIT ([LICENSE](LICENSE)). Third-party code: [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md). The art in the
pictures of Neon Bulwark, Neon Thicket, Neon Skimmer and Neon FPV belongs to those games and is licensed under CC BY-NC
4.0 (see `assets/LICENSE` in each); the MIT licence here does not cover it.
