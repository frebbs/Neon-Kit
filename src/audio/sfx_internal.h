/* =============================================================================
 * audio/sfx_internal.h: the synthesiser's data types
 *
 * A sound's DESIGN is plain data: one SfxDef of one or two Layers, each an
 * oscillator whose pitch slides, through a low-pass filter, under a volume
 * envelope. Only audio/sfx.c includes this header: it holds the engine's
 * table of designs, and it also expands the game's game/sfx.def, so a
 * game's GAME_SFX lines are written in these types but compiled inside
 * sfx.c. Pure data: no functions, nothing owned.
 *
 * Example (a line of a game's game/sfx.def, as audio/sfx.h describes it;
 * the numbers are those of the engine's menu blip):
 *     GAME_SFX(BLIP, "blip", { .layer_count = 1, .layers = {
 *         { .wave = WAVE_SQUARE, .freq_start = 880, .freq_end = 880,
 *           .duration = 0.045f, .attack = 0.002f, .decay_power = 1.0f,
 *           .volume = 0.12f, .duty = 0.25f,
 *           .filter_start = 0.4f, .filter_end = 0.4f } } })
 * ============================================================================= */
#pragma once

#include "audio/sfx.h"

/* An oscillator's shape. WAVE_NOISE holds a new random value once per
 * cycle, so its frequency sets how hissy (high) or rumbly (low) it is. */
typedef enum Wave { WAVE_SQUARE, WAVE_SAW, WAVE_TRIANGLE, WAVE_SINE, WAVE_NOISE } Wave;

/* One voice of a sound. Fields left out of a designated initialiser are 0;
 * mind that a filter of 0 is silence and a square's duty of 0 a flat line. */
typedef struct Layer {
    Wave  wave;
    float freq_start, freq_end;   /* Hz; slides exponentially (sounds even to the ear) */
    float duration;               /* seconds */
    float attack;                 /* seconds to fade in (avoids a click) */
    float decay_power;            /* volume falls as (1 - t)^power: 1 = straight line,
                                     >1 drops fast then tails off, <1 holds then drops */
    float volume;                 /* the layer's peak, 0..1 (layers add, then clip) */
    float duty;                   /* square only: fraction of the cycle spent "high" */
    float filter_start, filter_end; /* low-pass amount, 1 = off, small = muffled */
    int   steps;                  /* >1: jump the pitch in 'steps' notes (an arpeggio)... */
    float step_ratio;             /* ...multiplying the frequency by this each note */
} Layer;

/* A whole sound: its layers mixed together, as long as the longest one. */
typedef struct SfxDef {
    Layer layers[2];
    int   layer_count;              /* how many of layers[] are used: 1 or 2 */
} SfxDef;
