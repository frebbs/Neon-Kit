# The lit 3D pass and posed shapes

Part of the guide to making a game on Neon Kit: [the contents](../MAKING_A_GAME.md). For a **3D depth** game. The 3D chapters, in reading order for a depth game: [the quick start](3d-quick-start.md), [the lit pass](3d-lit-pass.md), [solids and movement](3d-solids-and-movement.md), [walkers and their way](3d-walkers-nav.md), [the world kit](3d-world-kit.md); [3D recipes](07-3d-recipes.md) is the projected kind's chapter and holds the 3D pieces both kinds share.

`render3d/depth3d.h` is a depth-buffered, lit 3D pass beside the 2D batch; `render3d/shape3d.h` builds solid things for it
from posed frames. Neon FPV (a first-person shooter in its own repository) is the worked example: its `game/scene3d.c`
owns the pass, and its `game/*_draw.c` files draw the level, the monsters and the gun through it.

## What it is
The renderer (`render/renderer.h`) draws 2D triangles in the order given: a 3D scene through `painter3d.h` is sorted far
to near, which fails for rooms seen from inside. The lit pass has a DEPTH BUFFER, so order does not matter. Each frame it
records its own GPU passes on the frame's command buffer: a copy of the frame's vertices, a depth-only pass from the sun
(shadows in two cascades), and a render pass into an HDR picture (4x multisampling where the GPU has it), lit per pixel:
a sun, ambient light, light from the sky, any number of point and spot lights (clustered), fog thicker low down, surface PATTERNS drawn in the shader
(panels, grating, lava, rock, stripes, sand, hull plating, glass, the sky), optional greyscale DETAIL pictures projected
from the world position (no UVs), and screen-door see-through. That picture goes into the 2D batch over the whole game
area, so bloom and tone mapping apply and the HUD is drawn on top.

Optional: a game that never calls `depth3_init` pays nothing.

## How a game uses it
1. Keep ONE `Depth3` for the run (it owns GPU objects). Make it the first time a real frame asks for it, and release it
   in the game's `GAME_GPU_SHUTDOWN` hook (`game/game_info.h`).
2. Optionally load detail pictures once after `depth3_init` (`depth3_load_details`: a missing file is drawn flat).
3. Optionally give the game's LOOK (`Depth3Look`: the patterns' sizes and colours, the starry sky, the planet's rings,
   the clouds' height and drift, the veils' soft edge and near fade): start from `depth3_look_default`, change what is
   the game's, `depth3_set_look`. Cheap enough to give every frame when the values are tuned.
4. Each frame in `world_draw`: `depth3_begin`, then add triangles (`depth3_polygon`, `depth3_triangle`,
   `depth3_vertices` for a cached part, the shapes), then `depth3_end` with a `Depth3Scene` (the eye, yaw, pitch, field
   of view, fog, sun, sky, lights, shadow and detail settings). Whatever is drawn after it in the 2D batch lies on top.

```c
#include "render3d/depth3d.h"
#include "render3d/shape3d.h"

static Depth3 g_pass;         /* the game's, for the whole run */
static bool   g_pass_tried;

static Depth3 *pass_for(Renderer *r)
{
    SDL_GPUDevice *gpu = renderer_gpu(r);   /* NULL for a collecting renderer (tests) */
    if (gpu == NULL) return NULL;
    if (!g_pass_tried) {
        g_pass_tried = true;
        depth3_init(&g_pass, gpu);          /* false (logged) on a GPU without what it needs */
    }
    return &g_pass;
}

void draw_scene(Renderer *r, Vec3 eye, float yaw, float pitch, float time)
{
    Depth3 *d = pass_for(r);
    if (d == NULL || !depth3_begin(d, r)) return;
    const Paint crate = { { 0.6f, 0.45f, 0.3f, 1.0f }, 0.0f };
    const Frame3 f = frame3_yaw(vec3(0.0f, 0.5f, 4.0f), time);
    shape_box_in(d, &f, vec3(0, 0, 0), vec3(0.5f, 0.5f, 0.5f), crate);
    Depth3Scene s;
    SDL_memset(&s, 0, sizeof s);
    s.eye = eye; s.yaw = yaw; s.pitch = pitch;
    s.fov_x = 1.6f; s.near = 0.05f; s.time = time;
    s.fog = (Color){ 0.1f, 0.1f, 0.15f, 1 }; s.fog_density = 0.02f;
    s.sun_dir = vec3(-0.5f, 0.6f, 0.3f); s.sun = (Color){ 1.0f, 0.9f, 0.8f, 1 };
    s.ambient = (Color){ 0.15f, 0.15f, 0.2f, 1 };
    s.shadow_map_size = 2048; s.shadow_range = 30.0f; s.shadow_far_range = 100.0f; s.shadow_depth = 100.0f;
    s.shadow_normal_bias = 0.05f; s.shadow_slope_bias = 2.0f; s.shadow_strength = 1.0f;
    depth3_end(d, r, &s);
}

void my_gpu_shutdown(struct SDL_GPUDevice *gpu)   /* #define GAME_GPU_SHUTDOWN my_gpu_shutdown */
{
    (void)gpu;
    depth3_shutdown(&g_pass);
}
```

## Meshes kept on the GPU (instancing)
The pass's own vertices are rebuilt and sent again every frame: right for what moves or changes, wasteful for a field of
rocks, a lander or a planet that look the same every frame. `render3d/depth3d_mesh.h` keeps a MESH on the GPU: made once
from an array of `Depth3Vertex` (`depth3_mesh_init`), then drawn each frame as INSTANCES (`depth3_mesh_draw` with a
`Depth3Instance`: a place, three axes whose lengths scale it, a tint and a glow, 64 bytes). `depth3_end` draws all the
copies of one mesh in one draw, in the main pass and the shadow pass; copies added after `depth3_end_casters` cast no
shadow. Normals follow any stretch (the inverse transpose). Patterns and detail pictures come from the world position,
so every copy of a rock shows its own patch of stone.

Make a mesh from any drawing code by drawing it into a collecting pass round the origin (as halls' proving ground,
`halls/game/depth_demo.c`, does with `props3_rock`):
```c
static Depth3Mesh g_rock;   /* the game's, for the run */

static void make_rock(Depth3 *pass)
{
    static Depth3Vertex shape[4096];      /* static: too big for the stack */
    Depth3 collect;
    depth3_begin_collect(&collect, shape, 4096);
    (void)depth3_begin(&collect, NULL);
    const Props3View view = { 0 };
    const Props3Rock look = props3_rock_default();
    props3_rock(&collect, &view, vec3(0, 0, 0), &look, 11u);
    depth3_end(&collect, NULL, NULL);
    (void)depth3_mesh_init(&g_rock, pass, shape, collect.count);   /* copied: 'shape' may be reused */
}

/* each frame, between depth3_begin and depth3_end */
for (int i = 0; i < rock_count; i++) {
    const Depth3Instance at = depth3_instance(rocks[i].pos, rocks[i].yaw, rocks[i].size);
    depth3_mesh_draw(d, &g_rock, &at);
}
/* frame3_instance(&f) places a mesh by a Frame3 (render3d/shape3d.h): a lander, a planet */

depth3_mesh_release(&g_rock);   /* in the GPU shutdown hook, before depth3_shutdown */
```
At most `DEPTH3_MAX_INSTANCES` (32768) instances a frame (`instances_dropped` counts the rest). A mesh must stay alive until
the `depth3_end` of every frame it is drawn in. In a collecting pass (tests) a mesh draw writes its moved vertices into the
caller's array, so the drawing is counted and checked as before (`depth3_instance_vertex` is the shader's arithmetic).

## Many lights: points and spots, clustered
`render3d/depth3d_lights.h`: the scene's own lights (`Depth3Scene.lights`, up to 16) and any added with
`depth3_add_light` (up to `DEPTH3_MAX_FRAME_LIGHTS`, 4096, a frame) are shaded the same way. A `Depth3Lamp` is a point
light, or a SPOT with an axis and two half-angles (`depth3_spot`): full inside the inner one, gone at the outer one.
Each frame `depth3_end` drops the lights out of view or faded out, keeps at most `DEPTH3_MAX_SHADED_LIGHTS` (1024) of
the rest (the brightest and nearest), and lists for each box of the view (16 x 9 tiles x 24 slices of distance, thin
near the eye) the lights that can reach it, conservatively: a box a light reaches is never left out. The lists go to the
GPU in two storage buffers and each pixel loops over its own box's list only, so the cost follows how many lights
really reach a pixel. `light_fade_distance` (the scene's, or a lamp's own `fade_distance`) fades lights out with
distance from the eye, and sets how deep the slices reach. No shadows from these lights. The binning is pure arithmetic
(`depth3_light_grid`, `depth3_lamp_cells`, `depth3_lamp_pick`), tested headless.

A mesh copy may have a LOOK of its own (`depth3_mesh_draw_look`, `Depth3InstanceLook`): a glow colour (a lamp's bulb in
its light's colour, a lit window, a hit flash; it keeps casting its shadow) and a see-through joined with its faces'
own (a ghost fading out). All zero is `depth3_mesh_draw`.

## Ground kept on the GPU (a height field drawn in rings)
`render3d/depth3d_terrain.h`: a `Depth3Terrain` is a square HEIGHT FIELD (N x N texels, a power of two, `metres_per_texel`
apart, wrapping) kept on the GPU, with an optional albedo texture of the same layout. The game fills a float array ONCE
from its own height function (`depth3_terrain_upload`; later a rectangle again when the ground changes, a crater say),
and each frame `depth3_terrain_draw` draws it round the eye as nested RINGS of one fixed grid (each ring 128 x 128 cells,
each twice as wide as the one inside), placed and shaded by the vertex shader from the texture: the CPU does nothing per
vertex. Rings morph into the coarser ring round them over their outer cells, so there are no cracks and no popping;
coarse rings read blurred levels of the field. The look (`Depth3TerrainLook`) picks a flat and a steep material by the
slope, per pixel, with a dithered band between; a tint (times the albedo); the number of rings; and an optional curve,
the ground dropping by distance² / (2 x radius) to a near horizon. Lighting, fog and sun shadows are the pass's own.
```c
static Depth3Terrain g_ground;

static void make_ground(Depth3 *pass)
{
    static float heights[1024 * 1024];   /* 4 MB: static, filled once */
    for (int z = 0; z < 1024; z++) {
        for (int x = 0; x < 1024; x++) heights[z * 1024 + x] = my_height((float)x * 0.5f, (float)z * 0.5f);
    }
    if (depth3_terrain_init(&g_ground, pass, 1024, 0.5f)) (void)depth3_terrain_upload(&g_ground, heights, 0, 0, 1024, 1024);
}

/* each frame, before depth3_end_casters (the ground casts shadows) */
Depth3TerrainLook look;
depth3_terrain_look_default(&look);
look.flat_material = depth3_material_code(DEPTH3_PATTERN_SAND, 1, 1.0f);   /* with detail picture 1 */
look.steep_material = (float)DEPTH3_PATTERN_ROCK;
look.steep_below = 0.85f;              /* steeper than about 32 degrees: rock */
look.curve_radius = 1200.0f;           /* 0: flat */
depth3_terrain_draw(d, &g_ground, &look);

depth3_terrain_release(&g_ground);     /* in the GPU shutdown hook, before depth3_shutdown */
```
The texture is a SAMPLED COPY: detail finer than a texel is not drawn, and between texels the ground is flat triangles.
Keep the game's own height function for its rules (standing, collisions); the two agree at the texels. With a curve, drop
whatever stands on the ground by `depth3_terrain_drop(&look, eye, pos)` as well. In tests the CPU side is checked
through `depth3_terrain_rings` and `depth3_terrain_vertex` (the vertex shader's arithmetic); a collecting pass only counts
a terrain draw.

Measured on the development machine (Ryzen 9 9950X, RX 7900 XT; Release, 3840 x 2160, `NEON_BENCH=1`), halls' proving
ground (`NEON_HALLS_DEPTH_DEMO`, `halls/game/depth_demo.c`): ground of 128 x 128 one-metre cells round the eye and 700
rocks, about 200,000 vertices. Built on the CPU every frame (`stream`): 6.35 ms of draw (CPU) a frame, 6.39 ms a frame
(156 fps). Kept on the GPU (`gpu`, the ground in 6 rings reaching 4 km, the rocks four meshes): 0.07 ms of draw, 1.67 ms
a frame (597 fps; 0.54 ms at RENDER 1080P); with one ring, the same triangles as the CPU ground: 1.57 ms a frame.

**Culling** (`render3d/depth3d_cull.h`) is on by itself: `depth3_end` leaves each mesh copy and each block of the ground
(8 x 8 blocks a ring) out of the main pass when it is outside the camera's view, and out of a shadow map when it is
outside that map or its shadow cannot fall on anything in view (a house behind you with the sun ahead). It never leaves
out something visible: near a corner of the view a copy may be drawn needlessly, never the other way. A copy can also be
given a reach, `depth3_mesh_draw_reach(d, &mesh, &at, &(Depth3Reach){ .max_distance = 300.0f, .min_pixels = 1.0f })`,
and a game picks a simpler mesh far off with `depth3_instance_bounds` and `depth3_projected_radius` (pixels of the game
picture). `depth3_set_culling(d, false)` draws everything, to compare; the benchmark's `culling` line counts what was
kept, and `NEON_BENCH_PARTS=1` says what culling saves (chapter 8).

## Water: a sea round the eye, its waves shared with the rules
`render3d/depth3d_water.h`: a `Depth3Water` is a plain value (no GPU objects: the pass keeps them) holding a sea's LEVEL,
up to eight WAVES and its look. Each `Depth3Wave` is a Gerstner (trochoidal) wave: a way (a yaw), a length, an amplitude, a
speed (0: deep water's own) and a steepness (0 a rounded sine .. 1 sharp crests; the surface never folds).
`depth3_water_sea(&w, storm, wind)` fills a natural set from a calm-to-storm amount. Each frame `depth3_water_draw(d, &w,
time)` draws it round the eye as nested rings of the ground's fixed grid (`depth3_terrain_rings`, 10 rings of 0.5 m cells
by default, about 16 km), each vertex placed by the waves in the vertex shader, the rings morphing into each other at their
edges as the ground's do; it is drawn last in the main pass, BLENDED, and never in the shadow pass (it casts no shadow,
receives the sun's). Like the ground, each ring is drawn block by block (8 x 8 blocks): a block whose box (the waves'
reach round it, `depth3_water_block_box`) is out of the camera's view is left out, so looking at the sky or inland costs
almost nothing.

The RULES read the same waves: `depth3_water_height_at(&w, x, z, time)` and `depth3_water_normal_at` are the surface
over a point (the Gerstner inverse, by Newton's method), so a ship bobs and tilts on the waves the player sees, and a
splash lands on them. Near the eye they agree to a fraction of a millimetre (`tests/test_water3d.c`). Far away the drawing
leaves out the waves too short for its cells (a wave is whole within about five of its lengths, if it is at least six of
ring 0's cells long), so a far ship is drawn on `depth3_water_height_seen(&w, eye, x, z, time)`, the surface as drawn.
Phases are worked out in double on the CPU and wrapped, so the sea is as smooth after days of play and kilometres out.

The look: `deep` and `shallow` colours, a FRESNEL mix with the sky mirrored (the scene's zenith and fog colours and the
sun's glow), the sun's glitter (`gloss`), the many lights (`depth3_add_light` and the scene's: the main pass's own
clustered lists) on the water and their long reflections, foam on pinched crests (more in a storm: `storm`),
and with a SHORE (`w.shore = &terrain`, a `Depth3Terrain`) foam in the last `shore_foam` metres and the ground seen
through the shallows (`clarity` metres for most of it to fade), the depth read from the terrain's height field in the
pixel shader. The normal is worked out per pixel from the same waves, each faded by the pixel's size, the lost slope
widening the glitter: far water is a soft mirror, never a shimmer, at any resolution. Fog applies as everywhere. RIPPLES
(`depth3_water_ripple(&w, x, z, time, strength)`, up to 16, each 4 s) add spreading rings and a foam patch: a cannon ball's
splash, a ship's wake (drawn only: the rules' height has none). A `curve_radius` drops the water as the ground's curve does.
```c
static Depth3Water g_sea;   /* the game's state: a value it may copy, save, change each tick */

depth3_water_default(&g_sea);
g_sea.level = 0.0f;
depth3_water_sea(&g_sea, 0.6f, wind_yaw);   /* rough */
g_sea.shore = &g_ground;                     /* optional: foam and clear shallows over this ground */
(void)depth3_water_init(pass);               /* once; depth3_shutdown releases it */

/* each frame, after the ground (between depth3_begin and depth3_end) */
depth3_water_draw(d, &g_sea, seconds);

/* the rules: a ship floats */
ship.pos.y = depth3_water_height_at(&g_sea, ship.pos.x, ship.pos.z, seconds) - ship.draught;
ship.up = depth3_water_normal_at(&g_sea, ship.pos.x, ship.pos.z, seconds);
```
At most `DEPTH3_MAX_WATERS` (2) a frame; a collecting pass only counts them (`d->water_count`). In tests,
`depth3_water_rings` and `depth3_water_vertex` are the vertex shader's arithmetic. Limits (no reflections of things,
no refraction, the view from under the water): TECH_DEBT TD-030.

## The shapes
A `Frame3` is a point, three axes and a scale. A body is a tree of frames: a limb's frame is its parent's moved to the
joint (`frame3_move`) and turned (`frame3_turn`). `shape_box_in`, `shape_taper_in`, `shape_prism_in` and
`shape_spike_in` place a solid in a frame, each face with its outward normal; `shape_quad_facing` and `shape_streak`
face the eye (sparks, tracers); `shape_veil` is a soft see-through disc (smoke, dust, a fireball) that thins to nothing
at its rim and near the eye, by the look's `veil_` values, and casts no shadow. `Paint` is a colour and a glow (the glow
is added unlit and may exceed 1, so it blooms).

## Pictures for a pass of your own
`render/texture_array.h`: `texture_array_load` reads picture files into the layers of ONE array texture, with every
mipmap made on the CPU (an array of pictures need not be a render target), a flat layer where a file is missing, never an
error. A prepare function per layer may turn a picture into what a shader wants (the detail pictures take their grey,
even it out and store its slopes). `texture_array_flat` makes a 1 x 1 stand-in a shader can always bind.

## A GPU pass of your own
The lit pass reaches the renderer only through four functions any game's own pass may use: `renderer_gpu` (the device),
`renderer_frame_commands` (the frame's command buffer, between begin and end frame; NULL otherwise and in tests),
`renderer_scene_width` (how wide to make a picture that covers the scene) and `renderer_is_collecting`.

## Shaders
The pass's shaders are the engine's: `assets/shaders/kit_depth3d.*` and `kit_shadow3d.*` (with `_mesh` and `_terrain` vertex
shaders for retained meshes and the ground, and `kit_terrain3d.glsl`, the ground's arithmetic both include; `kit_depth3d_water.*`
and `kit_water3d.glsl` for water), copied beside every game.
A game's own shaders (`NEON_GAME_SHADERS`) may not be named `kit_...`.

## Tests
`depth3_begin_collect` makes a pass with no GPU that writes into the caller's array: a game's drawing can be checked
headless (counts, normals, materials, see-through). The camera, projection and shadow maths are pure functions
(`depth3_camera_axes`, `depth3_view_projection`, `depth3_project`, `depth3_shadow_matrix`). The engine's own checks
are `tests/test_depth3d.c`.

## Debug speed
A Debug build compiles the pass, its shapes and the array loader at -O2 (`NEON_KIT_FAST_DEBUG`, on by default) with the
sanitizers still on: at -O0 a 3D game plays at a fraction of its speed. `-DNEON_KIT_FAST_DEBUG=OFF` to step through them.
