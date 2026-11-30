/* =============================================================================
 * render3d/depth3d_mesh.c: retained meshes and their instances (see
 * depth3d_mesh.h)
 *
 * A mesh's vertices go to a GPU buffer once. Each frame depth3_mesh_draw
 * appends an entry to the pass's instance list (a fixed array: a pointer to
 * the mesh, the order it came in, whether it casts, and its 16 floats for
 * the GPU). depth3_end then sorts the list BY MESH, so every mesh's copies
 * lie side by side, copies the floats to the instance buffer, and draws
 * each run of one mesh in one instanced draw: the instance buffer is bound
 * at the run's first entry (its byte offset), and the GPU steps through it
 * once per instance (SDL_GPU_VERTEXINPUTRATE_INSTANCE) while it steps
 * through the mesh's vertices once per vertex.
 *
 * Casting copies sort before non-casting ones of the same mesh, so the
 * shadow pass draws only the casting runs and the main pass draws each
 * mesh's casting and non-casting runs one after the other.
 * ============================================================================= */
#include "render3d/depth3d_mesh.h"
#include "render3d/depth3d_internal.h"

#include <stddef.h>   /* offsetof */
#include <stdint.h>   /* uintptr_t: to order meshes by their address */

/* The GPU's view of one instance: five vec4s (kit_depth3d_mesh.vert's inst_ inputs). */
enum { INSTANCE_FLOATS = 20, INSTANCE_ROWS = INSTANCE_FLOATS / 4 };
static const Uint32 INSTANCE_BYTES = INSTANCE_FLOATS * sizeof(float);

/* One entry of the frame's list. Private: depth3d.h only names the struct. */
struct Depth3InstanceItem {
    const Depth3Mesh *mesh;       /* BORROWED until depth3_end */
    Uint32            order;      /* the order it was added: sorting keeps it, so frames are repeatable */
    Uint32            casts;      /* 1: added before depth3_end_casters */
    float             gpu[INSTANCE_FLOATS];
};
typedef struct Depth3InstanceItem Depth3InstanceItem;

/* ---- The transform (the shader's arithmetic, on the CPU) --------------------- */

Depth3Instance depth3_instance(Vec3 pos, float yaw, float scale)
{
    const float s = SDL_sinf(yaw), c = SDL_cosf(yaw);
    /* The same right and ahead as frame3_yaw and depth3_camera_axes. */
    return (Depth3Instance){
        .pos = pos,
        .x = vec3(c * scale, 0.0f, -s * scale),
        .y = vec3(0.0f, scale, 0.0f),
        .z = vec3(s * scale, 0.0f, c * scale),
        .tint = { 1.0f, 1.0f, 1.0f, 1.0f },
        .glow = 1.0f,
    };
}

/* A face's own see-through joined with an instance's: what is left of each
 * is multiplied (two half see-through layers leave a quarter). A veil's
 * stays a veil (DEPTH3_VEIL + its value). None from the instance: as it was. */
static float joined_see_through(float own, float extra)
{
    extra = SDL_clamp(extra, 0.0f, 1.0f);
    if (extra <= 0.0f) return own;
    const bool veil = own >= DEPTH3_VEIL;
    const float base = veil ? own - DEPTH3_VEIL : own;
    const float joined = 1.0f - (1.0f - base) * (1.0f - extra);
    return veil ? DEPTH3_VEIL + joined : joined;
}

Depth3Vertex depth3_instance_vertex(const Depth3Instance *in, const Depth3Vertex *v)
{
    return depth3_instance_vertex_look(in, NULL, v);
}

Depth3Vertex depth3_instance_vertex_look(const Depth3Instance *in, const Depth3InstanceLook *look, const Depth3Vertex *v)
{
    Depth3Vertex out = *v;   /* pattern and see-through as they were */
    const Vec3 p = vec3_add(in->pos, vec3_add(vec3_add(vec3_scale(in->x, v->x), vec3_scale(in->y, v->y)),
                                              vec3_scale(in->z, v->z)));
    /* The inverse transpose of [x y z] is its cofactor matrix over its
     * determinant: columns y x z, z x x, x x y. Only the determinant's sign
     * is kept (the length goes when the normal is made length 1). */
    const Vec3 c0 = vec3_cross(in->y, in->z), c1 = vec3_cross(in->z, in->x), c2 = vec3_cross(in->x, in->y);
    const float sign = vec3_dot(in->x, c0) < 0.0f ? -1.0f : 1.0f;
    const Vec3 n = vec3_scale(vec3_add(vec3_add(vec3_scale(c0, v->nx), vec3_scale(c1, v->ny)), vec3_scale(c2, v->nz)), sign);
    const Vec3 unit = vec3_normalise(n, vec3(v->nx, v->ny, v->nz));
    out.x = p.x; out.y = p.y; out.z = p.z;
    out.nx = unit.x; out.ny = unit.y; out.nz = unit.z;
    out.r = v->r * in->tint.r;
    out.g = v->g * in->tint.g;
    out.b = v->b * in->tint.b;
    out.emissive = v->emissive * in->glow;
    if (look != NULL) out.see_through = joined_see_through(v->see_through, look->see_through);
    return out;
}

/* ---- Set-up --------------------------------------------------------------------- */

/* The vertex inputs both mesh pipelines read: slot 0 the mesh, slot 1 the
 * instances. 'full': all four of a Depth3Vertex's inputs (the main pass);
 * otherwise its position and material only (the shadow pass). */
static SDL_GPUGraphicsPipeline *make_mesh_pipeline(Depth3 *d, bool full, float slope_bias)
{
    const SDL_GPUVertexBufferDescription buffers[2] = {
        { .slot = 0, .pitch = sizeof(Depth3Vertex), .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX },
        { .slot = 1, .pitch = INSTANCE_BYTES, .input_rate = SDL_GPU_VERTEXINPUTRATE_INSTANCE },
    };
    const SDL_GPUVertexElementFormat f3 = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, f4 = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
    SDL_GPUVertexAttribute a[4 + INSTANCE_ROWS];
    Uint32 n = 0;
    const Uint32 own[4] = { offsetof(Depth3Vertex, x), offsetof(Depth3Vertex, nx), offsetof(Depth3Vertex, r),
                            offsetof(Depth3Vertex, emissive) };
    for (Uint32 i = 0; i < 4; i++) {
        if (!full && (i == 1 || i == 2)) continue;   /* the shadow pass reads no normal and no colour */
        a[n] = (SDL_GPUVertexAttribute){ .location = n, .buffer_slot = 0, .format = f3, .offset = own[i] };
        n++;
    }
    for (Uint32 row = 0; row < INSTANCE_ROWS; row++) {   /* the instance: five vec4s, 16 bytes apart */
        a[n] = (SDL_GPUVertexAttribute){ .location = n, .buffer_slot = 1, .format = f4, .offset = row * 4 * (Uint32)sizeof(float) };
        n++;
    }
    const SDL_GPUVertexInputState input = {
        .vertex_buffer_descriptions = buffers, .num_vertex_buffers = 2, .vertex_attributes = a, .num_vertex_attributes = n,
    };
    if (full) return depth3_make_lit_pipeline(d, "kit_depth3d_mesh.vert.spv", 0, 1, &input);
    return depth3_make_shadow_pipeline(d, "kit_shadow3d_mesh.vert.spv", 0, 1, &input, slope_bias);
}

void depth3_mesh_shutdown(Depth3 *d)
{
    if (d->gpu != NULL) {
        if (d->mesh_pipeline != NULL) SDL_ReleaseGPUGraphicsPipeline(d->gpu, d->mesh_pipeline);
        if (d->instance_buffer != NULL) SDL_ReleaseGPUBuffer(d->gpu, d->instance_buffer);
        if (d->instance_transfer != NULL) SDL_ReleaseGPUTransferBuffer(d->gpu, d->instance_transfer);
    }
    SDL_free(d->instances);   /* SDL_free(NULL) is safe */
    d->mesh_pipeline = NULL;
    d->instance_buffer = NULL;
    d->instance_transfer = NULL;
    d->instances = NULL;
    d->instance_count = 0;
}

/* The pass's mesh objects, made on the first mesh. */
static bool enable_meshes(Depth3 *d)
{
    if (d->mesh_pipeline != NULL) return true;
    const Uint32 bytes = DEPTH3_MAX_INSTANCES * INSTANCE_BYTES;
    const SDL_GPUBufferCreateInfo vb = { .usage = SDL_GPU_BUFFERUSAGE_VERTEX, .size = bytes };
    const SDL_GPUTransferBufferCreateInfo tb = { .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = bytes };
    d->instance_buffer = SDL_CreateGPUBuffer(d->gpu, &vb);
    d->instance_transfer = SDL_CreateGPUTransferBuffer(d->gpu, &tb);
    /* sizeof *d->instances: one entry's bytes (the pointer's type says which struct). */
    d->instances = SDL_malloc(DEPTH3_MAX_INSTANCES * sizeof *d->instances);
    d->mesh_pipeline = make_mesh_pipeline(d, true, 0.0f);
    if (d->instance_buffer == NULL || d->instance_transfer == NULL || d->instances == NULL || d->mesh_pipeline == NULL) {
        SDL_Log("depth3: the mesh set-up failed: %s", SDL_GetError());
        depth3_mesh_shutdown(d);
        return false;
    }
    return true;
}

bool depth3_mesh_shadow_init(Depth3 *d, float slope_bias)
{
    if (d->mesh_pipeline == NULL || d->mesh_shadow_pipeline != NULL) return true;   /* no meshes, or made */
    d->mesh_shadow_pipeline = make_mesh_pipeline(d, false, slope_bias);
    return d->mesh_shadow_pipeline != NULL;
}

bool depth3_mesh_init(Depth3Mesh *m, Depth3 *d, const Depth3Vertex *vertices, Uint32 count)
{
    SDL_memset(m, 0, sizeof *m);
    if (d == NULL || vertices == NULL || count < 3 || count % 3 != 0 || count > DEPTH3_MAX_VERTICES) {
        SDL_Log("depth3: a mesh needs whole triangles (3 to %d vertices), not %u", DEPTH3_MAX_VERTICES, (unsigned)count);
        return false;
    }
    const size_t bytes = count * sizeof *vertices;   /* sizeof *vertices: one vertex */
    m->vertices = SDL_malloc(bytes);
    if (m->vertices == NULL) return false;
    SDL_memcpy(m->vertices, vertices, bytes);
    m->count = count;
    if (d->collecting || d->gpu == NULL) return true;   /* headless: the CPU copy is the mesh */
    if (!enable_meshes(d)) {
        depth3_mesh_release(m);
        return false;
    }
    const SDL_GPUBufferCreateInfo info = { .usage = SDL_GPU_BUFFERUSAGE_VERTEX, .size = (Uint32)bytes };
    m->gpu = d->gpu;
    m->buffer = SDL_CreateGPUBuffer(d->gpu, &info);
    if (m->buffer == NULL || !depth3_upload_buffer(d->gpu, m->buffer, 0, vertices, (Uint32)bytes)) {
        SDL_Log("depth3: a mesh of %u vertices could not go to the GPU: %s", (unsigned)count, SDL_GetError());
        depth3_mesh_release(m);
        return false;
    }
    return true;
}

void depth3_mesh_release(Depth3Mesh *m)
{
    if (m->buffer != NULL && m->gpu != NULL) SDL_ReleaseGPUBuffer(m->gpu, m->buffer);   /* freed when the GPU is done with it */
    SDL_free(m->vertices);
    SDL_memset(m, 0, sizeof *m);
}

/* ---- Each frame ------------------------------------------------------------------- */

/* The moved vertices into a collecting pass's array: all or none. */
static void collect_instance(Depth3 *d, const Depth3Mesh *m, const Depth3Instance *in, const Depth3InstanceLook *look)
{
    if (d->vertices == NULL || d->count + m->count > d->capacity) {
        d->dropped += m->count;
        return;
    }
    for (Uint32 i = 0; i < m->count; i++) d->vertices[d->count++] = depth3_instance_vertex_look(in, look, &m->vertices[i]);
}

static void set4(float *out, Vec3 v, float w)
{
    out[0] = v.x; out[1] = v.y; out[2] = v.z; out[3] = w;
}

void depth3_mesh_draw(Depth3 *d, const Depth3Mesh *m, const Depth3Instance *in)
{
    depth3_mesh_draw_look(d, m, in, NULL);
}

void depth3_mesh_draw_look(Depth3 *d, const Depth3Mesh *m, const Depth3Instance *in, const Depth3InstanceLook *look)
{
    if (!d->in_frame || m->count == 0) {
        d->instances_dropped++;
        return;
    }
    if (d->collecting) {
        collect_instance(d, m, in, look);
        return;
    }
    if (m->buffer == NULL || d->instances == NULL || d->instance_count >= DEPTH3_MAX_INSTANCES) {
        d->instances_dropped++;
        return;
    }
    Depth3InstanceItem *item = &d->instances[d->instance_count];
    item->mesh = m;
    item->order = d->instance_count++;
    item->casts = d->cast_end == UINT32_MAX ? 1u : 0u;   /* no depth3_end_casters yet: it casts */
    set4(&item->gpu[0], in->pos, in->glow);
    set4(&item->gpu[4], in->x, in->tint.r);
    set4(&item->gpu[8], in->y, in->tint.g);
    set4(&item->gpu[12], in->z, in->tint.b);
    /* The fifth row: the look's glow colour and see-through (zero: none). */
    if (look != NULL) {
        set4(&item->gpu[16], vec3(look->glow_color.r, look->glow_color.g, look->glow_color.b), look->see_through);
    } else {
        set4(&item->gpu[16], vec3(0.0f, 0.0f, 0.0f), 0.0f);
    }
}

/* SDL_qsort's order: by mesh, casting first, then as they were added. */
static int compare_items(const void *pa, const void *pb)
{
    const Depth3InstanceItem *a = pa, *b = pb;
    const uintptr_t ma = (uintptr_t)a->mesh, mb = (uintptr_t)b->mesh;
    if (ma != mb) return ma < mb ? -1 : 1;
    if (a->casts != b->casts) return a->casts > b->casts ? -1 : 1;
    return a->order < b->order ? -1 : (a->order > b->order ? 1 : 0);
}

void depth3_mesh_upload(Depth3 *d, SDL_GPUCopyPass *copy)
{
    if (d->instance_count == 0) return;
    SDL_qsort(d->instances, d->instance_count, sizeof *d->instances, compare_items);
    /* cycle = true: last frame's instances may still be read by the GPU. */
    float *dst = SDL_MapGPUTransferBuffer(d->gpu, d->instance_transfer, true);
    if (dst == NULL) {
        SDL_Log("depth3: the instances could not be mapped: %s", SDL_GetError());
        d->instance_count = 0;   /* none drawn this frame */
        return;
    }
    for (Uint32 i = 0; i < d->instance_count; i++) {
        SDL_memcpy(dst + (size_t)i * INSTANCE_FLOATS, d->instances[i].gpu, INSTANCE_BYTES);
    }
    SDL_UnmapGPUTransferBuffer(d->gpu, d->instance_transfer);
    const SDL_GPUTransferBufferLocation src = { .transfer_buffer = d->instance_transfer, .offset = 0 };
    const SDL_GPUBufferRegion region = { .buffer = d->instance_buffer, .offset = 0, .size = d->instance_count * INSTANCE_BYTES };
    SDL_UploadToGPUBuffer(copy, &src, &region, true);
}

/* One instanced draw per run of the sorted list: a run is one mesh (and,
 * for the shadow pass, its casting copies only). */
static void draw_runs(const Depth3 *d, SDL_GPURenderPass *pass, bool shadow)
{
    Uint32 i = 0;
    while (i < d->instance_count) {
        const Depth3InstanceItem *first = &d->instances[i];
        Uint32 end = i + 1;
        while (end < d->instance_count && d->instances[end].mesh == first->mesh &&
               (!shadow || d->instances[end].casts == first->casts)) {
            end++;
        }
        if (!shadow || first->casts != 0) {
            const SDL_GPUBufferBinding bindings[2] = {
                { .buffer = first->mesh->buffer, .offset = 0 },
                { .buffer = d->instance_buffer, .offset = i * INSTANCE_BYTES },   /* the run's first instance */
            };
            SDL_BindGPUVertexBuffers(pass, 0, bindings, 2);
            SDL_DrawGPUPrimitives(pass, first->mesh->count, end - i, 0, 0);
        }
        i = end;
    }
}

void depth3_mesh_draw_shadow(Depth3 *d, SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd, const float *sun_matrix)
{
    if (d->instance_count == 0 || d->mesh_shadow_pipeline == NULL) return;
    SDL_BindGPUGraphicsPipeline(pass, d->mesh_shadow_pipeline);
    SDL_PushGPUVertexUniformData(cmd, 0, sun_matrix, 16 * sizeof(float));
    draw_runs(d, pass, true);
}

void depth3_mesh_draw_lit(Depth3 *d, SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd,
                          const Depth3VertexUniforms *vu, const Depth3FragmentUniforms *fu)
{
    if (d->instance_count == 0 || d->mesh_pipeline == NULL) return;
    SDL_BindGPUGraphicsPipeline(pass, d->mesh_pipeline);
    depth3_bind_lit(d, pass, cmd, vu, fu);
    draw_runs(d, pass, false);
}
