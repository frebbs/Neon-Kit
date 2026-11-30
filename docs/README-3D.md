<h1 align="center">N E O N &nbsp; K I T &nbsp; &middot; &nbsp; 3 D</h1>

<p align="center"><b>Lit, depth-buffered 3D worlds in C.</b> Cities from the air, rooms in first person, weather, wildlife and crowds.<br>
<sub><a href="../README.md">Neon Kit</a> &nbsp;&middot;&nbsp; <a href="README-2D.md">2D and projected 3D</a> &nbsp;&middot;&nbsp; <a href="MAKING_A_GAME.md">Make a game</a> &nbsp;&middot;&nbsp; <a href="../DEVELOPERS.md">For developers</a></sub></p>

<p align="center">
  <img src="media/world-fly-dusk.webp" alt="Flying over a city at dusk: towers with lit windows and neon-trimmed roofs pass below and beside, the grid of streets runs to a violet horizon" width="900"><br>
  <sub><b>Over downtown at dusk</b>, 120 m up: every tower, window, roof trim and street lamp drawn live. No image files.</sub>
</p>

Everything on this page is drawn by the engine's **lit pass** (`render3d/depth3d.h`): a depth-buffered pass with sun
shadows in two cascades, HDR bloom, fog, a sky that turns from day to night, and thousands of lights. Most of it is
**Neon World**, the engine's 3D test bed: a 4 km city round an old town, with its citizens, its wildlife and its
weather. The rest is **Neon Halls**, the first-person example in this repository, and Neon FPV, the shooter the first-person
kit grew from.

## ▸ From the air

The ground is one height field kept on the GPU and drawn in rings round the eye; the buildings, lamps and trees are
meshes kept on the GPU, drawn by instancing (up to 32,768 copies a frame), and whatever the camera and the shadow maps
cannot see is culled before it costs anything. That is what lets the view go up.

<table>
  <tr>
    <td width="50%"><img src="media/world-fly-night.webp" alt="Flying low between towers at night, lit windows rushing past, a pink neon roof edge sweeping by"><br><sub><b>Downtown at night</b>, 150 m up, between the towers.</sub></td>
    <td width="50%"><img src="media/world-timelapse.webp" alt="A time-lapse over downtown: the violet dusk turns to night, the windows light up, then rain sets in"><br><sub><b>Dusk to night</b>, twenty times faster: the windows come on, then the rain.</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="media/world-aerial.jpg" alt="A city at dusk seen from above: towers with lit windows and neon-trimmed roofs, the street grid running to a violet horizon"><br><sub><b>Downtown at dusk</b>, held still.</sub></td>
    <td width="50%"><img src="media/world-fly-valley.webp" alt="Flying low over meadows and trees in morning haze towards the city's suburbs and towers"><br><sub><b>Morning over the valley</b>, towards the suburbs and the towers.</sub></td>
  </tr>
</table>

## ▸ Water

A sea in the lit pass (`render3d/depth3d_water.h`): waves on the GPU from a table a game sets (calm to storm, from
the wind), and the same heights and slopes on the CPU, so boats and buoys ride them. Shallow to deep by the ground under
it, foam on the crests and along the shore, the sand seen through the shallows, the sky and the sun's glitter in it,
the lamps' light on it, the sun's shadows across it. Culled block by block like the ground.

<p align="center">
  <img src="media/world-sea-coast.webp" alt="Above a beach: turquoise shallows, a white line of surf along the sand, a palm, then the city's streets as the view turns" width="800"><br>
  <sub><b>The coast</b>: surf along the beach, the sand under the shallows, the city behind.</sub>
</p>

<table>
  <tr>
    <td width="50%"><img src="media/world-sea-harbour.webp" alt="Flying over a harbour by day: a pier with yellow cranes standing in a green sea, a lighthouse at the harbour mouth, hills in the haze"><br><sub><b>The harbour</b>: piers and cranes standing in the sea, the lighthouse at its mouth.</sub></td>
    <td width="50%"><img src="media/world-sea-dusk.webp" alt="The harbour at dusk: a violet sea, cranes with red warning lights, the lighthouse beam turning"><br><sub><b>At dusk</b>: the cranes' warning lights and the lighthouse's beam.</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="media/world-sea-storm.webp" alt="Rain over a grey sea breaking on a beach, a palm bending in the wind"><br><sub><b>A storm</b>: higher, sharper waves from the wind, rain over the surf.</sub></td>
    <td width="50%"><img src="media/halls-water.webp" alt="First person on a sand beach: red buoys, crates and a boat riding the waves out at sea"><br><sub><b>Riding the waves</b>: buoys, crates and a boat on the CPU's heights (Neon Halls, <code>NEON_HALLS_WATER_DEMO=1</code>).</sub></td>
  </tr>
</table>

## ▸ In first person

Walk it, or fight through it. The player's body moves the way Quake's does (`physics/pmove3d.h`), against brushes
(`physics/brush3d.h`) or a height field; the hands are posed meshes in view; monsters find their way on a walking
map (`systems/nav3d.h`, `systems/walker3d.h`), and doors, keys, pickups and explosive barrels come from the world kit.

<p align="center">
  <img src="media/world-walk.webp" alt="First person: walking past a fountain and market stalls in a plaza, a scanner in one hand and a torch in the other, towers all round" width="800"><br>
  <sub><b>A walk through the old town</b>, scanner and torch in hand.</sub>
</p>

<table>
  <tr>
    <td width="50%"><img src="media/halls-fight.webp" alt="First person in a lit store room: a walker with a torch beside a row of barrels, then the walker flashing white as it is hit"><br><sub><b>Neon Halls:</b> a walker, a row of barrels, a red key. <a href="../halls">The example</a>.</sub></td>
    <td width="50%"><img src="media/fpv-station.webp" alt="Neon FPV: an orbital station lit by ceiling strips and glowing floor vents, monsters closing in on the plasma rifle"><br><sub><b>Neon FPV</b> (archived): the shooter the first-person kit grew from.</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="media/halls-lights.webp" alt="A dark room lit by many small coloured lights moving about, a magenta spotlight sweeping across a wall"><br><sub><b>400 moving lights</b>: up to 4,096 point and spot lights a frame (`render3d/depth3d_lights.h`).</sub></td>
    <td width="50%"><img src="media/halls-gameplay.jpg" alt="A row of barrels going off one after another beside a walker in a lit store room"><br><sub><b>A chain of barrels</b>: one shot, and the row goes off.</sub></td>
  </tr>
</table>

## ▸ Light, sky and weather

A day passes; clouds, rain, mist and lightning come and go; the sun's colour, the shadows' length and the air follow
the hour. By night every building's windows glow from its own seed, and a light stands under every street lamp near
the eye.

<table>
  <tr>
    <td width="50%"><img src="media/world-night.webp" alt="A city avenue at night: towers with scattered lit windows, street lamps casting pools of light"><br><sub><b>Night downtown</b>, at street level.</sub></td>
    <td width="50%"><img src="media/world-storm.webp" alt="Rain falling down a grey avenue between tall buildings, a citizen walking towards the camera under an umbrella"><br><sub><b>Rain</b> on the avenue, a citizen under an umbrella.</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="media/world-plaza.jpg" alt="The old town's plaza in late afternoon: a market stall with glowing goods, the fountain, towers behind"><br><sub><b>The plaza at five</b> in the afternoon...</sub></td>
    <td width="50%"><img src="media/world-fountain.jpg" alt="The same plaza at night: the fountain's orb glowing, lamps along the paving, the city's lit towers all round"><br><sub><b>...and after dark.</b></sub></td>
  </tr>
</table>

## ▸ People

The city's 1,500 citizens each have a home, a job and a routine by the hour. They walk the city's paths, wait at the
crossings for the lights, step round you, stop to greet you, and put up umbrellas when it rains. Those near you are
simulated in full and drawn as whole figures; far ones cost almost nothing.

<table>
  <tr>
    <td width="50%"><img src="media/world-citizens.webp" alt="A plaza on a sunny afternoon: market stalls with glowing goods, a fountain, citizens walking, towers behind"><br><sub><b>The plaza</b> in the afternoon.</sub></td>
    <td width="50%"><img src="media/world-shop.jpg" alt="Inside a shop: shelves of glowing goods and a keeper behind the counter"><br><sub><b>A shop</b> and its keeper.</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="media/world-crossing.jpg" alt="A wide junction by day: zebra crossings, traffic signals, towers on every corner"><br><sub><b>A junction</b>: crossings, signals and their green wave.</sub></td>
    <td width="50%"><img src="media/world-shopfront.jpg" alt="A shop at night, its windows glowing warm, lamp posts either side"><br><sub><b>A shopfront</b> at night.</sub></td>
  </tr>
</table>

## ▸ Wildlife

Herds follow a leader, graze the best grass, rest in the shade at noon, go down to the shore to drink and lie down
together at night. One sees you, the alarm spreads, they run and regroup, and they remember where it happened. Birds
perch on lamps, roofs and trees, peck about the plaza and scatter when someone comes close.

<p align="center">
  <img src="media/world-wildlife.webp" alt="Long-legged grazers walking across a green meadow in the morning, the city's towers on the horizon" width="800"><br>
  <sub><b>A herd in the morning</b>, the city on the horizon.</sub>
</p>

## ▸ What draws it

| Part | Header | What it does |
|---|---|---|
| The lit pass | `render3d/depth3d.h` | Depth-buffered, 4x MSAA, HDR into bloom; sun shadows in two cascades; fog, sky and clouds; see-through and veils |
| Meshes on the GPU | `render3d/depth3d_mesh.h` | Built once, drawn by instancing; each copy tinted, glowing or see-through on its own; a reach past which it is left out |
| The ground | `render3d/depth3d_terrain.h` | One height field on the GPU, drawn in nested rings round the eye, slope-chosen materials, an optional curve |
| Culling | `render3d/depth3d_cull.h` | Copies, ground blocks and shadow casters left out where they cannot be seen, in every pass |
| Water | `render3d/depth3d_water.h` | Waves on the GPU and the same heights on the CPU; shore foam, shallows, sky and sun in it; ripples |
| Many lights | `render3d/depth3d_lights.h` | Points and spots, clustered over the screen: up to 4,096 a frame, the 1,024 that matter most shaded |
| Shapes and props | `render3d/shape3d.h`, `props3d.h` | Boxes, prisms and posed rigs; trees, rocks, crates, lamp posts, doors, pickups |
| Bodies and rooms | `physics/brush3d.h`, `pmove3d.h`, `mover3d.h` | Convex brushes, box traces, Quake's movement, doors and lifts |
| Monsters | `systems/nav3d.h`, `walker3d.h` | A walking map of the world, flow fields, walkers that chase and strike |
| Keeping it fast | `core/pacing.h`, `render/gpu_ledger.h`, `core/bench.h` | A frame-rate cap, a GPU memory ledger, a benchmark and a soak run; F12 shows the numbers |

## ▸ Start a 3D game

```sh
tools/new_game.py ../my-game --kind depth --name "My Game"
cd ../my-game && cmake --preset debug && cmake --build build && ./build/kit/my_game/my_game
```
<p align="center"><img src="media/starter-depth-gameplay.jpg" alt="The depth starter: a barrel goes off beside a walker by the red door in a lit room" width="640"><br>
<sub><b>The depth starter</b>, as <code>new_game.py</code> makes it: a lit room, a walker, a barrel, a red door.</sub></p>

A first-person game in its own repository, with a bot, achievements and tests, before a line of your own. Then
[the 3D quick start](guide/3d-quick-start.md), [the lit pass](guide/3d-lit-pass.md), [the world kit](guide/3d-world-kit.md),
[solids and movement](guide/3d-solids-and-movement.md), [walkers](guide/3d-walkers-nav.md) and
[the depth cookbook](guide/cookbook-depth.md); [MAKING_A_GAME.md](MAKING_A_GAME.md) has everything else.
