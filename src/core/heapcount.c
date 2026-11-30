/* =============================================================================
 * core/heapcount.c: counts the program's heap allocations (see heapcount.h)
 * ============================================================================= */
#include "core/heapcount.h"

#include <stdatomic.h>   /* C11 atomics: counters several threads add to */
#include <stdio.h>       /* fopen, fscanf: the /proc and /sys files */
#ifdef __linux__
#include <unistd.h>      /* sysconf: the size of a memory page */
#endif

/* SDL's own memory functions, kept to be called by ours. */
static SDL_malloc_func  real_malloc;
static SDL_calloc_func  real_calloc;
static SDL_realloc_func real_realloc;
static SDL_free_func    real_free;
static bool             installed;

/* 'atomic_uint_fast64_t': a counter whose additions from two threads at
 * once never lose one. 'relaxed' order: only the count matters, not what
 * other memory the adding thread wrote before. */
static atomic_uint_fast64_t n_allocs, n_reallocs, n_frees;
static uint_fast64_t        frame_start;   /* allocs + reallocs at the last frame_end (main thread only) */
static Uint32               last_frame;

static void *SDLCALL count_malloc(size_t size)
{
    atomic_fetch_add_explicit(&n_allocs, 1, memory_order_relaxed);
    return real_malloc(size);
}

static void *SDLCALL count_calloc(size_t count, size_t size)
{
    atomic_fetch_add_explicit(&n_allocs, 1, memory_order_relaxed);
    return real_calloc(count, size);
}

static void *SDLCALL count_realloc(void *block, size_t size)
{
    atomic_fetch_add_explicit(block == NULL ? &n_allocs : &n_reallocs, 1, memory_order_relaxed);
    return real_realloc(block, size);
}

static void SDLCALL count_free(void *block)
{
    if (block != NULL) atomic_fetch_add_explicit(&n_frees, 1, memory_order_relaxed);
    real_free(block);
}

void heapcount_install(void)
{
    if (installed) return;
    SDL_GetOriginalMemoryFunctions(&real_malloc, &real_calloc, &real_realloc, &real_free);
    installed = SDL_SetMemoryFunctions(count_malloc, count_calloc, count_realloc, count_free);
}

bool heapcount_installed(void)
{
    return installed;
}

Uint64 heapcount_allocs(void)
{
    return (Uint64)atomic_load_explicit(&n_allocs, memory_order_relaxed);
}

Uint64 heapcount_reallocs(void)
{
    return (Uint64)atomic_load_explicit(&n_reallocs, memory_order_relaxed);
}

Uint64 heapcount_frees(void)
{
    return (Uint64)atomic_load_explicit(&n_frees, memory_order_relaxed);
}

Sint64 heapcount_live(void)
{
    return (Sint64)heapcount_allocs() - (Sint64)heapcount_frees();
}

void heapcount_frame_end(void)
{
    const uint_fast64_t now = (uint_fast64_t)(heapcount_allocs() + heapcount_reallocs());
    last_frame = (Uint32)SDL_min(now - frame_start, (uint_fast64_t)SDL_MAX_UINT32);
    frame_start = now;
}

Uint32 heapcount_last_frame(void)
{
    return last_frame;
}

Uint64 heapcount_rss_bytes(void)
{
#ifdef __linux__
    /* statm: sizes in pages; the second number is the resident set. */
    FILE *f = fopen("/proc/self/statm", "r");
    if (f == NULL) return 0;
    unsigned long long size = 0, resident = 0;
    const int got = fscanf(f, "%llu %llu", &size, &resident);
    (void)fclose(f);
    const long page = sysconf(_SC_PAGESIZE);
    return got == 2 && page > 0 ? (Uint64)resident * (Uint64)page : 0;
#else
    return 0;
#endif
}

Uint64 heapcount_vram_used_bytes(void)
{
    Uint64 best = 0;
#ifdef __linux__
    for (int card = 0; card < 8; card++) {
        char path[96];
        SDL_snprintf(path, sizeof path, "/sys/class/drm/card%d/device/mem_info_vram_used", card);
        FILE *f = fopen(path, "r");
        if (f == NULL) continue;
        unsigned long long used = 0;
        if (fscanf(f, "%llu", &used) == 1) best = SDL_max(best, (Uint64)used);
        (void)fclose(f);
    }
#endif
    return best;
}
