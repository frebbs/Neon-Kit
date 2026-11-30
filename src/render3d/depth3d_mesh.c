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
 * CULLING (render3d/depth3d_cull.h). Each entry keeps the sphere round its
 * copy (worked out as it is added). Once sorted, depth3_end asks for each
 * entry in which passes it may be drawn (the main pass, each shadow map),
 * and the instance buffer gets each pass's entries one after another: the
 * main pass's from 0, then the first shadow map's, then the second's
 * (d->cull.pass_first). A pass's draw walks the sorted list, counts its
 * own entries, and draws each mesh's run of them in one instanced draw.
 * ============================================================================= */
#include "render3d/depth3d_mesh.h"
#include "render/gpu_ledger.h"   /* gpu_create_... / gpu_release_...: every GPU object counted */
#include "render3d/depth3d_internal.h"
#include "core/sort.h"   /* sort_array: the instances sorted every frame without allocating */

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
    Uint32            passes;     /* the passes it is drawn in (bit 0 main, 1 + c shadow map c): set in depth3_mesh_upload */
    float             sphere[4];  /* x, y, z: the centre of the sphere round it, w: its radius (world) */
    Depth3Reach       reach;      /* how far it is drawn (zeros: no limit) */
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
        if (d->mesh_pipeline != NULL) gpu_release_pipeline(d->gpu, d->mesh_pipeline);
        if (d->instance_buffer != NULL) gpu_release_buffer(d->gpu, d->instance_buffer);
        if (d->instance_transfer != NULL) gpu_release_transfer(d->gpu, d->instance_transfer);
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
    /* Room for every instance in every pass: each pass's are copied apart (culling). */
    const Uint32 bytes = DEPTH3_MAX_INSTANCES * INSTANCE_BYTES * DEPTH3_CULL_PASSES;
    const SDL_GPUBufferCreateInfo vb = { .usage = SDL_GPU_BUFFERUSAGE_VERTEX, .size = bytes };
    const SDL_GPUTransferBufferCreateInfo tb = { .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = bytes };
    d->instance_buffer = gpu_create_buffer(d->gpu, &vb, "depth3.instances");   /* render/gpu_ledger.h: counted */
    d->instance_transfer = gpu_create_transfer(d->gpu, &tb, "depth3.instances");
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

/* The sphere round the mesh's vertices: centred in their box, as wide as the farthest. */
static void mesh_sphere(Depth3Mesh *m)
{
    Vec3 lo = vec3(m->vertices[0].x, m->vertices[0].y, m->vertices[0].z), hi = lo;
    for (Uint32 i = 1; i < m->count; i++) {
        const Depth3Vertex *v = &m->vertices[i];
        lo = vec3(SDL_min(lo.x, v->x), SDL_min(lo.y, v->y), SDL_min(lo.z, v->z));
        hi = vec3(SDL_max(hi.x, v->x), SDL_max(hi.y, v->y), SDL_max(hi.z, v->z));
    }
    m->centre = vec3_scale(vec3_add(lo, hi), 0.5f);
    float far2 = 0.0f;
    for (Uint32 i = 0; i < m->count; i++) {
        const Vec3 to = vec3_sub(vec3(m->vertices[i].x, m->vertices[i].y, m->vertices[i].z), m->centre);
        far2 = SDL_max(far2, vec3_dot(to, to));
    }
    m->radius = SDL_sqrtf(far2) * 1.0001f + 1e-6f;   /* a hair wider: rounding never cuts a vertex */
}

float depth3_instance_bounds(const Depth3Mesh *m, const Depth3Instance *in, Vec3 *centre)
{
    return depth3_sphere_placed(m->centre, m->radius, in->pos, in->x, in->y, in->z, centre);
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
    mesh_sphere(m);
    if (d->collecting || d->gpu == NULL) return true;   /* headless: the CPU copy is the mesh */
    if (!enable_meshes(d)) {
        depth3_mesh_release(m);
        return false;
    }
    const SDL_GPUBufferCreateInfo info = { .usage = SDL_GPU_BUFFERUSAGE_VERTEX, .size = (Uint32)bytes };
    m->gpu = d->gpu;
    m->buffer = gpu_create_buffer(d->gpu, &info, "depth3.mesh");
    if (m->buffer == NULL || !depth3_upload_buffer(d, m->buffer, 0, vertices, (Uint32)bytes)) {
        SDL_Log("depth3: a mesh of %u vertices could not go to the GPU: %s", (unsigned)count, SDL_GetError());
        depth3_mesh_release(m);
        return false;
    }
    return true;
}

void depth3_mesh_release(Depth3Mesh *m)
{
    if (m->buffer != NULL && m->gpu != NULL) gpu_release_buffer(m->gpu, m->buffer);   /* freed when the GPU is done with it */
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

static void draw_instance(Depth3 *d, const Depth3Mesh *m, const Depth3Instance *in, const Depth3Reach *reach,
                          const Depth3InstanceLook *look);

void depth3_mesh_draw(Depth3 *d, const Depth3Mesh *m, const Depth3Instance *in)
{
    draw_instance(d, m, in, NULL, NULL);
}

void depth3_mesh_draw_reach(Depth3 *d, const Depth3Mesh *m, const Depth3Instance *in, const Depth3Reach *reach)
{
    draw_instance(d, m, in, reach, NULL);
}

void depth3_mesh_draw_look(Depth3 *d, const Depth3Mesh *m, const Depth3Instance *in, const Depth3InstanceLook *look)
{
    draw_instance(d, m, in, NULL, look);
}

/* One copy into the frame's list: 'reach' (culling, may be NULL) and 'look'
 * (glow colour and see-through, may be NULL) are both copied. */
static void draw_instance(Depth3 *d, const Depth3Mesh *m, const Depth3Instance *in, const Depth3Reach *reach,
                          const Depth3InstanceLook *look)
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
    Vec3 centre;
    item->sphere[3] = depth3_instance_bounds(m, in, &centre);
    item->sphere[0] = centre.x; item->sphere[1] = centre.y; item->sphere[2] = centre.z;
    item->reach = reach != NULL ? *reach : (Depth3Reach){ 0.0f, 0.0f };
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

/* The sort's order: by mesh, casting first, then as they were added. */
static int compare_items(const void *pa, const void *pb)
{
    const Depth3InstanceItem *a = pa, *b = pb;
    const uintptr_t ma = (uintptr_t)a->mesh, mb = (uintptr_t)b->mesh;
    if (ma != mb) return ma < mb ? -1 : 1;
    if (a->casts != b->casts) return a->casts > b->casts ? -1 : 1;
    return a->order < b->order ? -1 : (a->order > b->order ? 1 : 0);
}

/* Which passes each entry is drawn in (item->passes), and the counts. */
static void cull_items(Depth3 *d)
{
    Depth3Cull *c = &d->cull;
    const bool skip = (c->skip & RENDERER_SKIP_MESHES) != 0;
    for (Uint32 i = 0; i < d->instance_count; i++) {
        Depth3InstanceItem *it = &d->instances[i];
        const Vec3 centre = vec3(it->sphere[0], it->sphere[1], it->sphere[2]);
        it->passes = 0u;
        if (!skip && depth3_cull_reach(c, centre, it->sphere[3], it->reach.max_distance, it->reach.min_pixels)) {
            it->passes = depth3_cull_sphere(c, centre, it->sphere[3], it->casts != 0);
        }
    }
}

void depth3_mesh_upload(Depth3 *d, SDL_GPUCopyPass *copy)
{
    if (d->instance_count == 0) return;
    sort_array(d->instances, d->instance_count, sizeof *d->instances, compare_items);   /* core/sort.h: SDL_qsort would allocate */
    cull_items(d);
    /* cycle = true: last frame's instances may still be read by the GPU. */
    float *dst = SDL_MapGPUTransferBuffer(d->gpu, d->instance_transfer, true);
    if (dst == NULL) {
        SDL_Log("depth3: the instances could not be mapped: %s", SDL_GetError());
        d->instance_count = 0;   /* none drawn this frame */
        return;
    }
    /* Each pass's entries, one pass after another. */
    Uint32 written = 0, per_pass[DEPTH3_CULL_PASSES] = { 0 };
    for (int p = 0; p < DEPTH3_CULL_PASSES; p++) {
        d->cull.pass_first[p] = written;
        for (Uint32 i = 0; i < d->instance_count; i++) {
            if ((d->instances[i].passes & (1u << p)) == 0) continue;
            SDL_memcpy(dst + (size_t)written * INSTANCE_FLOATS, d->instances[i].gpu, INSTANCE_BYTES);
            written++;
        }
        per_pass[p] = written - d->cull.pass_first[p];
    }
    SDL_UnmapGPUTransferBuffer(d->gpu, d->instance_transfer);
    d->cull.counts.instances = d->instance_count;
    d->cull.counts.instances_main = per_pass[0];
    for (int p = 1; p < DEPTH3_CULL_PASSES; p++) d->cull.counts.instances_shadow += per_pass[p];
    if (written == 0) return;
    const SDL_GPUTransferBufferLocation src = { .transfer_buffer = d->instance_transfer, .offset = 0 };
    const SDL_GPUBufferRegion region = { .buffer = d->instance_buffer, .offset = 0, .size = written * INSTANCE_BYTES };
    SDL_UploadToGPUBuffer(copy, &src, &region, true);
}

/* One instanced draw per mesh, of its entries drawn in pass 'p' (they lie
 * side by side in the buffer, from d->cull.pass_first[p], in the list's order). */
static void draw_runs(const Depth3 *d, SDL_GPURenderPass *pass, int p)
{
    const Uint32 bit = 1u << p;
    Uint32 at = d->cull.pass_first[p];   /* the buffer entry of the next one drawn */
    Uint32 i = 0;
    while (i < d->instance_count) {
        const Depth3Mesh *mesh = d->instances[i].mesh;
        Uint32 n = 0;
        for (; i < d->instance_count && d->instances[i].mesh == mesh; i++) {
            if ((d->instances[i].passes & bit) != 0) n++;
        }
        if (n == 0) continue;
        const SDL_GPUBufferBinding bindings[2] = {
            { .buffer = mesh->buffer, .offset = 0 },
            { .buffer = d->instance_buffer, .offset = at * INSTANCE_BYTES },   /* the run's first instance */
        };
        SDL_BindGPUVertexBuffers(pass, 0, bindings, 2);
        SDL_DrawGPUPrimitives(pass, mesh->count, n, 0, 0);
        at += n;
    }
}

void depth3_mesh_draw_shadow(Depth3 *d, SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd, const float *sun_matrix,
                             int cascade)
{
    if (d->instance_count == 0 || d->mesh_shadow_pipeline == NULL) return;
    SDL_BindGPUGraphicsPipeline(pass, d->mesh_shadow_pipeline);
    SDL_PushGPUVertexUniformData(cmd, 0, sun_matrix, 16 * sizeof(float));
    draw_runs(d, pass, 1 + cascade);
}

void depth3_mesh_draw_lit(Depth3 *d, SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd,
                          const Depth3VertexUniforms *vu, const Depth3FragmentUniforms *fu)
{
    if (d->instance_count == 0 || d->mesh_pipeline == NULL) return;
    SDL_BindGPUGraphicsPipeline(pass, d->mesh_pipeline);
    depth3_bind_lit(d, pass, cmd, vu, fu);
    draw_runs(d, pass, 0);
}
