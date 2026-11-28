# Changelog: what each engine version changes for a game

For a game built on Neon Kit. The engine's version is `VERSION` in `CMakeLists.txt`; a game names the oldest version it builds
with as `NEON_GAME_NEEDS_KIT` in its `game.cmake`, and the build stops with a clear message on an older engine.

**The promise:** a game that builds on one version keeps building on the next wherever that is possible. New things are added
beside the old ones and are optional. When a change cannot avoid breaking a game, the version goes up, the entry below says
exactly what the game has to change, and the three example games in this repository are changed in the same commit, so there
is always a working example of the new way. (The two games written before the engine are a separate matter: their port log is
in `TECH_DEBT.md`.)

Newest first. "Must" = the game does not build or behaves differently until it is done. "May" = new and optional.

## 0.5 (2026-11-28)
**Must:** nothing. A game made on 0.4 builds on 0.5 unchanged (the sample and the arena do).

**Changed for every game, with nothing to do:** the engine's menus (title, launch, pause, settings, accessibility, controls) now
take the mouse: moving the pointer onto a row selects it, a left click confirms it, the right button goes back.

**May**
- **Things carried:** `ui/inventory.h`: a small list of the game's own item numbers (`inventory_add`, `inventory_remove`,
  `inventory_count_of`), and a row of slots placed by a HUD anchor (`inventory_slot_center`, `inventory_slot_at` for the mouse,
  `inventory_draw_slots`). The game draws each item in its slot.
- **Words over things:** `ui/speech.h`: a line a character says for a few seconds (`speech_say`, `speech_update`, `speech_draw`),
  and `label_draw` for the name of the thing under the pointer.
- **The mouse in a menu of your own:** `menu_set_area` before `menu_update`; `menu_row_at`.

## 0.4 (2026-11-28)
**Must:** nothing. A game made on 0.3 builds on 0.4 unchanged (the sample and the arena do).

**May**
- **Bigger tile maps:** a `Tilemap` may be up to 128 x 72 cells (it was 48 x 27), so a top-down world can be several screens
  big. It is 9 KB now: keep it in the World or `static`, not on the stack. `tilemap_draw_view` draws only the part a camera sees.
- **Changing a map:** `tilemap_blank`, `tilemap_get`, `tilemap_set`, `tilemap_cell_at`: a door opened, a wall dug through, a chest
  taken. A cell may hold any character; only '#' is solid.
- **Generated maps:** `physics/mapgen.h`: rooms joined by corridors, a pure function of a seed and a few sizes; the game is told
  where the rooms are (`map_generate`, `map_room_center`). Every room can be reached from every other.
- **Finding the way:** `physics/flow.h`: for one target, the number of steps to it from every cell (`flow_build`), and the way to
  go from anywhere (`flow_direction`, `flow_steps`). For enemies that come round the walls, and for click-to-walk.

## 0.3 (2026-11-28)
**Must:** nothing. A game made on 0.2 builds on 0.3 unchanged (the sample and the rooms game do).

**May**
- **Worlds bigger than the screen:** `render/camera.h`: a view with a place and a zoom, that follows something, stays inside the
  world's edges, and converts between world and screen (`camera_begin` / `camera_end` round the world's drawing; the HUD after).
- **Land you can build:** `physics/ground.h` gains kinds of ground: `ground_water` (a pool: a body falls in and `Body.in_water`
  says so) and `ground_bridge`; `ground_kind_at`; `ground_init` for a ground of any spacing and place; `ground_shift` to slide its
  window along a long world; `ground_draw_styled` (colours for land, water and bridges, a rippling water line, only the part in
  view). `ground_flat`, `ground_raise` and `ground_draw` work as before. The window is now 257 points (it was 97).
- **Land made up as the game moves:** `physics/landgen.h`: chunks of flat land, hills, plateaus, pools and bridged pools, each a pure
  function of a seed and the chunk's number (walk away and come back: the same land); `land_fill`, `land_follow`,
  `land_chunk_feature`. The game sets how tall and wide things may be, and how often each comes.
- **Objects from basic blocks:** `physics/blocks.h`: solid boxes placed in the world (`blocks_add`, `blocks_remove`): bodies stand on
  them, bump their heads, are stopped by their sides (`blocks_collide`); shots are stopped (`blocks_on_path`). `render/shape.h`: a
  picture made of lines, boxes, fills, rings and triangles, written as a table (`shape_draw`).
- **The mouse:** `Input.mouse_x / mouse_y` in game units, `mouse_down`, `mouse_pressed`, `mouse_moved`, `mouse_seen`;
  `renderer_window_to_game`; `camera_to_world` turns it into a place in the world.
- **A HUD that can be moved:** `ui/hud.h`: nine anchors (corners, edges, centre); `hud_place`, `hud_text`. Keep the anchors in
  the tuning file and the HUD is rearranged without a rebuild of the code.

## 0.2 (2026-11-28)
**Must**
- **Images are listed, not coded.** Delete the game's `game/art.h` and `game/art.c`; add `game/art.def` with one
  `GAME_ART(ID, "assets/...png")` line for each image; include `"render/art.h"` where `"game/art.h"` was; take `game/art.c` out of
  `game.cmake`. The ids keep their names (`ART_<ID>`), and `art_get` / `art_dot` are unchanged. The ten achievement icons and the
  dot are the engine's now (optional files `assets/sprites/icon_<name>.png`).
- **`game.cmake` sets `NEON_GAME_ID`** (a short id: the game's folder in the build tree and the prefix of its test names). The
  game's executable, data and assets are in `<build>/<id>/`.
- **The engine builds every folder in `NEON_GAMES`** (it was one folder, `NEON_GAME_DIR`).
- **Default keys:** Left Ctrl fires (it was Space), Space is the new JUMP action; gamepad: X fires, A jumps. A game's HOW TO PLAY
  text must say so. Players' saved bindings are kept.

**May**
- `NEON_GAME_NEEDS_KIT` in `game.cmake`: the oldest engine the game builds with.
- `physics/ground.h`: land as a height map, bodies with gravity, slopes, jumps.
- `physics/tilemap.h`: rooms of cells written as text, walls, sliding, line of sight.
- `core/math.h`: `segment_point_distance` (did a fast shot pass through that?).
- `render/art.h`: `art_strip_frame` and `art_strip_draw` for an animated image (frames side by side); `art_path`.
- `ACTION_JUMP` (`input_pressed(in, ACTION_JUMP)`); in menus it confirms, like FIRE.
- A snapshot run (`NEON_SNAP`) reads no keyboard or gamepad and writes no player files.

## 0.1 (2026-11-28)
The first version a game could be built on: the engine in `src/`, a game in its own folder with `game.cmake`, `game/`, `data/`,
`tests/`; the manifest `game_info.h`, `tuning_list.h`, `events.def`, `stats.def`, `sounds.def`; the contract in `ARCHITECTURE.md`.
