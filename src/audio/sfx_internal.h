/* =============================================================================
 * audio/sfx_internal.h: the synthesiser's data types, shared by sfx.c (the
 * first sounds and the renderer) and sfx_m12.c (the M12 sound pass). Only
 * those two files include it.
 * ============================================================================= */
#pragma once

#include "audio/sfx.h"

typedef enum Wave { WAVE_SQUARE, WAVE_SAW, WAVE_TRIANGLE, WAVE_SINE, WAVE_NOISE } Wave;

typedef struct Layer {
    Wave  wave;
    float freq_start, freq_end;   /* Hz; slides exponentially (sounds even to the ear) */
    float duration;               /* seconds */
    float attack;                 /* seconds to fade in (avoids a click) */
    float decay_power;            /* volume falls as (1 - t)^power: 1 = straight line,
                                     >1 drops fast then tails off, <1 holds then drops */
    float volume;
    float duty;                   /* square only: fraction of the cycle spent "high" */
    float filter_start, filter_end; /* low-pass amount, 1 = off, small = muffled */
    int   steps;                  /* >1: jump the pitch in 'steps' notes (an arpeggio)... */
    float step_ratio;             /* ...multiplying the frequency by this each note */
} Layer;

typedef struct SfxDef {
    Layer layers[2];
    int   layer_count;
} SfxDef;

/* The M12 sounds, indexed by SfxId like SFX_DEFS; an id this table does not
 * make has layer_count 0. */
extern const SfxDef SFX_DEFS_M12[SFX_COUNT];

/* The name of an M12 sound ("mirror_ping"), "unknown" for any other id. */
const char *sfx_m12_name(SfxId id);
