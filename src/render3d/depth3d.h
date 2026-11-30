/* =============================================================================
 * render3d/depth3d.h: a depth-buffered, lit 3D pass beside the 2D batch
 *
 * OPTIONAL: a game that never calls depth3_init pays nothing (no GPU object,
 * no memory; its shaders are files on disk). Neon FPV is the worked example
 * (docs/guide/3d-lit-pass.md).
 *
 * WHY. The engine's renderer (render/renderer.h) draws 2D triangles in the
 * order they are given: a 3D scene must be sorted far to near (painter3d.h),
 * which goes wrong for rooms seen from inside, where long walls, floors and
 * small things overlap in depth. A DEPTH BUFFER fixes that for good: the GPU
 * keeps, for every pixel, how near the nearest thing drawn there is, and
 * draws a new pixel only if it is nearer. Then the order does not matter.
 *
 * HOW. Between renderer_begin_frame and renderer_end_frame (that is, in a
 * game's world_draw), the frame's command buffer (renderer_frame_commands)
 * is open and no render pass is running. Depth3 records its OWN passes on it, before the
 * renderer records its 2D pass at the end of the frame:
 *   1. a copy pass: this frame's 3D vertices to the GPU;
 *   2. a SHADOW pass: the same triangles, depth only, seen from the sun
 *      (depth3d_shadow.c): what the sun reaches;
 *   3. a render pass into an HDR colour texture with a depth texture (4x
 *      multisampling where the GPU has it, resolved into a texture the
 *      shaders can read), lit per pixel by kit_depth3d.frag, with faint DETAIL
 *      pictures over the surfaces (depth3d_detail.c: grime, grain, bark);
 * then it hands that colour texture to the 2D batch as ONE picture covering
 * the screen (renderer_sprite). So the engine's bloom and tone mapping still
 * apply to the 3D scene, and everything drawn after (the HUD) lies on top.
 *
 * THE LOOK: what the shaders draw inside a pattern, the starry sky, the
 * planet's rings and the clouds (sizes, colours, heights) is the game's
 * choice: a Depth3Look (depth3_look_default fills the engine's values;
 * depth3_set_look gives the game's own). The light and air of a scene (fog,
 * sun, sky colours, shadows, clouds' cover) come with each frame's Depth3Scene.
 *
 * COORDINATES: the world as render3d uses it (render3d/math3d.h): x east,
 * y up, z north, in the game's units (metres: the look's, the shadows' and the details'
 * sizes are given in them). The camera is
 * given by its eye, YAW (0: looking north, +z; a quarter turn: east) and
 * PITCH (radians DOWN from level), as View3 (render3d/view3d.h).
 *
 * DEPTH: "reversed" and with no far plane (depth3_view_projection): the
 * depth stored is near / distance, 1 at the near plane falling towards 0
 * far away, compared with GREATER. With a floating-point depth texture this
 * keeps precision at every distance, so far walls never flicker through
 * each other ("z-fighting").
 *
 * OWNERSHIP AND LIFETIME: the Depth3 owns its GPU objects (made by
 * depth3_init, released by depth3_shutdown before the device goes); the
 * device is BORROWED. The vertex memory written between depth3_begin and
 * depth3_end is the GPU's mapped transfer buffer: valid only in between.
 * No allocation per frame: the buffers have fixed sizes (DEPTH3_MAX_VERTICES).
 *
 * TESTS: depth3_begin_collect makes a Depth3 with no GPU that writes its
 * vertices into the caller's array, as the renderer's collecting mode does,
 * so drawing code can be checked headless.
 *
 * USED BY halls/ (game/world_draw.c, game/scene_draw.c) and Neon FPV. The
 * pattern: ONE Depth3 for the run, owned by the game (a static is fine),
 * made on the first frame that has a GPU and released by the game's GPU
 * shutdown hook; each frame begin, add faces, end. The scene (Depth3Scene)
 * starts from depth3_scene_default (halls' late afternoon: a sky, a sun,
 * ambient light, fog and shadows); the caller then sets the eye and the
 * view each frame, and whatever light and air are its own.
 *
 * Example (from halls/game/world_draw.c):
 *     static Depth3 g_depth;                       // one for the run
 *     (void)depth3_init(&g_depth, renderer_gpu(r)); // once, on a frame with a GPU
 *     if (depth3_begin(&g_depth, r)) {
 *         Depth3Scene scene;
 *         depth3_scene_default(&scene);            // then eye, yaw, pitch, time ... (halls fills its own)
 *         depth3_polygon(&g_depth, pts, 4, normal, color, 0.0f, DEPTH3_PATTERN_PANELS);
 *         depth3_end_casters(&g_depth);             // the gun in hand casts no shadow
 *         depth3_end(&g_depth, r, &scene);
 *     }
 *     depth3_shutdown(&g_depth);                   // in the GPU shutdown hook
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL.h>
#include "render/renderer.h"
#include "render/gpu_staging.h"     /* the transfer buffer kept for uploads */
#include "render/texture_array.h"   /* the detail pictures' array texture */
#include "render3d/math3d.h"
#include "render3d/depth3d_cull.h"   /* Depth3Cull: what depth3_end leaves out of each pass */

/* One vertex as the GPU sees it (kit_depth3d.vert's inputs, in this order). */
typedef struct Depth3Vertex {
    float x, y, z;        /* the point in the world */
    float nx, ny, nz;     /* the face's normal: length 1, pointing out of it (the side that is lit) */
    float r, g, b;        /* the surface's own colour (albedo), 0..1 */
    float emissive;       /* its own glow: 0 = none; the colour times this is added, unlit (may exceed 1: it blooms) */
    float pattern;        /* a MATERIAL CODE (depth3_material_code): the DEPTH3_PATTERN_ the shader draws,
                           * and the detail picture over it with its strength; the pattern alone if none */
    float see_through;    /* 0 = solid (the default a zeroed vertex gets) .. 1 = invisible: SCREEN-DOOR
                           * transparency, see depth3_set_see_through; DEPTH3_VEIL + 0..1: the same
                           * see-through on a VEIL, which never casts a shadow (its corners may differ) */
} Depth3Vertex;

/* A VEIL's see-through is stored as DEPTH3_VEIL plus its value (kit_depth3d.frag
 * takes it off again). A veil's corners differ (a soft puff is thick in the
 * middle and gone at its rim), and the shadow pass decides corner by corner
 * (a see-through over a half: no shadow), so a triangle half in, half out
 * would cast a torn sliver: marked as a veil, none of its corners casts. */
#define DEPTH3_VEIL 2.0f

/* The surface details kit_depth3d.frag draws per pixel (its PATTERN_ constants). */
typedef enum Depth3Pattern {
    DEPTH3_PATTERN_PLAIN,     /* the albedo only */
    DEPTH3_PATTERN_PANELS,    /* wall panels 2 x 1 with seams, each a little different */
    DEPTH3_PATTERN_GRATING,   /* floor plates 1 x 1 with seams and a fine grating */
    DEPTH3_PATTERN_LAVA,      /* flowing molten crust (animated; give it emissive) */
    DEPTH3_PATTERN_ROCK,      /* noisy natural rock */
    DEPTH3_PATTERN_SKY,       /* the sky by direction: stars, nebula, the planet; unlit, no fog */
    DEPTH3_PATTERN_STRIPES,   /* diagonal hazard stripes over the albedo */
    DEPTH3_PATTERN_SAND,      /* wind-blown dust: mottled, with ripples on faces looking up */
    DEPTH3_PATTERN_HULL,      /* painted plating: big panels, seams, an accent stripe low on walls */
    DEPTH3_PATTERN_GLASS,     /* glowing glass panels in a frame grid (give it emissive) */
} Depth3Pattern;

/* SURFACE DETAIL TEXTURES. Over the pattern, a face may have a DETAIL: a
 * greyscale picture of fine wear (grime, scratches, grain, pores) that
 * shades its colour a little lighter or darker round 1.0 and tilts its
 * normal a little (a faint relief in the light). Detail number 0 is none;
 * 1..DEPTH3_MAX_DETAILS are the pictures depth3_load_details was given, in
 * order. There are no UVs to author: the shader projects the picture onto
 * the face from its WORLD position along the three axes ("triplanar"),
 * blending the projections by how much the face looks along each, so walls,
 * floors, ramps and round shapes all get it, at one scale in metres.
 *
 * NO VERTEX GROWTH: a vertex's 'pattern' float carries the detail number
 * and its strength beside the pattern (depth3_material_code): a whole
 * number below 2^24, so a float holds it exactly. A picture that is
 * missing leaves its detail flat: the face is drawn as without it. */
enum {
    DEPTH3_MAX_DETAILS = 8,          /* detail pictures at most (numbers 1..8) */
    DEPTH3_DETAIL_SIZE = 1024,       /* every picture is made this square in the texture (scaled to it) */
    DEPTH3_CODE_DETAIL = 16,         /* material code = pattern + 16 * detail + 256 * strength step */
    DEPTH3_CODE_STRENGTH = 256,
    DEPTH3_STRENGTH_STEPS = 63,      /* strength 0..DEPTH3_STRENGTH_MAX in this many steps */
};
#define DEPTH3_STRENGTH_MAX 2.0f

/* Which sky PATTERN_SKY paints (kit_depth3d.frag's SKY_ constants). */
typedef enum Depth3Sky {
    DEPTH3_SKY_SPACE,        /* black space: stars, a nebula band, the planet */
    DEPTH3_SKY_ATMOSPHERE,   /* a planet's sky: the fog colour at the horizon to 'sky_zenith' overhead,
                              * the sun's disc and glow, a ringed planet seen through the air, drifting clouds */
} Depth3Sky;

/* Vertices a frame: 3 per triangle, so about 87,000 triangles; 48 bytes each
 * (12.6 MB of GPU buffer, once). */
enum { DEPTH3_MAX_VERTICES = 262144 };
/* Lights given with the scene (Depth3Scene.lights). Many more, and spot
 * lights, are added with depth3_add_light (render3d/depth3d_lights.h); both
 * kinds are shaded the same way, by clusters of the view. */
enum { DEPTH3_MAX_LIGHTS = 16 };

/* A POINT LIGHT for this frame's scene (Depth3Scene.lights): a copied value,
 * nothing owned; props3_lamp_post returns one for a lamp it draws. */
typedef struct Depth3Light {
    Vec3  pos;        /* where it is, in the world */
    float radius;     /* it lights nothing farther than this; its strength falls smoothly to 0 there */
    Color color;      /* HDR: 1 is bright; a is unused */
} Depth3Light;

/* What the shader needs to know about this frame's scene. */
typedef struct Depth3Scene {
    Vec3  eye;
    float yaw, pitch;       /* radians, as View3: yaw 0 looks north (+z), pitch > 0 looks down */
    float fov_x;            /* the horizontal field of view, radians */
    float near;             /* nothing nearer than this is drawn (the game's units); > 0 */
    float time;             /* seconds, for animated patterns */
    Color fog;              /* the colour far things fade into */
    float fog_density;      /* per unit of distance: 0 = no fog */
    Vec3  sun_dir;          /* TOWARDS the sun (normalised by depth3_end) */
    Color sun;              /* its light (0: none) */
    Color ambient;          /* light from everywhere */
    Color sky_up;           /* extra ambient on faces looking up (light from the sky) */
    Vec3  planet_dir;       /* the planet in the sky (PATTERN_SKY): its direction ... */
    float planet_radius;    /* ... and angular radius, radians (0: no planet) */
    Color planet_color;
    int   sky;              /* a Depth3Sky */
    Color sky_zenith;       /* DEPTH3_SKY_ATMOSPHERE: the sky's colour straight up (the horizon is 'fog') */
    /* SUN SHADOWS: a square shadow map fitted round the eye (depth3_shadow_matrix). */
    int   shadow_map_size;     /* texels a side (0: no shadows; the map is then tiny and unused) */
    float shadow_range;        /* metres from the NEAR map's middle to its edge (sharp shadows) */
    float shadow_far_range;    /* the same for the FAR map round it (softer); farther away, no shadow */
    float shadow_depth;        /* metres the map reaches towards and away from the sun, from its middle */
    float shadow_normal_bias;  /* metres a point is moved out along its normal before the test (no "acne") */
    float shadow_slope_bias;   /* depth bias scaled by a face's slope to the sun (the shadow pipeline's) */
    float shadow_strength;     /* 0..1: how much of the sun a shadow takes away */
    /* THE AIR: clouds (DEPTH3_SKY_ATMOSPHERE only), height fog, the sun's glow in the fog. */
    float cloud_speed;         /* metres a second the clouds drift */
    float cloud_cover;         /* 0..1: how much of the sky they cover */
    float fog_falloff;         /* per metre: the fog thins this fast with height above y = 0 (0: even) */
    float sun_scatter;         /* how much the fog takes the sun's colour, looking towards it */
    /* SURFACE DETAIL (depth3_load_details): */
    float detail_strength;     /* all details' shading times this (0: flat, as with no pictures) */
    float detail_bump;         /* how much a detail tilts the normal (0: shading only) */
    float detail_tile[DEPTH3_MAX_DETAILS];   /* metres one repeat of detail 1, 2... covers (0 counts as 2) */
    Depth3Light lights[DEPTH3_MAX_LIGHTS];
    int   light_count;
    /* LIGHTS FADE with their distance from the eye: gone at this many metres,
     * fading over the last fifth (0: they never fade; a Depth3Lamp may have
     * its own). It also sets how deep the light clusters reach (depth3d_lights.h). */
    float light_fade_distance;
} Depth3Scene;

/* THE LOOK: the numbers the shaders draw with inside a pattern and the sky,
 * a game's own choice (depth3_set_look). depth3_look_default fills the
 * engine's values, which are Neon FPV's look; a game changes what it wants.
 * Sizes are in metres (the world's units), colours 0..1 (a is unused). */
typedef struct Depth3Look {
    /* PATTERNS (Depth3Pattern): */
    float panel_width, panel_height;       /* PANELS: one wall panel (2 x 1) */
    float rib_width, rib_height;           /* PANELS: the faint ribs across them (0.5 x 4) */
    float plate_size;                      /* GRATING: one floor plate (1) */
    float grating_size;                    /* GRATING: the fine grating's spacing (0.125) */
    float hull_width, hull_height;         /* HULL: one painted plate (3 x 1.5) */
    float hull_band_low, hull_band_high;   /* HULL: the paint band on walls, heights above y = 0 (0.85 .. 1.2) */
    Color hull_band;                       /* HULL: its colour (an orange) */
    float stripe_repeat;                   /* STRIPES: stripes a metre, diagonally (1.25) */
    Color stripe_dark;                     /* STRIPES: the dark ones' colour */
    float glass_frame;                     /* GLASS: the frame grid's spacing (1) */
    /* THE SPACE SKY (DEPTH3_SKY_SPACE): */
    Color space;                           /* the black of space */
    Color stars;                           /* the stars' colour (HDR: they are times star_brightness) */
    float star_share;                      /* the share of the sky's cells holding a star (0.0035) */
    float star_brightness;                 /* 2.5 */
    Color nebula;                          /* the faint band across the sky */
    /* THE PLANET'S RINGS (both skies' planets; DEPTH3_SKY_ATMOSPHERE draws them): */
    Vec3  ring_axis;                       /* the rings' axis (normalised by the shader) */
    float ring_inner, ring_outer;          /* their extent, in planet radii (1.35 .. 2.35; inner >= outer: none) */
    float ring_gap;                        /* the dark gap in them, in planet radii (1.85) */
    /* THE CLOUDS (DEPTH3_SKY_ATMOSPHERE; their speed and cover are the scene's): */
    float cloud_height;                    /* the cloud layer's height, metres (600) */
    float cloud_scale;                     /* how fine they are: noise cells a metre (0.0035) */
    float wind_x, wind_z;                  /* the way they drift (times the scene's cloud_speed) */
    float cloud_shadow;                    /* how much of the sun a thick cloud's shadow takes away (0.55) */
    /* VEILS (shape_veil, render3d/shape3d.h): built on the CPU, so these are read there. */
    float veil_soft_edge;                  /* the share of a veil's radius over which it thins to nothing at its rim */
    float veil_near_fade;                  /* metres from the eye a veil starts thinning away (0: no fade) */
    float veil_near;                       /* metres from the eye it is gone: the scene's near plane */
} Depth3Look;

/* THE PASS: its GPU objects, its look and this frame's vertices. The caller
 * owns the struct itself (a static or a field, never copied while in use);
 * the fields are the pass's own: read 'dropped' and 'failed' to check a
 * frame, change nothing else by hand. Zeroed by depth3_init's failure and by
 * depth3_shutdown, so a zeroed Depth3 is a safe "no 3D pass". */
typedef struct Depth3 {
    SDL_GPUDevice *gpu;                        /* BORROWED: the App's device */
    /* OWNED GPU objects (depth3_init / depth3_shutdown). */
    SDL_GPUGraphicsPipeline *pipeline;
    SDL_GPUBuffer           *vertex_buffer;
    SDL_GPUTransferBuffer   *transfer;
    GpuStaging               staging;   /* OWNED: kept for uploads (a mesh's vertices): no GPU object made per upload */
    /* OWNED render targets, made again whenever the size changes. */
    SDL_GPUTexture *color;        /* the finished picture, read by the 2D batch (single-sampled) */
    SDL_GPUTexture *color_msaa;   /* drawn into when multisampling; resolved into 'color'. NULL without MSAA */
    SDL_GPUTexture *depth;
    Uint32 width, height;
    SDL_GPUSampleCount  samples;
    SDL_GPUTextureFormat depth_format;
    /* OWNED shadow objects (depth3d_shadow.c), made on the first frame and
     * again when the tuned size or bias changes. */
    SDL_GPUGraphicsPipeline *shadow_pipeline;
    SDL_GPUTexture          *shadow_map;       /* depth from the sun, read through shadow_sampler */
    SDL_GPUSampler          *shadow_sampler;   /* a COMPARE sampler: it answers "lit?" (0..1), filtered */
    SDL_GPUTextureFormat     shadow_format;
    Uint32                   shadow_size;      /* one cascade's texels a side (the texture is twice as wide) */
    float                    shadow_bias;      /* the slope bias shadow_pipeline was made with */
    /* OWNED detail pictures (depth3_load_details): one layer each in an
     * array texture (render/texture_array.h); a 1 x 1 flat one until they
     * are loaded. Its 'loaded' bit n set: detail n + 1 has its picture. */
    TextureArray             detail_map;
    SDL_GPUSampler          *detail_sampler;   /* filtered, mipmapped, repeating */
    /* The game's look (depth3_set_look): the engine's until it gives one. */
    Depth3Look               look;
    /* OWNED objects for RETAINED MESHES (render3d/depth3d_mesh.h), made by
     * the first depth3_mesh_init on this pass (NULL until then, so a game
     * with no meshes pays nothing): their pipelines (the shadow one made
     * with the shadow map), the GPU buffer of this frame's instances and its
     * transfer buffer, and the CPU list depth3_mesh_draw appends to
     * (DEPTH3_MAX_INSTANCES entries, allocated once; its type is private
     * to depth3d_mesh.c, hence only a pointer to a declared struct here). */
    SDL_GPUGraphicsPipeline   *mesh_pipeline;
    SDL_GPUGraphicsPipeline   *mesh_shadow_pipeline;
    SDL_GPUBuffer             *instance_buffer;
    SDL_GPUTransferBuffer     *instance_transfer;
    struct Depth3InstanceItem *instances;
    Uint32                     instance_count;      /* instances this frame */
    Uint32                     instances_dropped;   /* instances (and terrain draws) refused this frame: should stay 0 */
    /* OWNED objects for the GPU GROUND (render3d/depth3d_terrain.h), made by
     * the first depth3_terrain_init on this pass: its pipelines and the list
     * of this frame's terrain draws (DEPTH3_MAX_TERRAINS, allocated once). */
    SDL_GPUGraphicsPipeline   *terrain_pipeline;
    SDL_GPUGraphicsPipeline   *terrain_shadow_pipeline;
    struct Depth3TerrainItem  *terrains;
    int                        terrain_count;       /* terrain draws this frame */
    /* CULLING (render3d/depth3d_cull.h): worked out by depth3_end; its
     * 'counts' say what this frame's passes left out. */
    Depth3Cull                 cull;
    /* OWNED lists for MANY LIGHTS (render3d/depth3d_lights.h), made by
     * depth3_init: two GPU storage buffers, their transfer buffer, and the
     * CPU's lists (allocated once; private to depth3d_lights.c). Read the
     * counts after depth3_end: lights shaded, lights left out (over
     * capacity: the least important; should stay 0), and (box, light)
     * pairs left out when the lists were full. */
    struct Depth3LightSet     *light_set;
    Uint32                     lights_shaded;
    Uint32                     lights_dropped;
    Uint32                     light_refs_dropped;
    /* OWNED objects for WATER (render3d/depth3d_water.h), made by
     * depth3_water_init (NULL until then): its pipeline, ring grid and the
     * frame's queue (DEPTH3_MAX_WATERS), in a struct private to depth3d_water_gpu.c. */
    struct Depth3WaterPass    *water;
    int                        water_count;         /* water draws this frame */

    /* This frame's vertices: the mapped transfer buffer, or the caller's array (collecting). */
    Depth3Vertex *vertices;
    Uint32        count, capacity;
    Uint32        dropped;        /* vertices refused this frame (the buffer was full): should stay 0 */
    Uint32        cast_end;       /* vertices before this cast shadows (depth3_end_casters); all by default */
    float         see_through;    /* what depth3_polygon gives its vertices (depth3_set_see_through); 0 each frame */
    int           detail;         /* ... and the detail and its strength (depth3_set_detail); none each frame */
    float         detail_strength;
    bool          collecting;     /* no GPU: depth3_begin_collect */
    bool          in_frame;       /* between depth3_begin and depth3_end */
    bool          failed;         /* the last depth3_end drew no scene: its shadow map or pass failed (logged) */
} Depth3;

/* Makes the pipeline and buffers on 'gpu' (BORROWED: kept in d->gpu, so it
 * must outlive the Depth3), with the engine's look. 'd' is zeroed first.
 * On purpose: init takes a Depth3 whose memory may never have been set (it
 * cannot tell old GPU objects from leftover bytes), so it releases nothing:
 * a Depth3 that was initialised already must be given to depth3_shutdown
 * before a second depth3_init, or its GPU objects leak. False
 * (logged) if the GPU lacks what is needed or 'gpu' is NULL; the Depth3 is
 * then left zeroed and depth3_begin refuses. */
bool depth3_init(Depth3 *d, SDL_GPUDevice *gpu);
/* Releases every GPU object and zeroes 'd'; safe on a zeroed or collecting
 * Depth3 (a collecting one is only zeroed: its buffer stays the caller's). */
void depth3_shutdown(Depth3 *d);

/* Fills '*scene' (out: every byte written) with the scene a game starts
 * from: the halls example's late afternoon (its game/world_draw.c and
 * data/tuning.cfg). The eye at the origin looking north, level, 96 degrees
 * across, nothing nearer than 0.05, time 0; a warm sun (1.25, 1.08, 0.88)
 * from (0.45, 0.72, 0.40), a little ambient (0.10, 0.11, 0.13) and sky light
 * (0.10, 0.13, 0.18); the planet's sky (DEPTH3_SKY_ATMOSPHERE): a blue
 * zenith (0.20, 0.36, 0.68) over a grey-blue haze (0.46, 0.52, 0.62)
 * 0.012 dense a metre, thinning 0.04 a metre up, 0.7 of it taking the
 * sun's colour; a ringed planet low in the north-west; clouds over 0.4 of
 * the sky drifting at 6 m/s; shadows from a 2048 map, sharp to 30 m and soft
 * to 90, 150 m deep, biases 0.03 and 1.5, strength 0.85; detail pictures at
 * strength 1 with a bump of 0.4 (Neon FPV's), each over 2 m; no point
 * lights. A filled pointer rather than a returned value, as
 * depth3_look_default: the struct is large (its lights array). Each frame:
 *     Depth3Scene scene;
 *     depth3_scene_default(&scene);
 *     scene.eye = eye;
 *     scene.yaw = yaw;
 *     scene.pitch = pitch;
 *     scene.time = time; */
void depth3_scene_default(Depth3Scene *scene);

/* Fills '*look' (out) with the engine's look (Depth3Look's comments give each value). */
void depth3_look_default(Depth3Look *look);
/* The game's look from now on (copied: 'look' may go). depth3_init and
 * depth3_begin_collect start with the default. Cheap: a game whose look is
 * tuned may give it every frame. */
void depth3_set_look(Depth3 *d, const Depth3Look *look);

/* Starts this frame's 3D scene for renderer 'r' (between its begin and end
 * frame). The picture is made at the size the renderer drew its scene last
 * frame (renderer_scene_width; 1920 x 1080 before the first). False: nothing can
 * be drawn this frame (skip to the HUD): no GPU, a collecting renderer, no
 * command buffer, or the targets could not be made. Resets the frame's count,
 * 'dropped', the casters mark, see-through and detail. 'r' is BORROWED. */
bool depth3_begin(Depth3 *d, Renderer *r);

/* Adds one triangle: the three vertices are COPIED as given (the current
 * see-through and detail are not applied: set them in the vertices). Refused (counted in 'dropped') when
 * the frame's buffer is full or outside a frame. */
void depth3_triangle(Depth3 *d, const Depth3Vertex *a, const Depth3Vertex *b, const Depth3Vertex *c);

/* Adds 'count' vertices made before (whole triangles: a multiple of 3), at
 * once (copied): a part of the scene that does not change, kept by the caller. All
 * refused (counted in 'dropped') if they do not all fit. */
void depth3_vertices(Depth3 *d, const Depth3Vertex *vertices, Uint32 count);

/* Adds a flat convex polygon of 'count' points (3..), in order round its
 * edge, as a fan of count - 2 triangles, all with the same normal and
 * material. 'points' is read only (copied into the frame); 'normal' should
 * be length 1, pointing out of the lit side. The see-through and detail set
 * last (depth3_set_see_through, depth3_set_detail) go into every vertex.
 * Fewer than 3 points: nothing. */
void depth3_polygon(Depth3 *d, const Vec3 *points, int count, Vec3 normal, Color albedo, float emissive,
                    Depth3Pattern pattern);

/* SEE-THROUGH by "screen door": polygons added from now on (depth3_polygon,
 * and the shapes built on it) get this see-through, 0 (solid) .. 1 (gone).
 * There is no blending in this pass (it needs no sorting that way): the
 * fragment shader instead leaves out that share of the pixels, in a fixed
 * 4 x 4 dither pattern, and the bloom and multisampling blur what is left
 * into a soft veil. Faces more than half see-through cast no shadow. Set it
 * back to 0 when done; depth3_begin does too. */
void depth3_set_see_through(Depth3 *d, float see_through);

/* SURFACE DETAIL: polygons added from now on get detail picture 'detail'
 * (1..DEPTH3_MAX_DETAILS; 0: none) at 'strength' (1: as tuned; clamped to
 * 0..DEPTH3_STRENGTH_MAX). Set it back to 0 when done; depth3_begin does too. */
void depth3_set_detail(Depth3 *d, int detail, float strength);

/* Loads the detail pictures (PNG, relative to the executable, as
 * texture_load): 'paths[i]' is detail i + 1; 'count' at most
 * DEPTH3_MAX_DETAILS. Each is read as grey, evened out (its average to the
 * middle, its spread to a fixed one, so one strength means the same on all)
 * and its slope worked out for the relief, then sent to the GPU with its
 * smaller copies (mipmaps: texture_array_load, render/texture_array.h). A
 * picture that is missing or unreadable is
 * logged and left flat: never an error. Called once, after depth3_init;
 * allocates only while loading. Returns how many loaded. */
int depth3_load_details(Depth3 *d, const char *const *paths, int count);

/* Vertices added from now on this frame cast NO shadow (the gun in the
 * player's hands: it is near the eye, not in the world). They are still
 * drawn and still receive shadows. */
void depth3_end_casters(Depth3 *d);

/* Records the frame's passes on the frame's command buffer and draws the picture into the
 * renderer's batch over the whole 1920 x 1080 game area. 'scene' is read
 * (not kept) and must not be NULL for a GPU frame. If no shadow map could be
 * made, the picture is only the fog colour that frame; if the main pass
 * could not begin, nothing is drawn. Either way d->failed is true after
 * that call (and the failure logged); false after any other depth3_end.
 * Outside a frame: nothing. A collecting Depth3 only ends the frame (its
 * vertices stay readable; 'failed' false). */
void depth3_end(Depth3 *d, Renderer *r, const Depth3Scene *scene);

/* ---- Pure helpers (no GPU; the tests use them) ---------------------------- */

/* The camera's three directions for a yaw and pitch: where it looks
 * ('forward'), its right and its up, each length 1. Any may be NULL. */
void depth3_camera_axes(float yaw, float pitch, Vec3 *forward, Vec3 *right, Vec3 *up);

/* The VIEW-PROJECTION matrix (16 floats, column by column as GLSL reads a
 * mat4) for 'scene' seen on a picture 'aspect' (width / height) wide: a
 * world point p goes to clip space as M * (p, 1). Reversed depth with no far
 * plane: clip z = near, clip w = the distance ahead, so depth = near / ahead.
 * 'out' (written): an array parameter is a pointer, so the caller's 16 floats are filled. */
void depth3_view_projection(const Depth3Scene *scene, float aspect, float out[16]);

/* Shadow maps a frame ("cascades"): a sharp NEAR one, and a FAR one round
 * it, side by side in one texture (near on the left). */
enum { DEPTH3_SHADOW_CASCADES = 2 };

/* The SUN's matrix (16 floats, as above) for 'scene' and a cascade (0 near,
 * 1 far): a world point goes to that map's clip space, x and y -1..1 across
 * it (a square 2 x its range wide, centred a little ahead of the eye, seen
 * along the sun's direction), z 0 (towards the sun) .. 1 (away), w 1. The
 * centre moves in whole texels only, so shadows do not shimmer as the eye
 * moves. A size of 0 counts as 1024 for the snapping. */
void depth3_shadow_matrix(const Depth3Scene *scene, int cascade, float out[16]);

/* A world point through that matrix: its place on a 1920 x 1080 screen
 * (y down) and its depth (near / ahead, 0..1). False if it is behind the
 * near plane. For tests and for placing 2D things (labels) over 3D ones.
 * 'screen' and 'depth' are out-parameters; either may be NULL. */
bool depth3_project(const Depth3Scene *scene, Vec3 p, Vec2 *screen, float *depth);

/* The number a vertex's 'pattern' float holds: the pattern, the detail
 * (0..DEPTH3_MAX_DETAILS) and its strength (0..DEPTH3_STRENGTH_MAX, to the
 * nearest of DEPTH3_STRENGTH_STEPS steps), packed as DEPTH3_CODE_ says.
 * With no detail it is just the pattern, as before details. */
float depth3_material_code(Depth3Pattern pattern, int detail, float strength);

/* The collecting mode: a Depth3 with no GPU writing into 'buffer' (BORROWED:
 * the caller keeps it alive), 'capacity' vertices (at most
 * DEPTH3_MAX_VERTICES are used). 'd' is zeroed first, with the engine's
 * look. depth3_begin then empties it and returns true; depth3_end does
 * nothing else. */
void depth3_begin_collect(Depth3 *d, Depth3Vertex *buffer, Uint32 capacity);
