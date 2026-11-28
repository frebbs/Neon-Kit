/* =============================================================================
 * game/art.c: loading and handing out the game's images (see art.h)
 * ============================================================================= */

#include "game/art.h"

#include "core/paths.h"

/* Where each image comes from (relative to the executable). NULL = made in
 * code, or not drawn yet. */
static const char *const ART_PATHS[ART_COUNT] = {
    [ART_PRUNER]       = "assets/sprites/pruner.png",
    [ART_COIL_HEAD]    = "assets/sprites/coil_head.png",
    [ART_COIL_SEGMENT] = "assets/sprites/coil_segment.png",
    [ART_CRYSTAL]      = "assets/sprites/crystal.png",
    [ART_CRYSTAL_MONO] = "assets/sprites/crystal_mono.png",
    [ART_WYRM_HEAD]    = "assets/sprites/wyrm_head.png",
    [ART_WYRM_PLATE]   = "assets/sprites/wyrm_plate.png",
    [ART_WYRM_CORE]    = "assets/sprites/wyrm_core.png",
    [ART_MOTH]         = "assets/sprites/moth.png",
    [ART_CRYSTAL_LUMEN] = "assets/sprites/crystal_lumen.png",
    [ART_CRYSTAL_BLOOM] = "assets/sprites/crystal_bloom.png",
    [ART_SOWER]         = "assets/sprites/sower.png",
    [ART_SEED]          = "assets/sprites/seed.png",
    [ART_WISP]          = "assets/sprites/wisp.png",
    [ART_CRYSTAL_BLIGHT] = "assets/sprites/crystal_blight.png",
    [ART_WEAVER]        = "assets/sprites/weaver.png",
    [ART_CRYSTAL_MIRROR] = "assets/sprites/crystal_mirror.png",
    [ART_CRYSTAL_THORN]  = "assets/sprites/crystal_thorn.png",
    [ART_COIL_HEAD_ARMOURED] = "assets/sprites/coil_head_armoured.png",
    [ART_PRUNER_FAST]    = "assets/sprites/pruner_fast.png",
    [ART_PRUNER_HEAVY]   = "assets/sprites/pruner_heavy.png",
    [ART_CAPSULE_RAPID]  = "assets/sprites/capsule_rapid.png",
    [ART_CAPSULE_SPREAD] = "assets/sprites/capsule_spread.png",
    [ART_CAPSULE_LANCE]  = "assets/sprites/capsule_lance.png",
    [ART_SPECIAL_PRUNE]  = "assets/sprites/special_prune.png",
    [ART_SPECIAL_MINE]   = "assets/sprites/special_mine.png",
    [ART_SPECIAL_STASIS] = "assets/sprites/special_stasis.png",
    [ART_SPECIAL_BURST]  = "assets/sprites/special_burst.png",
    [ART_SPECIAL_DRONE]  = "assets/sprites/special_drone.png",
    [ART_DRONE]          = "assets/sprites/drone.png",
    [ART_SEED_MINE]      = "assets/sprites/seed_mine.png",
    [ART_MATRIARCH_CORE]  = "assets/sprites/matriarch_core.png",
    [ART_MATRIARCH_PETAL] = "assets/sprites/matriarch_petal.png",
    [ART_ABYSS_LANTERN]   = "assets/sprites/abyss_lantern.png",
    [ART_ABYSS_LURE]      = "assets/sprites/abyss_lure.png",
    [ART_TANGLEWOOD_CORE] = "assets/sprites/tanglewood_core.png",
    [ART_TANGLEWOOD_VINE] = "assets/sprites/tanglewood_vine.png",
    [ART_BLIGHT_HEART]    = "assets/sprites/blight_heart.png",
    [ART_SKY_RAY]         = "assets/sprites/sky_ray.png",
    [ART_GLASS_LEAF]      = "assets/sprites/glass_leaf.png",
    [ART_CAPSULE_PIERCE]  = "assets/sprites/capsule_pierce.png",
    [ART_SPECIAL_ARC]     = "assets/sprites/special_arc.png",
    [ART_SPECIAL_SHIELD]  = "assets/sprites/special_shield.png",
    [ART_SURGE_OVERDRIVE] = "assets/sprites/surge_overdrive.png",
    [ART_SURGE_CHAIN]     = "assets/sprites/surge_chain.png",
    [ART_SURGE_BEAM]      = "assets/sprites/surge_beam.png",
    [ART_SURGE_GHOST]     = "assets/sprites/surge_ghost.png",
};

/* The soft dot: a 64x64 white disc whose alpha falls off smoothly from the
 * centre (a Gaussian-like curve), premultiplied. Drawn small it's a round
 * mote at any resolution; stretched it's a streak. (From Neon Bulwark M12.) */
static void make_dot(Texture *out, SDL_GPUDevice *gpu)
{
    enum { N = 64 };
    /* SDL_malloc: the pixels live only until they're on the GPU, and
     * texture_pixels_free gives them back. This runs once at start-up,
     * never in the game loop (CLAUDE.md: no malloc in the loop). */
    TexturePixels px = { .pixels = SDL_malloc(N * N * 4), .width = N, .height = N };
    if (px.pixels == NULL) return;
    for (int y = 0; y < N; y++) {
        for (int x = 0; x < N; x++) {
            float dx = ((float)x + 0.5f) / (float)N * 2.0f - 1.0f, dy = ((float)y + 0.5f) / (float)N * 2.0f - 1.0f;
            float d2 = dx * dx + dy * dy;                       /* 0 centre .. 1 edge */
            float a  = d2 >= 1.0f ? 0.0f : SDL_expf(-d2 * 5.0f) * (1.0f - d2);
            Uint8 v  = (Uint8)(a * 255.0f + 0.5f);
            Uint8 *p = &px.pixels[(y * N + x) * 4];
            p[0] = p[1] = p[2] = p[3] = v;                      /* premultiplied white */
        }
    }
    texture_upload(out, gpu, &px);
    texture_pixels_free(&px);
}

/* --- the grove layers' files ------------------------------------------- */

/* The file of streamed image 'id' (1080p, or the 4K one), written into
 * 'out'. A backdrop is opaque, so its 4K file is a JPEG; the trees and
 * tendrils need alpha, so theirs are PNGs:
 *   assets/backgrounds/ember_hollow.png    assets/backgrounds/4k/ember_hollow.jpg
 *   assets/groves/ember_hollow_tree_1.png  assets/groves/4k/ember_hollow_tree_1.png */
static void grove_path(ArtId id, bool hires, char *out, size_t size)
{
    if (id >= ART_VIDEO_FIRST) {   /* a video atlas: one size only (no 4K variants), so 'hires' makes no difference */
        SDL_snprintf(out, size, "assets/video/%s.png", video_name((int)id - ART_VIDEO_FIRST));
        return;
    }
    static const char *const LAYER_NAMES[GROVE_LAYER_COUNT] = {
        [GROVE_FAR] = NULL, [GROVE_TREE_1] = "tree_1", [GROVE_TREE_2] = "tree_2",
        [GROVE_TENDRIL_1] = "tendril_1", [GROVE_TENDRIL_2] = "tendril_2",
    };
    int index = (int)id - ART_GROVE_FIRST;
    const char *file = grove_get(index / GROVE_LAYER_COUNT)->file;
    int layer = index % GROVE_LAYER_COUNT;
    if (layer == GROVE_FAR) {
        SDL_snprintf(out, size, hires ? "assets/backgrounds/4k/%s.jpg" : "assets/backgrounds/%s.png", file);
    } else {
        SDL_snprintf(out, size, hires ? "assets/groves/4k/%s_%s.png" : "assets/groves/%s_%s.png", file, LAYER_NAMES[layer]);
    }
}

bool art_is_streamed(ArtId id)
{
    return id >= ART_GROVE_FIRST && id <= ART_VIDEO_LAST;
}

ArtId art_video(int video)
{
    return (ArtId)(ART_VIDEO_FIRST + SDL_clamp(video, 0, VIDEO_COUNT - 1));
}

/* Reads every clip's grid file (assets/video/<name>.txt) into art->video.
 * A missing or broken file leaves that clip zeroed: it is never drawn. */
static void load_video_info(Art *art)
{
    for (int v = 0; v < VIDEO_COUNT; v++) {
        char rel[96], full[1024];
        SDL_snprintf(rel, sizeof rel, "assets/video/%s.txt", video_name(v));
        if (!asset_path(full, sizeof full, rel)) continue;
        char *text = SDL_LoadFile(full, NULL);   /* OWNED: freed below */
        if (text == NULL) continue;              /* the clip simply isn't there */
        if (!video_info_parse(&art->video[v], text)) SDL_Log("Video %s: bad grid file, clip not used", rel);
        SDL_free(text);
    }
}

ArtId art_grove(int grove, GroveLayer layer)
{
    grove = SDL_clamp(grove, 0, GROVE_COUNT - 1);
    return (ArtId)(ART_GROVE_FIRST + grove * GROVE_LAYER_COUNT + (int)layer);
}

#define ARRIVE_FADE_NS 500000000ull   /* half a second */

float art_fade_in(const Art *art, ArtId id)
{
    if (art == NULL || !art_is_streamed(id)) return 1.0f;
    Uint64 age = SDL_GetTicksNS() - art->loaded_at[id];
    return age >= ARRIVE_FADE_NS ? 1.0f : (float)age / (float)ARRIVE_FADE_NS;
}

/* --- the streaming thread (from Neon Bulwark M12) --------------------------- */

/* Step 1 of art_stream (called with the lock held): the worker finished a
 * decode. Upload it if it's still wanted at the size we want now (asked
 * for 4K but only the 1080p file exists: fine; a 4K image after switching
 * down to 1080p is not: too much memory). */
static void take_finished_decode(Art *art, SDL_GPUDevice *gpu, const bool *wanted, bool hires)
{
    ArtStream *s = &art->stream;
    if (s->done < 0) return;
    int id = s->done;
    bool right_size = (s->done_requested == hires) && (s->done_hires == hires || hires);
    if (!s->done_ok) {
        /* Neither file decodes: stop asking for it (only if it was asked
         * for at the size we want now). */
        if (s->done_requested == hires) art->failed[id] = true;
    } else if (wanted[id] && right_size) {
        /* Upload into a NEW texture first and only then swap it in: if the
         * upload fails the old image stays, and 'failed' stops the worker
         * decoding it again and again. */
        Texture fresh;
        if (texture_upload(&fresh, gpu, &s->done_pixels)) {
            bool had = art->textures[id].gpu_texture != NULL;
            texture_release(&art->textures[id], gpu);   /* the old size, if any (released only now) */
            art->textures[id] = fresh;                 /* a struct copy: the slot now owns the GPU object */
            art->loaded_hires[id] = hires;             /* "the right size", even if it fell back */
            if (!had) art->loaded_at[id] = SDL_GetTicksNS();   /* a swap in place doesn't fade in again */
        } else {
            art->failed[id] = true;
        }
    }
    texture_pixels_free(&s->done_pixels);
    s->done = -1;
    SDL_SignalCondition(s->wake);   /* it may be waiting to hand over the next */
}

/* Decodes streamed image 'id' into *px (the 4K file if asked and present,
 * else the 1080p one). '*hires' says which it was. Runs on the worker. */
static bool decode_streamed(ArtId id, bool *hires, TexturePixels *px)
{
    char path[256];
    if (*hires) {
        grove_path(id, true, path, sizeof path);
        if (texture_decode(px, path)) return true;
    }
    *hires = false;   /* no 4K file: the 1080p one will do */
    grove_path(id, false, path, sizeof path);
    return texture_decode(px, path);
}

/* The worker thread. It waits for a job, decodes it WITHOUT the lock held
 * (decoding is the slow part; the main thread must never wait for it), then
 * hands the pixels over. 'data' is the Art (passed through SDL_CreateThread). */
static int SDLCALL stream_thread(void *data)
{
    Art *art = data;
    ArtStream *s = &art->stream;
    SDL_LockMutex(s->lock);
    for (;;) {
        while (!s->quit && (s->job < 0 || s->done >= 0)) {
            SDL_WaitCondition(s->wake, s->lock);   /* unlocks while asleep, relocks on waking */
        }
        if (s->quit) break;
        int  id    = s->job;
        bool hires = s->job_hires;
        s->job_hires_taken = hires;
        s->job  = -1;
        s->busy = true;
        SDL_UnlockMutex(s->lock);

        TexturePixels px = { 0 };
        bool ok = decode_streamed((ArtId)id, &hires, &px);

        SDL_LockMutex(s->lock);
        s->busy = false;
        /* Hand the result back, success or not: a failure must be recorded
         * too, or the main thread would ask for the same file forever. */
        s->done           = id;
        s->done_hires     = hires;
        s->done_requested = s->job_hires_taken;
        s->done_ok        = ok;
        s->done_pixels    = ok ? px : (TexturePixels){ 0 };   /* ownership passes to the main thread */
    }
    SDL_UnlockMutex(s->lock);
    return 0;
}

void art_load(Art *art, SDL_GPUDevice *gpu)
{
    SDL_memset(art, 0, sizeof *art);
    art->sprites_enabled    = true;
    art->background_enabled = true;
    art->stream.job  = -1;
    art->stream.done = -1;
    for (int i = 0; i < ART_COUNT; i++) {
        /* texture_load logs a missing file and leaves the slot empty: the
         * game then draws that thing as a vector shape. */
        if (!art_is_streamed((ArtId)i) && ART_PATHS[i] != NULL) texture_load(&art->textures[i], gpu, ART_PATHS[i]);
    }
    make_dot(&art->textures[ART_DOT], gpu);
    load_video_info(art);

    ArtStream *s = &art->stream;
    s->lock = SDL_CreateMutex();
    s->wake = SDL_CreateCondition();
    if (s->lock != NULL && s->wake != NULL) s->thread = SDL_CreateThread(stream_thread, "art stream", art);
    if (s->thread == NULL) SDL_Log("Streaming thread not started: %s (grove images load on the main thread)", SDL_GetError());
}

void art_set_sprites_hires(Art *art, SDL_GPUDevice *gpu, bool hires)
{
    if (art == NULL || gpu == NULL || art->sprites_hires == hires) return;
    art->sprites_hires = hires;
    for (int i = 0; i < ART_COUNT; i++) {
        const char *path = ART_PATHS[i];
        if (art_is_streamed((ArtId)i) || path == NULL || art->textures[i].gpu_texture == NULL) continue;
        /* "assets/sprites/pruner.png" -> "assets/sprites/4k/pruner.png". */
        char big[160];
        const char *file = SDL_strrchr(path, '/');
        if (file == NULL) continue;
        SDL_snprintf(big, sizeof big, "%.*s/4k%s", (int)(file - path), path, file);
        Texture fresh;
        if (!texture_load(&fresh, gpu, hires ? big : path)) continue;   /* no 4K file: keep what is there */
        fresh.width  = art->textures[i].width;    /* drawn at the 1080p size: sharper, not bigger */
        fresh.height = art->textures[i].height;
        texture_release(&art->textures[i], gpu);
        art->textures[i] = fresh;
    }
}

/* No thread: load the first missing wanted image right here (a hitch, but it works). */
static void stream_without_thread(Art *art, SDL_GPUDevice *gpu, const ArtId *want, int count, bool hires)
{
    for (int i = 0; i < count; i++) {
        ArtId id = want[i];
        if (!art_is_streamed(id) || art->failed[id]) continue;
        if (art->textures[id].gpu_texture != NULL && art->loaded_hires[id] == hires) continue;
        TexturePixels px = { 0 };
        bool got_hires = hires;
        texture_release(&art->textures[id], gpu);
        if (!decode_streamed(id, &got_hires, &px) || !texture_upload(&art->textures[id], gpu, &px)) art->failed[id] = true;
        texture_pixels_free(&px);
        art->loaded_hires[id] = hires;
        art->loaded_at[id] = SDL_GetTicksNS();
        return;
    }
}

void art_stream(Art *art, SDL_GPUDevice *gpu, const ArtId *want, int count, bool hires)
{
    if (art == NULL || gpu == NULL) return;
    ArtStream *s = &art->stream;
    bool wanted[ART_COUNT] = { false };
    for (int i = 0; i < count; i++) {
        if (art_is_streamed(want[i])) wanted[want[i]] = true;
    }
    /* The resolution changed: each image is swapped for the new size as it
     * arrives (the old one stays on screen until then), and files that
     * failed get another chance. */
    if (hires != art->hires) {
        art->hires = hires;
        SDL_memset(art->failed, 0, sizeof art->failed);
    }
    /* Release the ones nobody needs (SDL_ReleaseGPUTexture waits until the
     * GPU is done with it, so this is safe mid-flight). */
    for (int i = ART_GROVE_FIRST; i <= ART_VIDEO_LAST; i++) {
        if (!wanted[i] && art->textures[i].gpu_texture != NULL) texture_release(&art->textures[i], gpu);
    }
    if (s->thread == NULL) {
        stream_without_thread(art, gpu, want, count, hires);
        return;
    }
    SDL_LockMutex(s->lock);
    take_finished_decode(art, gpu, wanted, hires);
    /* Nothing in progress: ask for the first wanted one that's missing (in
     * the caller's order, so the most urgent comes first). */
    if (s->job < 0 && !s->busy && s->done < 0) {
        for (int i = 0; i < count; i++) {
            ArtId id = want[i];
            if (!art_is_streamed(id) || art->failed[id]) continue;
            if (art->textures[id].gpu_texture == NULL || art->loaded_hires[id] != hires) {
                s->job = (int)id;
                s->job_hires = hires;
                SDL_SignalCondition(s->wake);
                break;
            }
        }
    }
    SDL_UnlockMutex(s->lock);
}

void art_release(Art *art, SDL_GPUDevice *gpu)
{
    ArtStream *s = &art->stream;
    if (s->thread != NULL) {
        SDL_LockMutex(s->lock);
        s->quit = true;
        SDL_SignalCondition(s->wake);
        SDL_UnlockMutex(s->lock);
        SDL_WaitThread(s->thread, NULL);   /* it finishes its current decode, then exits */
        s->thread = NULL;
    }
    texture_pixels_free(&s->done_pixels);  /* a decode nobody collected */
    if (s->wake != NULL) SDL_DestroyCondition(s->wake);
    if (s->lock != NULL) SDL_DestroyMutex(s->lock);
    s->wake = NULL;
    s->lock = NULL;
    for (int i = 0; i < ART_COUNT; i++) {
        texture_release(&art->textures[i], gpu);   /* safe on an empty one */
    }
}

const Texture *art_get(const Art *art, ArtId id)
{
    if (art == NULL || id < 0 || id >= ART_COUNT) return NULL;
    /* GRAPHICS = VECTORS switches the sprites off; the grove layers have
     * their own setting (BACKGROUND). */
    bool enabled = art_is_streamed(id) ? art->background_enabled : art->sprites_enabled;
    const Texture *t = &art->textures[id];
    return (enabled && t->gpu_texture != NULL) ? t : NULL;
}

const Texture *art_dot(const Art *art)
{
    if (art == NULL || art->textures[ART_DOT].gpu_texture == NULL) return NULL;
    return &art->textures[ART_DOT];
}
