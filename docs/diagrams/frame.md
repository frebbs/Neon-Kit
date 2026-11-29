# One frame

Each drawn frame (`states/play.c`, `play_draw`) the engine calls the game's `GAME_FRAME_INPUT` hook if it has one, then
`world_draw(world, renderer, art, ui_tick, alpha)`, with `alpha` how far the frame lies between the last tick and the
next. What `world_draw` does depends on the kind of game; all three end in the same 2D batch, drawn into an HDR scene,
then bloom, tone mapping and the CRT filter (`render/postfx.h`).

```mermaid
flowchart TD
    begin["renderer_begin_frame (the engine)"] --> fi["GAME_FRAME_INPUT (optional)"] --> wd["world_draw(world, r, art, ui_tick, alpha)"]
    wd --> k2d["2D: camera_begin, neon lines, shapes, sprites, particles_draw, camera_end"]
    wd --> kproj["projected: View3 / View3R, painter3_clear, painter3_add per thing, painter3_sort, draw far to near"]
    wd --> kdepth["depth: depth3_begin, solids and props, depth3_end_casters, gun, depth3_end(scene)"]
    kproj --> batch["the 2D batch (render/renderer.h)"]
    k2d --> batch
    kdepth -- "own GPU passes: copy, sun shadow, lit HDR pass with depth and MSAA, result as one picture" --> batch
    batch --> hud["the HUD, drawn last in screen units (ui/hud.h, render/font.h)"]
    hud --> post["renderer_end_frame: HDR scene, bloom, tone mapping, CRT (render/postfx.h)"]
```

The HUD is part of the same batch, drawn after the world so it lies on top and does not shake. The screens round the game
(menus, pause) are drawn by the engine through the same renderer.
