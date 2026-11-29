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
a sun, ambient light, light from the sky, up to 16 point lights, fog thicker low down, surface PATTERNS drawn in the shader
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
The pass's shaders are the engine's: `assets/shaders/kit_depth3d.*` and `kit_shadow3d.*`, copied beside every game.
A game's own shaders (`NEON_GAME_SHADERS`) may not be named `kit_...`.

## Tests
`depth3_begin_collect` makes a pass with no GPU that writes into the caller's array: a game's drawing can be checked
headless (counts, normals, materials, see-through). The camera, projection and shadow maths are pure functions
(`depth3_camera_axes`, `depth3_view_projection`, `depth3_project`, `depth3_shadow_matrix`). The engine's own checks
are `tests/test_depth3d.c`.

## Debug speed
A Debug build compiles the pass, its shapes and the array loader at -O2 (`NEON_KIT_FAST_DEBUG`, on by default) with the
sanitizers still on: at -O0 a 3D game plays at a fraction of its speed. `-DNEON_KIT_FAST_DEBUG=OFF` to step through them.
