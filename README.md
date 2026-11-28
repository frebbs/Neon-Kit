# Neon Kit

A small framework for building 80s-arcade-style games in **C17 with SDL3** (SDL_GPU on Vulkan), extracted from two
finished games: [Neon Bulwark](https://github.com/frebbs/Neon-Bulwark) and [Neon Thicket](https://github.com/frebbs/Neon-Thicket).

> **Status: K1 done.** The imported baseline (Neon Thicket's code, without its art) builds and passes its tests; the next step is to open the seam between the kit and the game. [PLAN.md](PLAN.md) says what it will be and how we get there; [docs/IMPORT.md](docs/IMPORT.md) says what is in the repo now.

## What it is

Not a game engine: no editor, no scripting, no entity system. It is the layer every one of those games needed and
rebuilt by copying:

- **Platform:** window, GPU renderer with HDR bloom, a vector font, a retro synth and a music mixer, input with rebinding
  for keyboard and gamepad.
- **Game kit:** a state stack, menus and toasts, an event bus, a tuning file that is baked into the build, save files,
  hi-score tables, data-driven achievements and lifetime stats.
- **Test and bot harness:** rules that run headless and deterministically (same seed + same inputs = same game), a
  replay fingerprint, and bots that play through the same input path as a person.
- **Asset pipeline and process:** scripts for generating, processing and recording every sprite, sound, music loop
  and video clip, the capture tools for README media, the publish kit that cleans a repo for GitHub, and the working
  rules and document set for building a game with an AI coding agent.

## Hardware
Built and tested on one machine: a Ryzen 9 9950X, 64 GB, a Radeon RX 7900 XT (20 GB), three 4K screens, Arch Linux with KDE on Wayland; assets are generated on the same GPU with a local ComfyUI. Details in [docs/HARDWARE.md](docs/HARDWARE.md).

## Licence
Code: MIT (see [LICENSE](LICENSE)).
