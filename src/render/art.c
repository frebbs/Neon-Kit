/* =============================================================================
 * render/art.c: loading and handing out a game's images (see art.h)
 * ============================================================================= */

#include "render/art.h"

#include "core/paths.h"

/* Where each image comes from (relative to the executable). The game's own
 * come from its game/art.def; the icons have fixed names; the dot has no
 * file (NULL: it is made in code). */
static const char *const ART_PATHS[ART_COUNT] = {
#define GAME_ART(id, path) [ART_##id] = (path),
#include "game/art.def"
#undef GAME_ART
    [ART_ICON_KILL]   = "assets/sprites/icon_kill.png",
    [ART_ICON_WAVE]   = "assets/sprites/icon_wave.png",
    [ART_ICON_SKILL]  = "assets/sprites/icon_skill.png",
    [ART_ICON_SCORE]  = "assets/sprites/icon_score.png",
    [ART_ICON_HARD]   = "assets/sprites/icon_hard.png",
    [ART_ICON_BOSS]   = "assets/sprites/icon_boss.png",
    [ART_ICON_POWER]  = "assets/sprites/icon_power.png",
    [ART_ICON_BONUS]  = "assets/sprites/icon_bonus.png",
    [ART_ICON_COSMOS] = "assets/sprites/icon_cosmos.png",
    [ART_ICON_SHIP]   = "assets/sprites/icon_ship.png",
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

/* True if the file 'relative' (to the executable) is there. Asked before
 * loading, so a game with no art does not log a line for every image it
 * could have. */
static bool file_exists(const char *relative)
{
    char full[1024];
    return asset_path(full, sizeof full, relative) && SDL_GetPathInfo(full, NULL);
}

void art_load(Art *art, SDL_GPUDevice *gpu)
{
    SDL_memset(art, 0, sizeof *art);   /* 'sizeof *art': the size of the Art it points at, not of the pointer */
    art->sprites_enabled    = true;
    art->background_enabled = true;
    int listed = 0;
    for (int i = 0; i < ART_COUNT; i++) {
        if (ART_PATHS[i] == NULL) continue;
        listed++;
        if (file_exists(ART_PATHS[i]) && texture_load(&art->textures[i], gpu, ART_PATHS[i])) art->loaded++;
    }
    SDL_Log("Art: %d of %d images found (the rest are drawn as vectors)", art->loaded, listed);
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

const char *art_path(ArtId id)
{
    return (id >= 0 && id < ART_COUNT) ? ART_PATHS[id] : NULL;
}

int art_strip_frame(float time, int frames, float fps, bool loop)
{
    if (frames <= 1 || fps <= 0.0f || time <= 0.0f) return 0;
    const int index = (int)(time * fps);          /* frames gone by since the start (the cast drops the fraction) */
    return loop ? index % frames : SDL_min(index, frames - 1);
}

void art_strip_draw(Renderer *r, const Texture *tex, int frames, int frame, Vec2 center, float w, float h, Color tint)
{
    if (tex == NULL || tex->gpu_texture == NULL || frames <= 0) return;
    frame = SDL_clamp(frame, 0, frames - 1);
    /* Texture coordinates run 0..1 across the WHOLE image: frame k is the
     * slice from k / frames to (k + 1) / frames. */
    const float u0 = (float)frame / (float)frames, u1 = (float)(frame + 1) / (float)frames;
    renderer_sprite_region(r, tex, center, w, h, u0, 0.0f, u1, 1.0f, tint);
}
