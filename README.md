> [!IMPORTANT]
> **Moved: Neon Kit is now the [PerDia Arcade Engine](https://github.com/frebbs/PerDia-Arcade-Engine).**
> In December 2026 the engine was renamed and then split in two: the 2D and projected-3D half continues as the
> PerDia Arcade Engine, and the lit 3D half as the [PerDia Engine](https://github.com/frebbs/PerDia-Engine).
> This repository is archived and kept for reference; new work happens in the repositories above.

<h1 align="center">N E O N &nbsp; K I T</h1>

<p align="center"><b>An engine for arcade games, written in C.</b><br>
From two finished games to a lit 4 km city with its own people in three days, one version at a time.</p>

<p align="center">
  <a href="docs/README-3D.md"><b>3D</b></a> &nbsp;&middot;&nbsp;
  <a href="docs/README-2D.md"><b>2D and projected 3D</b></a> &nbsp;&middot;&nbsp;
  <a href="docs/MAKING_A_GAME.md"><b>Make a game</b></a> &nbsp;&middot;&nbsp;
  <a href="DEVELOPERS.md"><b>For developers</b></a> &nbsp;&middot;&nbsp;
  <a href="CHANGELOG.md">Changelog</a>
</p>

<p align="center">
  <img src="docs/media/world-aerial.jpg" alt="A city at dusk seen from above: towers with lit windows and neon-trimmed roofs, the street grid running to a violet horizon" width="900"><br>
  <sub><b>Neon World at dusk</b>, from the air: drawn live by the engine, no image files.</sub>
</p>

<p align="center"><sub>C17 &middot; SDL3 &middot; SDL_GPU on Vulkan &middot; Linux &middot; no editor, no scripting &middot; engine 0.34</sub></p>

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
3. **Projected 3D** (0.8 to 0.16). Perspective drawn through the 2D batch: wrapping worlds, a camera that rolls, a
   fighter round a ring station.
4. **First person** (0.20 to 0.29, 29 November). A lit, depth-buffered pass with sun shadows, rooms of brushes,
   Quake's movement, a walking map for monsters, a world kit; Linux releases; a new game in one command.
5. **A living city** (0.30 to 0.34, 30 November). Geometry kept on the GPU, culling, thousands of lights, a frame-rate
   cap, a GPU memory ledger, a sea with waves: enough to draw a 4 km city on its coast with its citizens, its wildlife,
   its weather and its nights.

<p align="center">
  <img src="docs/media/kit-showreel.webp" alt="The showreel: a city avenue at dusk and at night, rooms lit by hundreds of moving coloured lights, rain on an avenue, a plaza with stalls and a fountain, a row of barrels going off, grazing animals, a fighter diving through a station's dock, a side view of neon hills" width="900"><br>
  <sub><b>The showreel</b>: Neon World's city and coast, Neon Halls' lights and barrels, Neon Orbit's dive, the arena's side view.</sub>
</p>

<p align="center"><sub><b>34 versions in three days</b> &nbsp;&middot;&nbsp; 40,000 lines of commented C &nbsp;&middot;&nbsp; 205 engine tests, run with every game &nbsp;&middot;&nbsp; zero art files in the engine</sub></p>

## ▸ Two ways to draw a world

<table>
  <tr>
    <td width="50%"><a href="docs/README-3D.md"><img src="docs/media/world-fly-night.webp" alt="Flying low between towers at night, lit windows rushing past"></a><br>
      <b><a href="docs/README-3D.md">3D →</a></b><br>
      <sub>The lit, depth-buffered pass: cities from the air, rooms in first person, a sea with waves and surf, sun
      shadows, thousands of lights, weather, crowds and wildlife.</sub></td>
    <td width="50%"><a href="docs/README-2D.md"><img src="docs/media/orbit-dive.webp" alt="A fighter diving through a station's dock, the walls of neon lines rushing past"></a><br>
      <b><a href="docs/README-2D.md">2D and projected 3D →</a></b><br>
      <sub>Neon vectors with bloom: fixed shooters and their bosses, side views, rooms and mazes, and perspective drawn
      through the 2D batch.</sub></td>
  </tr>
</table>

## ▸ Make a game

**One command makes a new game** in its own repository, that builds, runs and passes its tests before a line of your
own:
```sh
tools/new_game.py ../my-game --kind depth --name "My Game"     # or --kind projected, --kind 2d
cd ../my-game && cmake --preset debug && cmake --build build && ./build/kit/my_game/my_game
```
<p align="center"><img src="docs/media/new-game-title.jpg" alt="The title screen of a game just made by new_game.py, NEON DEMO in pink neon above the engine's menu" width="640"><br>
<sub><b>A game seconds old</b>: its name on the title, its own save folder, the starter ready to play.</sub></p>

Then follow **[docs/MAKING_A_GAME.md](docs/MAKING_A_GAME.md)**: the files a game has and a recipe for every engine
feature, written for a developer or an AI agent, with a cookbook for each kind of game and
[the reference](docs/reference/README.md) of every public function. Building the engine, its tests, its gate and its
tools: **[DEVELOPERS.md](DEVELOPERS.md)**.

## ▸ Games built on it

| Game | What it is | |
|---|---|---|
| **Neon World** | The engine's test bed for 3D: a 4 km city, its people, its wildlife and its weather | not published |
| **Neon Bulwark** | A fixed shooter with six bosses; one of the two games the engine came from, and the game every engine change is checked against | [github.com/frebbs/Neon-Bulwark](https://github.com/frebbs/Neon-Bulwark) |
| **Neon Thicket**, **Neon Skimmer**, **Neon FPV** | Chains of light through crystal groves; a thrust craft over wrapping worlds; a first-person shooter. Archived | [Thicket](https://github.com/frebbs/Neon-Thicket), [Skimmer](https://github.com/frebbs/Neon-Skimmer), [FPV](https://github.com/frebbs/Neon-FPV) |

The example games in this repository (Neon Orbit, Neon Halls, the arena, rooms and sample) are on the
[Releases page](../../releases) as Linux tarballs (alphas).

## ▸ How it is made

A human director and an AI coding agent: features are proposed, built and tested by the agent, then played and
approved by the director. The engine grows when a game needs something another game could use. Every file starts by
saying its job, and the comments explain ownership, lifetimes and pointers for a reader learning C. Built and tested on
one machine ([docs/HARDWARE.md](docs/HARDWARE.md)).

## ▸ Licence and credits

Code: MIT ([LICENSE](LICENSE)). Third-party code: [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md). The art in the
pictures of Neon Bulwark, Neon Thicket, Neon Skimmer and Neon FPV belongs to those games and is licensed under CC BY-NC
4.0 (see `assets/LICENSE` in each); the MIT licence here does not cover it.
