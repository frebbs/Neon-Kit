# The layers

The engine's code is in `src/`, one folder a layer. A layer includes only the layers drawn below it here (ARCHITECTURE.md,
"The kit's layers"), plus the game's contract headers (`game/...`), which every layer may read. Two written exceptions:
`render3d/landdraw.h` reads `physics/heightmap.h` (the land it draws), and `physics` uses `render3d/math3d.h` (the 3D
vector). `src/defaults/game/` holds the lists a game may leave out.

```mermaid
flowchart TD
    states["states: the screens (title, launch, play, pause, settings, scores...)"]
    systems["systems: save, scores, achievements, stats, rack, run rules, nav3d, doors3d, pickups3d, hazards3d, walker3d"]
    core["core: the App and main loop, events, rng, maths, tuning, snapshots, bench"]
    ui["ui: menus, toasts, theme, HUD anchors, inventory, speech, radar, minimap, reticle"]
    audio["audio: mixer, synth, music, event to sound"]
    physics["physics: 2D ground, tilemap, flow..., 3D collide3d, brushes, pmove3d, heightmap..."]
    input["input: keys, pad, mouse, actions, rebinding"]
    render3d["render3d: views, painter, meshes, clipping, depth3d, shape3d, props3d"]
    render["render: renderer, post effects, font, neon lines, sprites, particles, camera"]
    game[("game/ lists: game_info.h, events.def, tuning_list.h, actions.def...")]
    states --> systems --> core --> ui --> audio --> physics --> input --> render3d --> render
    physics -. "math3d.h only" .-> render3d
    render3d -. "landdraw.h reads heightmap.h" .-> physics
    render --- game
    core --- game
    states --- game
```

The arrows point from a layer to the next one it may include; a layer may include any layer further down the chain too.
The source lists by part and a layering test are the restructure plan's first steps
([RESTRUCTURE_PLAN.md](../RESTRUCTURE_PLAN.md)).
