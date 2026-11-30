/* =============================================================================
 * render3d/depth3d_internal.h: what the lit pass's own files share
 *
 * PRIVATE to the 3D pass: depth3d.c, depth3d_shadow.c, depth3d_mesh.c,
 * depth3d_lights.c, depth3d_terrain_gpu.c and depth3d_water_gpu.c include it; a game uses
 * depth3d.h, depth3d_mesh.h, depth3d_terrain.h and depth3d_water.h only. It holds the shaders' uniform blocks (one C struct
 * each, member for member), the pipeline makers every kind of geometry
 * shares (the same lighting, depth test and multisampling; only the vertex
 * shader and its inputs differ), a helper that copies bytes into a GPU
 * buffer once, and the hooks depth3_end calls for the geometry kept on the
 * GPU (retained meshes and the ground).
 *
 * OWNERSHIP: every pipeline made here is the caller's (the Depth3 keeps it
 * and releases it in depth3_shutdown); 'd' is borrowed for each call.
 *
 * Example (from depth3d_mesh.c):
 *     d->mesh_pipeline = depth3_make_lit_pipeline(d, "kit_depth3d_mesh.vert.spv", 0, 1, &input);
 *     // ... and in depth3_end, inside the main pass:
 *     depth3_mesh_draw_lit(d, pass, cmd, &vu, &fu);
 * ============================================================================= */
#pragma once

#include "render3d/depth3d.h"

/* The vertex shaders' uniform block (kit_depth3d*.vert, slot 0), in the
 * std140 way: every member a whole number of vec4s. */
typedef struct Depth3VertexUniforms {
    float view_projection[16];   /* the camera: world to clip space */
    float sun_matrix[DEPTH3_SHADOW_CASCADES][16];   /* the sun: world to each shadow map (depth3_shadow_matrix) */
    float shadow_bias[4];        /* x, y: metres out along the normal before the near, far shadow test */
} Depth3VertexUniforms;

/* The fragment shader's uniform block (kit_depth3d.frag), member for member
 * (std140: every member a vec4, so a C array of floats matches it with no
 * padding rules). */
typedef struct Depth3FragmentUniforms {
    float eye_time[4];
    float fog[4];
    float sun_dir[4];
    float sun_color[4];
    float ambient[4];
    float sky_up[4];
    float planet[4];
    float planet_color[4];
    float sky[4];
    float shadow[4];   /* x: one texel of the shadow map (uv), y: the shadow's strength (0: none) */
    float air[4];      /* x: cloud speed, y: cloud cover, z: the fog's falloff with height, w: sun scatter */
    float detail[4];   /* x: all details' strength, y: their relief (bump) */
    float detail_scale[DEPTH3_MAX_DETAILS / 4][4];   /* repeats per metre of detail 1, 2...; -1: no picture (skip) */
    /* The look (Depth3Look), packed four to a row: */
    float look_panel[4];   /* x, y: a panel; z, w: its ribs */
    float look_plate[4];   /* x: a floor plate, y: the grating, z: the glass frame, w: stripes a metre */
    float look_hull[4];    /* x, y: a hull plate; z, w: the band's low and high */
    float look_band[4];    /* rgb: the hull's band */
    float look_stripe[4];  /* rgb: the dark stripes */
    float look_space[4];   /* rgb: space, a: the stars' share */
    float look_stars[4];   /* rgb: the stars, a: their brightness */
    float look_nebula[4];  /* rgb: the nebula */
    float look_ring[4];    /* xyz: the rings' axis, w: the gap */
    float look_ring2[4];   /* x, y: inner and outer radius */
    float look_cloud[4];   /* x: height, y: scale, z, w: the wind's way */
    float look_cloud2[4];  /* x: the cloud shadow's strength */
    /* MANY LIGHTS (depth3d_lights.c): the clusters' shape; the lights are in storage buffers. */
    float light_grid[4];    /* x, y: pixels a tile across and down; z: slices per natural log of distance; w: lights shaded */
    float light_depth[4];   /* x: the near plane (a pixel's depth to its distance), y: the first slice's far end */
    /* THE GROUND (depth3d_terrain.h), for its draws only: x the flat material
     * code, y the steep one, z the normal's height (y) below which the ground
     * is steep, w the width of the dithered band between them. */
    float terrain[4];
} Depth3FragmentUniforms;

/* A pipeline of the main pass: 'vertex_shader' (a file in shaders/, with
 * that many vertex samplers and uniform blocks) feeding kit_depth3d.frag,
 * the inputs as 'input' says; triangle lists, no culling, reversed depth
 * tested and written, the pass's multisampling. NULL (logged) on failure. */
SDL_GPUGraphicsPipeline *depth3_make_lit_pipeline(Depth3 *d, const char *vertex_shader, Uint32 vertex_samplers,
                                                  Uint32 vertex_uniforms, const SDL_GPUVertexInputState *input);

/* A pipeline of the shadow pass: 'vertex_shader' feeding the empty
 * kit_shadow3d.frag, depth only into the shadow map's format, with the slope
 * bias the shadow map was made for. NULL (logged) on failure. */
SDL_GPUGraphicsPipeline *depth3_make_shadow_pipeline(Depth3 *d, const char *vertex_shader, Uint32 vertex_samplers,
                                                     Uint32 vertex_uniforms, const SDL_GPUVertexInputState *input,
                                                     float slope_bias);

/* Binds the main pass's fragment samplers (the shadow map, the detail
 * pictures) and pushes the two uniform blocks: called after each pipeline
 * is bound, so every kind of geometry is lit the same. */
void depth3_bind_lit(Depth3 *d, SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd, const Depth3VertexUniforms *vu,
                     const Depth3FragmentUniforms *fu);

/* Copies 'bytes' from 'data' into 'buffer' at 'offset' (its own command
 * buffer, submitted at once) through the pass's kept transfer buffer
 * (d->staging: up to 1 MB makes no GPU object). False (logged) if the GPU
 * refused. */
bool depth3_upload_buffer(Depth3 *d, SDL_GPUBuffer *buffer, Uint32 offset, const void *data, Uint32 bytes);

/* ---- Culling (depth3d_cull.c) ------------------------------------------------- */

/* Works out this frame's culling into d->cull: the camera's frustum (the
 * main pass's matrix for d's picture), each shadow map's sides from
 * 'sun_matrices' (DEPTH3_SHADOW_CASCADES x 16 floats), the way shadows fall,
 * the benchmark's switches from 'r' (may be NULL); the counts zeroed. */
void depth3_cull_prepare(Depth3 *d, const Renderer *r, const Depth3Scene *scene, const float *sun_matrices);
/* The passes (bit 0 main, bit 1 + c shadow map c) a sphere or a box may be
 * drawn in; 'casts' false: the main pass at most. All of them (as far as
 * 'casts' allows) when culling is off. */
Uint32 depth3_cull_sphere(const Depth3Cull *c, Vec3 centre, float radius, bool casts);
Uint32 depth3_cull_box(const Depth3Cull *c, Vec3 lo, Vec3 hi, bool casts);
/* False when a sphere is farther from the eye than 'max_distance' (0: no
 * limit) or spans fewer than 'min_pixels' (0: no limit) game pixels. */
bool depth3_cull_reach(const Depth3Cull *c, Vec3 centre, float radius, float max_distance, float min_pixels);

/* ---- Retained meshes (depth3d_mesh.c) ---------------------------------------- */

/* Sorts this frame's instances by mesh, culls them (d->cull: which passes
 * each may be drawn in) and copies each pass's to the GPU, one after
 * another (in the copy pass depth3_end has open). Nothing when there are none. */
void depth3_mesh_upload(Depth3 *d, SDL_GPUCopyPass *copy);
/* The casting instances into shadow map 'cascade' that can shadow the view
 * (inside the shadow pass, the cascade's viewport set; 'sun_matrix' its 16
 * floats). */
void depth3_mesh_draw_shadow(Depth3 *d, SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd, const float *sun_matrix,
                             int cascade);
/* Every instance the camera may see into the main pass, one instanced draw per mesh. */
void depth3_mesh_draw_lit(Depth3 *d, SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd,
                          const Depth3VertexUniforms *vu, const Depth3FragmentUniforms *fu);
/* Makes the shadow pipeline for meshes if meshes are in use (called when
 * the shadow map is made); false (logged) if it could not be made. */
bool depth3_mesh_shadow_init(Depth3 *d, float slope_bias);
/* Releases what depth3d_mesh.c made on the pass (safe if nothing). */
void depth3_mesh_shutdown(Depth3 *d);

/* ---- The ground (depth3d_terrain_gpu.c) ---------------------------------------- */

/* The casting terrains into shadow map 'cascade' (inside the shadow pass,
 * the cascade's viewport set), round the scene's eye; rings and blocks no
 * shadow on the view can come from are left out. */
void depth3_terrain_draw_shadow(Depth3 *d, SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd, const Depth3Scene *scene,
                                const float *sun_matrix, int cascade);
/* Every terrain into the main pass, each with its own materials in a copy
 * of 'fu'; blocks out of the camera's view are left out. */
void depth3_terrain_draw_lit(Depth3 *d, SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd, const Depth3Scene *scene,
                             const Depth3VertexUniforms *vu, const Depth3FragmentUniforms *fu);
/* Makes the shadow pipeline for terrains if they are in use; false (logged) on failure. */
bool depth3_terrain_shadow_init(Depth3 *d, float slope_bias);
/* Releases what depth3d_terrain_gpu.c made on the pass (safe if nothing). */
void depth3_terrain_shutdown(Depth3 *d);

/* ---- Many lights (depth3d_lights.c) -------------------------------------------- */

/* Makes the light lists (GPU buffers, CPU arrays): false (logged) on failure. */
bool depth3_lights_init(Depth3 *d);
/* Releases them (safe if none). */
void depth3_lights_shutdown(Depth3 *d);
/* A new frame: no lights added yet, the counts zeroed. */
void depth3_lights_begin(Depth3 *d);
/* Culls, picks and assigns this frame's lights (the scene's and the added
 * ones) and writes them into the transfer buffer: before the copy pass. */
void depth3_lights_prepare(Depth3 *d, const Depth3Scene *scene);
/* True when depth3_lights_prepare left lights to copy. */
bool depth3_lights_pending(const Depth3 *d);
/* Copies them to the GPU (inside the frame's copy pass). */
void depth3_lights_upload(Depth3 *d, SDL_GPUCopyPass *copy);
/* The light rows of the fragment uniforms. */
void depth3_lights_uniforms(const Depth3 *d, Depth3FragmentUniforms *u);
/* Binds the two storage buffers kit_depth3d.frag reads (with every lit pipeline). */
void depth3_lights_bind(const Depth3 *d, SDL_GPURenderPass *pass);

/* ---- Water (depth3d_water_gpu.c) ----------------------------------------------- */

/* This frame's waters into the main pass, blended, after everything else. */
void depth3_water_draw_lit(Depth3 *d, SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd, const Depth3Scene *scene,
                           const Depth3VertexUniforms *vu, const Depth3FragmentUniforms *fu);
/* Releases what depth3d_water_gpu.c made on the pass (safe if nothing). */
void depth3_water_shutdown(Depth3 *d);
