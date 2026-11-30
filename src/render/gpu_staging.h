/* =============================================================================
 * render/gpu_staging.h: one transfer buffer kept for many small uploads
 *
 * WHY. Data goes from the CPU to a GPU buffer or texture through a TRANSFER
 * buffer: memory both can see. Making one for every upload and releasing it
 * after is simple, and fine for a picture loaded once; done every frame (a
 * game changing a patch of ground each frame, a mesh rebuilt) it is CHURN:
 * the driver finds, maps and frees memory every frame, and the GPU ledger
 * (render/gpu_ledger.h) shows "created last frame" above 0.
 *
 * WHAT IT DOES. A GpuStaging keeps ONE transfer buffer between uploads. Each
 * upload maps it with SDL's CYCLE flag: if the GPU is still copying out of
 * it (an upload of a frame or two ago), SDL hands over another piece of
 * memory behind the same buffer, and takes the first back when the copy is
 * done; nothing is created by the caller, nothing waits. The buffer grows
 * (to the next power of two, from 64 KB) when an upload is bigger than it,
 * up to GPU_STAGING_KEEP_MAX. An upload bigger than that (a whole field or
 * mesh, at load time) gets a transfer buffer of its own, released as soon
 * as its copy is recorded: memory that big is not worth keeping for a rare
 * upload.
 *
 * OWNERSHIP. The GpuStaging owns its buffer until gpu_staging_release, which
 * must come before the device goes. The device is borrowed. A zeroed
 * GpuStaging (gpu NULL) is valid and uploads nothing.
 *
 * Example (from src/render3d/depth3d_terrain_gpu.c, a rectangle of heights):
 *     SDL_GPUTransferBuffer *tb = NULL;
 *     float *mapped = gpu_staging_begin(&t->staging, total, &tb);
 *     ... write 'total' bytes at 'mapped' ...
 *     gpu_staging_unmap(&t->staging, tb);
 *     ... record SDL_UploadToGPUTexture from tb, submit ...
 *     gpu_staging_end(&t->staging, tb);   // releases it if it was a one-off
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL.h>

enum {
    GPU_STAGING_MIN = 64 * 1024,          /* the smallest kept buffer */
    GPU_STAGING_KEEP_MAX = 1024 * 1024,   /* uploads up to 1 MB go through the kept buffer; bigger ones get their own */
};

typedef struct GpuStaging {
    SDL_GPUDevice         *gpu;      /* borrowed; NULL: uploads nothing */
    SDL_GPUTransferBuffer *buffer;   /* OWNED: the kept transfer buffer (NULL until the first small upload) */
    Uint32                 size;     /* its bytes */
    const char            *tag;      /* the ledger's tag (a string literal) */
} GpuStaging;

/* Ready to upload to 'gpu'; makes nothing yet. */
void gpu_staging_init(GpuStaging *s, SDL_GPUDevice *gpu, const char *tag);

/* Where to write 'bytes' bytes (NULL on failure, logged): the kept buffer,
 * mapped with SDL's cycle flag, or for a big upload a buffer of its own.
 * '*tb' (an OUT parameter) is the transfer buffer the copies read from, at
 * offset 0. */
void *gpu_staging_begin(GpuStaging *s, Uint32 bytes, SDL_GPUTransferBuffer **tb);

/* Unmaps what gpu_staging_begin mapped: before recording the copies. */
void gpu_staging_unmap(GpuStaging *s, SDL_GPUTransferBuffer *tb);

/* After the copies from 'tb' are recorded (and usually submitted): releases
 * it if it was a big upload's own (SDL keeps it until the copy is done);
 * the kept buffer stays. */
void gpu_staging_end(GpuStaging *s, SDL_GPUTransferBuffer *tb);

/* 'bytes' of 'data' into 'dst' at 'offset', on a command buffer of its own,
 * submitted now (it runs before any frame submitted after it). False on
 * failure (logged). */
bool gpu_staging_upload_buffer(GpuStaging *s, SDL_GPUBuffer *dst, Uint32 offset, const void *data, Uint32 bytes);

/* Releases the kept buffer (safe on a zeroed or released GpuStaging). */
void gpu_staging_release(GpuStaging *s);

/* The kept buffer's size for an upload of 'bytes' to a buffer now 'have'
 * bytes: 'have' if it fits, else the next power of two from GPU_STAGING_MIN;
 * 0 if 'bytes' is more than GPU_STAGING_KEEP_MAX (a buffer of its own).
 * Pure: the tests check it. */
Uint32 gpu_staging_size_for(Uint32 have, Uint32 bytes);
