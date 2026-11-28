/* =============================================================================
 * game/art.h: the game's images (sprites, backgrounds, icons)
 *
 * Art is a small "asset table": one Texture per ArtId. Any image that is
 * missing stays empty, and the drawing code falls back to the hand-made
 * vector shapes, so the game always runs, even with no asset files at all.
 *
 * The sprites are loaded at start-up; the soft DOT is made in code (motes,
 * sparks, glows). The groves' layers (backdrop, trees, tendrils) are
 * STREAMED in 1080p or 4K by a worker thread (below). Per-grove sprite
 * atlases are still to come (TECH_DEBT TD-007).
 *
 * Ownership: the App owns the Art struct (embedded) and therefore every GPU
 * texture in it. art_release() must run before the GPU device is destroyed.
 * The game only BORROWS the Art through a const pointer while drawing, and
 * may be given NULL (the headless tests do that).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL.h>
#include "render/texture.h"
#include "game/grove.h"
#include "game/video.h"

typedef enum ArtId {
    ART_PRUNER,          /* the player's craft, pointing up */
    ART_COIL_HEAD,
    ART_COIL_SEGMENT,
    ART_CRYSTAL,
    ART_CRYSTAL_MONO,    /* the plain crystal in grey, tinted by the wave's palette (game/layout.h) */
    ART_CRYSTAL_LUMEN,   /* the glowing kind that is harvested */
    ART_WYRM_HEAD,       /* the Lattice Wyrm (Glasswood's guardian): its armoured head */
    ART_WYRM_PLATE,      /* ... an armour plate segment */
    ART_WYRM_CORE,       /* ... a core, its weak point */
    ART_MOTH,            /* the Lantern Moth (the first creature) */
    ART_CRYSTAL_BLOOM,   /* the kind that bursts */
    ART_SOWER,           /* the Sower (M7, 2026-11-28) */
    ART_SEED,            /* ...its seed */
    ART_WISP,            /* the Blight Wisp */
    ART_CRYSTAL_BLIGHT,  /* a blighted crystal */
    ART_WEAVER,          /* the Weaver */
    ART_CRYSTAL_MIRROR,  /* M6 (2026-11-28): the mirror crystal (reflects shots) */
    ART_CRYSTAL_THORN,   /* ...and the thorn crystal (armoured) */
    ART_COIL_HEAD_ARMOURED, /* M7: an Armoured Coil's head with its plate on */
    /* M7 / M8 (2026-11-28): the other two craft, and the rewards. The three
     * capsules are IN CapsuleKind ORDER and the five special badges IN
     * SpecialType ORDER (ART_CAPSULE_RAPID + kind, ART_SPECIAL_PRUNE + type - 1). */
    ART_PRUNER_FAST, ART_PRUNER_HEAVY,
    ART_CAPSULE_RAPID, ART_CAPSULE_SPREAD, ART_CAPSULE_LANCE,
    ART_SPECIAL_PRUNE, ART_SPECIAL_MINE, ART_SPECIAL_STASIS, ART_SPECIAL_BURST, ART_SPECIAL_DRONE,
    ART_DRONE,           /* the Guardian special's orbiting drone */
    ART_SEED_MINE,       /* a Seed Mine lying in the root zone */
    /* M8 (2026-11-28): the four guardians that aren't Coils (world_draw_bosses.c). */
    ART_MATRIARCH_CORE,  /* the Bloom Matriarch's flower heart */
    ART_MATRIARCH_PETAL, /* ...one petal of its shield (drawn eight times, turned) */
    ART_ABYSS_LANTERN,   /* the Abyss Lantern's body */
    ART_ABYSS_LURE,      /* ...and its lure, the weak point */
    ART_TANGLEWOOD_CORE, /* Tanglewood's core */
    ART_TANGLEWOOD_VINE, /* ...one cell of a vine */
    ART_BLIGHT_HEART,    /* the Blight Heart */
    ART_SKY_RAY,         /* living groves step 3: a great creature crossing far back */
    ART_GLASS_LEAF,      /* ...and a falling glass leaf */
    /* The second round of power-ups (2026-11-28). The four SURGE badges are in SurgeType order (ART_SURGE_OVERDRIVE + type - 1). */
    ART_CAPSULE_PIERCE, ART_SPECIAL_ARC, ART_SPECIAL_SHIELD,
    ART_SURGE_OVERDRIVE, ART_SURGE_CHAIN, ART_SURGE_BEAM, ART_SURGE_GHOST,
    /* Achievement icons (M11 art round), one per AchIcon, IN AchIcon ORDER:
     * the achievements screen finds one as ART_ICON_KILL + icon. No files
     * yet, so they stay empty and the screen draws no icon. */
    ART_ICON_KILL, ART_ICON_WAVE, ART_ICON_SKILL, ART_ICON_SCORE, ART_ICON_HARD,
    ART_ICON_BOSS, ART_ICON_POWER, ART_ICON_BONUS, ART_ICON_COSMOS, ART_ICON_SHIP,
    /* A soft round dot made in code at start-up (motes, sparks); not a
     * file, and drawn even with GRAPHICS = VECTOR. */
    ART_DOT,
    /* Living groves step 2 (2026-11-28): every grove's layers, STREAMED
     * (below): GROVE_LAYER_COUNT ids per grove, grove after grove.
     * art_grove() finds one. */
    ART_GROVE_FIRST,
    ART_GROVE_LAST = ART_GROVE_FIRST + GROVE_COUNT * GROVE_LAYER_COUNT - 1,
    /* Living groves step 4: the video atlases (game/video.h), streamed the
     * same way: art_video() finds one. */
    ART_VIDEO_FIRST,
    ART_VIDEO_LAST = ART_VIDEO_FIRST + VIDEO_COUNT - 1,
    ART_COUNT
} ArtId;

/* The backgrounds are STREAMED (ported from Neon Bulwark M12). Sprites are
 * small and all loaded at start-up; a grove's layers are big (a 4K backdrop
 * is 33 MB on the GPU), so only the ones needed now are kept. A WORKER
 * THREAD decodes one file at a time (the slow part: ~0.1-0.3 s for a 4K
 * image) and the main thread uploads it to the GPU between frames
 * (art_stream). Until an image is there, art_get returns NULL and that
 * layer simply isn't drawn; when it arrives it fades in (art_fade_in).
 *
 * The thread and the main thread share 'job' and 'done' below; every access
 * to them happens with 'lock' held (a MUTEX: only one thread at a time can
 * hold it), and the thread sleeps on 'wake' (a CONDITION variable) until
 * there's work, so it uses no CPU while idle. */
typedef struct ArtStream {
    SDL_Thread    *thread;      /* OWNED: joined in art_release */
    SDL_Mutex     *lock;        /* OWNED */
    SDL_Condition *wake;        /* OWNED */
    bool           quit;        /* main -> thread: stop (under lock) */
    int            job;         /* main -> thread: the ArtId to decode, or -1 */
    bool           job_hires;   /*   ...from the 4K folder? */
    bool           busy;        /* the thread is decoding right now */
    bool           job_hires_taken; /* the thread's copy of job_hires while it works */
    int            done;        /* thread -> main: the ArtId decoded, or -1 */
    bool           done_hires;  /*   ...which file it came from (a 4K request may fall back to 1080p) */
    bool           done_requested;  /*   ...and whether 4K had been asked for */
    bool           done_ok;     /*   ...false: neither file could be decoded */
    TexturePixels  done_pixels; /* OWNED until uploaded or dropped */
} ArtStream;

typedef struct Art {
    Texture   textures[ART_COUNT];   /* OWNED GPU textures; empty if not loaded */
    bool      sprites_enabled;       /* false: draw everything as vectors (Settings > Graphics) */
    bool      background_enabled;    /* false: no grove layers */
    bool      sprites_hires;         /* the sprites loaded are the 4K ones (art_set_sprites_hires) */
    bool      hires;                 /* streamed images come from the 4k/ folders (RENDER = NATIVE on a big screen) */
    bool      loaded_hires[ART_COUNT];   /* which folder each streamed image came from */
    Uint64    loaded_at[ART_COUNT];      /* when each streamed image arrived (SDL_GetTicksNS): it fades in */
    bool      failed[ART_COUNT];         /* streamed files that couldn't be decoded: not asked for again */
    VideoInfo video[VIDEO_COUNT];        /* each clip's grid (read from its .txt at start-up; zero if missing) */
    ArtStream stream;
} Art;

/* Loads every sprite it can (missing files are logged and skipped), makes
 * the dot and starts the streaming thread. Grove layers arrive through
 * art_stream. */
void art_load(Art *art, SDL_GPUDevice *gpu);

/* Call once per frame on the main thread. 'want' lists the streamed images
 * needed now or soon, most urgent first ('count' entries; the others are
 * released); 'hires' picks the 4K files (the scene is drawn bigger than
 * 1080p). Uploads a finished decode and asks the thread for the next
 * missing image. */
void art_stream(Art *art, SDL_GPUDevice *gpu, const ArtId *want, int count, bool hires);

/* How far a streamed image has faded in since it arrived, 0..1 (1 for
 * everything that isn't streamed). */
float art_fade_in(const Art *art, ArtId id);

/* True for the streamed ids (the grove layers and the video atlases). */
bool art_is_streamed(ArtId id);

/* The id of grove 'grove's layer 'layer'. */
ArtId art_grove(int grove, GroveLayer layer);

/* The id of video clip 'video' (a VIDEO_ number, game/video.h). */
ArtId art_video(int video);

/* Switches the (non-streamed) sprites between their 1080p files and the 4K
 * ones in assets/sprites/4k/ (twice the pixels), to match the size the scene
 * is drawn at. Does nothing if 'hires' is already what is loaded; a sprite
 * with no 4K file keeps its 1080p one. The sprites keep their 1080p
 * width / height, so everything is still drawn the same size, only sharper.
 * Main thread; a short hitch (about 40 small files) on the switch. */
void art_set_sprites_hires(Art *art, SDL_GPUDevice *gpu, bool hires);

/* Releases all textures. Safe on a partly loaded or zeroed Art. */
void art_release(Art *art, SDL_GPUDevice *gpu);

/* The texture for 'id', or NULL when the caller should draw its fallback:
 * 'art' is NULL, sprites are switched off, or the image didn't load. */
const Texture *art_get(const Art *art, ArtId id);

/* The soft dot (never NULL once art_load has run, whatever the graphics
 * setting), or NULL for a NULL art. */
const Texture *art_dot(const Art *art);
