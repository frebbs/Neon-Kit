/* =============================================================================
 * render3d/depth3d_water_gpu.c: the water's GPU side (see depth3d_water.h)
 *
 * What the pass keeps for water (struct Depth3WaterPass, made once by
 * depth3_water_init): one pipeline (kit_depth3d_water.vert and .frag,
 * BLENDED over what is already drawn, so the ground shows through
 * shallows), the ring grid's index lists (the ground's: depth3_terrain_
 * make_indices), a nearest sampler for the shore's height field, and this
 * frame's queued waters (copies). There is no vertex buffer: the vertex
 * shader makes each vertex from its number.
 *
 * Each frame depth3_water_draw only copies the water and its time into the
 * queue; depth3_end, at the end of its main pass (after everything opaque),
 * works out each water's numbers once (its waves' phases in double, the
 * scene's light and air, the live ripples' ages), and draws each ring with
 * its index list: one draw a ring, a few numbers pushed before each.
 * Nothing goes into the shadow pass: the water casts no shadow.
 * ============================================================================= */
#include "render3d/depth3d_water.h"
#include "render3d/depth3d_water_internal.h"
#include "render3d/depth3d_terrain_internal.h"   /* the ring grid's index lists, the morph's numbers */
#include "render3d/depth3d_internal.h"           /* the vertex uniforms, the pass's hooks */

#include "render/postfx.h"   /* POSTFX_HDR_FORMAT */
#include "render/shader.h"

/* The water block of kit_water3d.glsl, member for member (std140: all vec4). */
typedef struct WaterUniforms {
    float eye[4];
    float origin[4];
    float counts[4];
    float wave_a[DEPTH3_WATER_MAX_WAVES][4];
    float wave_b[DEPTH3_WATER_MAX_WAVES][4];
    float deep[4];
    float shallow[4];
    float foam[4];
    float shore[4];
    float fog[4];
    float sun_dir[4];
    float sun_color[4];
    float ambient[4];
    float sky_up[4];
    float zenith[4];
    float air[4];
    float ripples[DEPTH3_WATER_MAX_RIPPLES][4];
    float light_pos[DEPTH3_MAX_LIGHTS][4];
    float light_color[DEPTH3_MAX_LIGHTS][4];
} WaterUniforms;

/* The ring block of kit_depth3d_water.vert. */
typedef struct WaterRingUniforms {
    float ring[4];    /* corner x, z (lattice), metres a cell, cells a side */
    float morph[4];   /* start (cells), width (cells), morphs (0/1), unused */
} WaterRingUniforms;

/* One water queued this frame: a copy, and its time. */
typedef struct Depth3WaterItem {
    Depth3Water water;
    double      time;
} Depth3WaterItem;

/* The pass's water objects. Private: depth3d.h only names the struct. */
struct Depth3WaterPass {
    SDL_GPUGraphicsPipeline *pipeline;   /* OWNED */
    SDL_GPUBuffer           *indices;    /* OWNED: the ring grid's ten index lists */
    SDL_GPUSampler          *nearest;    /* OWNED: the shore's heights, texel by texel */
    Depth3WaterItem          items[DEPTH3_MAX_WATERS];
};

static void set4(float *out, float a, float b, float c, float e)
{
    out[0] = a; out[1] = b; out[2] = c; out[3] = e;
}

/* ---- Set-up --------------------------------------------------------------------------- */

/* The water's pipeline: the lit pass's targets and depth test, blended
 * (the colour over what is there by its alpha), no vertex input. */
static SDL_GPUGraphicsPipeline *make_pipeline(Depth3 *d)
{
    /* Vertex: 0 samplers, 3 uniform blocks (the camera's, the water's, the ring's).
     * Fragment: 2 samplers (the shadow map, the shore), 1 block (the water's). */
    SDL_GPUShader *vs = shader_load(d->gpu, "kit_depth3d_water.vert.spv", SDL_GPU_SHADERSTAGE_VERTEX, 0, 3);
    SDL_GPUShader *fs = shader_load(d->gpu, "kit_depth3d_water.frag.spv", SDL_GPU_SHADERSTAGE_FRAGMENT, 2, 1);
    SDL_GPUGraphicsPipeline *pipeline = NULL;
    if (vs != NULL && fs != NULL) {
        const SDL_GPUColorTargetDescription target = {
            .format = POSTFX_HDR_FORMAT,
            .blend_state = {
                .enable_blend = true,
                .src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
                .dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                .color_blend_op = SDL_GPU_BLENDOP_ADD,
                .src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE,
                .dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                .alpha_blend_op = SDL_GPU_BLENDOP_ADD,
            },
        };
        const SDL_GPUGraphicsPipelineCreateInfo info = {
            .vertex_shader = vs,
            .fragment_shader = fs,
            .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
            .rasterizer_state = { .fill_mode = SDL_GPU_FILLMODE_FILL, .cull_mode = SDL_GPU_CULLMODE_NONE },
            .multisample_state = { .sample_count = d->samples },
            .depth_stencil_state = {
                .compare_op = SDL_GPU_COMPAREOP_GREATER,   /* reversed depth, as the rest of the pass */
                .enable_depth_test = true,
                .enable_depth_write = true,
            },
            .target_info = {
                .color_target_descriptions = &target, .num_color_targets = 1,
                .depth_stencil_format = d->depth_format, .has_depth_stencil_target = true,
            },
        };
        pipeline = SDL_CreateGPUGraphicsPipeline(d->gpu, &info);
        if (pipeline == NULL) SDL_Log("depth3: the water's pipeline failed: %s", SDL_GetError());
    }
    if (vs != NULL) SDL_ReleaseGPUShader(d->gpu, vs);
    if (fs != NULL) SDL_ReleaseGPUShader(d->gpu, fs);
    return pipeline;
}

void depth3_water_shutdown(Depth3 *d)
{
    struct Depth3WaterPass *p = d->water;
    if (p != NULL && d->gpu != NULL) {
        if (p->pipeline != NULL) SDL_ReleaseGPUGraphicsPipeline(d->gpu, p->pipeline);
        if (p->indices != NULL) SDL_ReleaseGPUBuffer(d->gpu, p->indices);
        if (p->nearest != NULL) SDL_ReleaseGPUSampler(d->gpu, p->nearest);
    }
    SDL_free(p);
    d->water = NULL;
    d->water_count = 0;
}

bool depth3_water_init(Depth3 *d)
{
    if (d->collecting) return true;   /* headless: draws are only counted */
    if (d->water != NULL) return true;
    if (d->gpu == NULL) return false;
    d->water = SDL_calloc(1, sizeof *d->water);   /* once: freed by depth3_water_shutdown */
    if (d->water == NULL) return false;
    const SDL_GPUSamplerCreateInfo nearest = {
        .min_filter = SDL_GPU_FILTER_NEAREST, .mag_filter = SDL_GPU_FILTER_NEAREST, .mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST,
        .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_REPEAT, .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_REPEAT,
        .address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_REPEAT,
    };
    d->water->pipeline = make_pipeline(d);
    d->water->indices = depth3_terrain_make_indices(d->gpu);
    d->water->nearest = SDL_CreateGPUSampler(d->gpu, &nearest);
    if (d->water->pipeline == NULL || d->water->indices == NULL || d->water->nearest == NULL) {
        SDL_Log("depth3: the water's GPU side failed: %s", SDL_GetError());
        depth3_water_shutdown(d);
        return false;
    }
    return true;
}

/* ---- Each frame ----------------------------------------------------------------------- */

void depth3_water_draw(Depth3 *d, const Depth3Water *w, double time)
{
    if (!d->in_frame || d->water_count >= DEPTH3_MAX_WATERS || (!d->collecting && d->water == NULL)) {
        d->instances_dropped++;
        return;
    }
    if (!d->collecting) d->water->items[d->water_count] = (Depth3WaterItem){ *w, time };   /* a copy: about 1 KB */
    d->water_count++;
}

/* The scene's light and air, as kit_depth3d.frag is given them. */
static void fill_scene(WaterUniforms *u, const Depth3Scene *s)
{
    const Vec3 sun = vec3_normalise(s->sun_dir, vec3(0.0f, 1.0f, 0.0f));
    const bool shadows = s->shadow_map_size > 0;
    const int lights = SDL_clamp(s->light_count, 0, DEPTH3_MAX_LIGHTS);
    set4(u->fog, s->fog.r, s->fog.g, s->fog.b, s->fog_density);
    set4(u->sun_dir, sun.x, sun.y, sun.z, (float)s->sky);
    set4(u->sun_color, s->sun.r, s->sun.g, s->sun.b, shadows ? SDL_clamp(s->shadow_strength, 0.0f, 1.0f) : 0.0f);
    set4(u->ambient, s->ambient.r, s->ambient.g, s->ambient.b, (float)lights);
    set4(u->sky_up, s->sky_up.r, s->sky_up.g, s->sky_up.b, shadows ? 1.0f / (float)s->shadow_map_size : 0.0f);
    set4(u->zenith, s->sky_zenith.r, s->sky_zenith.g, s->sky_zenith.b, 0.0f);
    set4(u->air, SDL_max(s->fog_falloff, 0.0f), SDL_max(s->sun_scatter, 0.0f), 0.0f, 0.0f);
    for (int i = 0; i < lights; i++) {
        const Depth3Light *l = &s->lights[i];
        set4(u->light_pos[i], l->pos.x, l->pos.y, l->pos.z, SDL_max(l->radius, 0.001f));
        set4(u->light_color[i], l->color.r, l->color.g, l->color.b, 0.0f);
    }
}

/* One water's numbers this frame (about 1.4 KB, on the stack). */
static void fill_water(WaterUniforms *u, const Depth3WaterItem *item, const Depth3Scene *s)
{
    const Depth3Water *w = &item->water;
    SDL_memset(u, 0, sizeof *u);
    const float ox = depth3_water_origin(s->eye.x), oz = depth3_water_origin(s->eye.z);
    Depth3WaterWaveNow now[DEPTH3_WATER_MAX_WAVES];
    const int waves = depth3_water_waves_now(w, item->time, ox, oz, now);
    for (int i = 0; i < waves; i++) {
        set4(u->wave_a[i], now[i].dir_x, now[i].dir_z, now[i].k, now[i].phase);
        set4(u->wave_b[i], now[i].amplitude, now[i].horizontal, now[i].length, 0.0f);
    }
    int ripples = 0;   /* only the live ones, packed */
    for (int i = 0; i < DEPTH3_WATER_MAX_RIPPLES; i++) {
        const Depth3WaterRipple *r = &w->ripples[i];
        const double age = item->time - r->start;
        if (r->strength > 0.0f && age >= 0.0 && age < (double)DEPTH3_WATER_RIPPLE_LIFE) {
            set4(u->ripples[ripples++], r->x, r->z, (float)age, r->strength);
        }
    }
    set4(u->eye, s->eye.x, s->eye.y, s->eye.z, w->level);
    set4(u->origin, ox, oz, w->curve_radius > 0.0f ? 0.5f / w->curve_radius : 0.0f, SDL_max(w->cell, 1e-3f));
    set4(u->counts, (float)waves, (float)ripples, SDL_clamp(w->storm, 0.0f, 1.0f), (float)SDL_fmod(item->time, 3600.0));
    set4(u->deep, w->deep.r, w->deep.g, w->deep.b, SDL_max(w->clarity, 0.01f));
    set4(u->shallow, w->shallow.r, w->shallow.g, w->shallow.b, SDL_max(w->shore_foam, 0.0f));
    set4(u->foam, w->foam.r, w->foam.g, w->foam.b, SDL_clamp(w->gloss, 1.0f, 4000.0f));
    const Depth3Terrain *t = w->shore;
    const bool shore = t != NULL && t->heights != NULL;
    set4(u->shore, shore ? 1.0f : 0.0f, shore ? (float)t->texels : 1.0f, shore ? t->metres_per_texel : 1.0f, 0.0f);
    fill_scene(u, s);
}

void depth3_water_draw_lit(Depth3 *d, SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd, const Depth3Scene *scene,
                           const Depth3VertexUniforms *vu)
{
    const struct Depth3WaterPass *p = d->water;
    if (d->water_count == 0 || p == NULL) return;
    SDL_BindGPUGraphicsPipeline(pass, p->pipeline);
    const SDL_GPUBufferBinding indices = { .buffer = p->indices, .offset = 0 };
    SDL_BindGPUIndexBuffer(pass, &indices, SDL_GPU_INDEXELEMENTSIZE_16BIT);
    SDL_PushGPUVertexUniformData(cmd, 0, vu, sizeof *vu);
    for (int i = 0; i < d->water_count; i++) {
        const Depth3WaterItem *item = &p->items[i];
        WaterUniforms u;
        fill_water(&u, item, scene);
        /* With no shore the shadow map stands in (never read: shore.x is 0). */
        const Depth3Terrain *t = item->water.shore;
        const bool shore = t != NULL && t->heights != NULL;
        const SDL_GPUTextureSamplerBinding samplers[2] = {
            { .texture = d->shadow_map, .sampler = d->shadow_sampler },
            { .texture = shore ? t->heights : d->shadow_map, .sampler = p->nearest },
        };
        SDL_BindGPUFragmentSamplers(pass, 0, samplers, 2);
        SDL_PushGPUVertexUniformData(cmd, 1, &u, sizeof u);
        SDL_PushGPUFragmentUniformData(cmd, 0, &u, sizeof u);
        Depth3TerrainRing rings[DEPTH3_TERRAIN_MAX_RINGS];
        const int n = depth3_water_rings(&item->water, scene->eye, rings);
        for (int k = 0; k < n; k++) {
            WaterRingUniforms ru;
            set4(ru.ring, (float)rings[k].corner_x, (float)rings[k].corner_z, rings[k].spacing, (float)DEPTH3_TERRAIN_GRID);
            set4(ru.morph, (float)DEPTH3_TERRAIN_MORPH_START, (float)DEPTH3_TERRAIN_MORPH_CELLS, rings[k].morphs ? 1.0f : 0.0f, 0.0f);
            SDL_PushGPUVertexUniformData(cmd, 2, &ru, sizeof ru);
            SDL_DrawGPUIndexedPrimitives(pass, depth3_terrain_index_count(rings[k].hole), 1,
                                         depth3_terrain_first_index(rings[k].hole), 0, 0);
        }
    }
}
