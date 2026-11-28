# Neon Kit

A small engine for building 80s-arcade-style games in code, in **C17 with SDL3** (SDL_GPU on Vulkan), grown from two
finished games: [Neon Bulwark](https://github.com/frebbs/Neon-Bulwark) and [Neon Thicket](https://github.com/frebbs/Neon-Thicket).

> **Status: K2 done.** The kit (`src/`) and a small sample game (`sample/`) are separate, and the kit is built with whichever game folder it is pointed at. Next: players and agents (K3), then porting the two games. [PLAN.md](PLAN.md) has the milestones, [ARCHITECTURE.md](ARCHITECTURE.md) the layout and what a game must supply.

## Build and run
Needs SDL3, CMake, Ninja, a C17 compiler, Python 3 and `glslc` (shaderc), on Linux.
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/sample/neon_sample                    # the sample game: arrows or WASD move, Ctrl fires, Esc pauses
./build/arena/neon_arena                      # side view with gravity: walk, Space jumps, Ctrl fires the way the gun points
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

## What it can do
These pictures come from the two games built on this code, [Neon Bulwark](https://github.com/frebbs/Neon-Bulwark) and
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

<p align="center">
  <img src="docs/media/sample-game.jpg" alt="The sample game: a vector ship, pods and the HUD" width="720"><br>
  <sub>What the kit gives you out of the box: the sample game in <code>sample/</code>, drawn with vectors, no art files.</sub>
</p>

The art in the two games' pictures belongs to those games and is licensed under CC BY-NC 4.0 (see `assets/LICENSE` in each game); the kit's MIT licence does not cover it.

## Hardware
Built and tested on one machine: a Ryzen 9 9950X, 64 GB, a Radeon RX 7900 XT (20 GB), three 4K screens, Arch Linux with KDE on Wayland; assets are generated on the same GPU with a local ComfyUI. Details in [docs/HARDWARE.md](docs/HARDWARE.md).

## Licence
Code: MIT (see [LICENSE](LICENSE)).
