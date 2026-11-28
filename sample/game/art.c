/* =============================================================================
 * game/art.c: loading and handing out the game's images (see art.h)
 * ============================================================================= */

#include "game/art.h"

/* Where each image comes from (relative to the executable). NULL = made in
 * code, or not drawn. The sample game ships no image files: every entry is a
 * fallback-to-vectors until art is made with the asset pipeline (tools/). */
static const char *const ART_PATHS[ART_COUNT] = {
    [ART_SHIP_A] = "assets/sprites/ship_a.png",
    [ART_SHIP_B] = "assets/sprites/ship_b.png",
    [ART_SHIP_C] = "assets/sprites/ship_c.png",
    [ART_POD]    = "assets/sprites/pod.png",
};

/* The soft dot: a 64x64 white disc whose alpha falls off smoothly from the
 * centre (a Gaussian-like curve), premultiplied. Drawn small it's a round
 * mote at any resolution; stretched it's a streak. */
static void make_dot(Texture *out, SDL_GPUDevice *gpu)
{
    enum { N = 64 };
    /* SDL_malloc: the pixels live only until they're on the GPU, and
     * texture_pixels_free gives them back. This runs once at start-up,
     * never in the game loop (the house rule: no malloc in the loop). */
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

void art_load(Art *art, SDL_GPUDevice *gpu)
{
    SDL_memset(art, 0, sizeof *art);
    art->sprites_enabled    = true;
    art->background_enabled = true;
    for (int i = 0; i < ART_COUNT; i++) {
        /* texture_load logs a missing file and leaves the slot empty: the
         * game then draws that thing as a vector shape. */
        if (ART_PATHS[i] != NULL) texture_load(&art->textures[i], gpu, ART_PATHS[i]);
    }
    make_dot(&art->textures[ART_DOT], gpu);
}

void art_release(Art *art, SDL_GPUDevice *gpu)
{
    for (int i = 0; i < ART_COUNT; i++) {
        texture_release(&art->textures[i], gpu);   /* safe on an empty one */
    }
}

const Texture *art_get(const Art *art, ArtId id)
{
    if (art == NULL || id < 0 || id >= ART_COUNT) return NULL;
    const Texture *t = &art->textures[id];
    return (art->sprites_enabled && t->gpu_texture != NULL) ? t : NULL;
}

const Texture *art_dot(const Art *art)
{
    if (art == NULL || art->textures[ART_DOT].gpu_texture == NULL) return NULL;
    return &art->textures[ART_DOT];
}
