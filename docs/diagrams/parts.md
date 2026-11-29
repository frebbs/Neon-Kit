# The parts

The same code seen by what a game needs ([RESTRUCTURE_PLAN.md](../RESTRUCTURE_PLAN.md)): a **core** every game uses, a
**2d** part, a **3d** part, and the **first-person kit** on top of 3d. Today every game is built with all of them (the
linker leaves out what a game never calls); the parts say which half of `src/` a reader of one kind of game needs.

```mermaid
flowchart BT
    core["core: core/, input/, audio/, states/, systems/ (save, scores, achievements, stats, rack, run, kvfile, lineparse), ui/ menu, toast, theme, hud, inventory, speech, render/ renderer, postfx, shader, texture, font, neon, art, particles, shake, backdrop_lights, physics/wrap.h, render3d/math3d.h"]
    p2d["2d: physics/ ground, landgen, blocks, tilemap, mapgen, flow, spread, cellwall, shots2d, aim2d, render/ camera, shape, parallax, starfield, atlas_clip"]
    p3d["3d: render3d/ views, painter, meshes, billboard, clip, orient, particles, fog, sky, chase, shake3d, landdraw, physics/ collide3d, aim3d, heightmap, scatter, ui/ radar, minimap, reticle, blip"]
    fps["first-person kit: render3d/ depth3d (and its shadow and detail passes), shape3d, props3d, render/ texture_array, physics/ brush3d, brushgrid3d, mover3d, pmove3d, systems/ nav3d, doors3d, pickups3d, hazards3d, walker3d"]
    p2d --> core
    p3d --> core
    fps --> p3d
    fps --> core
    sample(["sample, arena, rooms"]) --> p2d
    orbit(["orbit"]) --> p3d
    halls(["halls"]) --> fps
```

An arrow points from a part to a part it needs (`tools/check_parts.py` checks the includes against the `NEON_KIT_PART_*`
lists in CMakeLists.txt, with no exceptions). `physics/wrap.h`, `core/hash.h` and `core/noise.h` are shared by 2d and 3d
and count as core, and so does `render3d/math3d.h` (the `Vec3` maths `wrap.h` uses: header only). A 2D game includes
no `render3d/` header; a projected game no first-person header; a depth game may use everything.
