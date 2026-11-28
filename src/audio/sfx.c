/* =============================================================================
 * audio/sfx.c: the retro sound synthesiser (see sfx.h)
 *
 * Each sound is made of one or two LAYERS mixed together. A layer is:
 *
 *   oscillator (square/saw/triangle/sine/noise) at a frequency that slides
 *   from freq_start to freq_end   ->  low-pass filter  ->  volume envelope
 *
 * All values are plain data in the SFX_DEFS table below: to change how a
 * sound feels, change its numbers, not the code.
 * ============================================================================= */

#include "audio/sfx.h"

#include <SDL3/SDL.h>
#include "audio/sfx_internal.h"

/* Designated initialisers ([SFX_X] = ...) tie each entry to its enum value,
 * so the table can't get out of order. Unmentioned fields are zero.
 * M16: these are the sounds' designs (waveforms, pitches, envelopes), not
 * tuning, so they stay here rather than in data/tuning.cfg. */
static const SfxDef SFX_DEFS[SFX_COUNT] = {
    [SFX_ENEMY_EXPLODE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_NOISE, .freq_start = 2400, .freq_end = 200, .duration = 0.38f,
          .attack = 0.001f, .decay_power = 1.8f, .volume = 0.45f,
          .filter_start = 0.9f, .filter_end = 0.15f },
        { .wave = WAVE_SQUARE, .freq_start = 220, .freq_end = 55, .duration = 0.2f,
          .attack = 0.001f, .decay_power = 2.0f, .volume = 0.15f, .duty = 0.5f,
          .filter_start = 0.4f, .filter_end = 0.2f } } },
    [SFX_PLAYER_EXPLODE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_NOISE, .freq_start = 1800, .freq_end = 60, .duration = 1.3f,
          .attack = 0.002f, .decay_power = 1.3f, .volume = 0.6f,
          .filter_start = 0.8f, .filter_end = 0.05f },
        { .wave = WAVE_SINE, .freq_start = 90, .freq_end = 30, .duration = 0.9f,
          .attack = 0.002f, .decay_power = 1.0f, .volume = 0.6f,
          .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* M12: the three-note rise, over a filtered noise whoosh that opens and
     * closes like the warp jump the stars make at the same moment. */
    [SFX_WAVE_START] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 220, .freq_end = 220, .duration = 0.6f,
          .attack = 0.005f, .decay_power = 0.7f, .volume = 0.35f,
          .filter_start = 1.0f, .filter_end = 1.0f, .steps = 3, .step_ratio = 1.5f },
        { .wave = WAVE_NOISE, .freq_start = 3000, .freq_end = 600, .duration = 1.4f,
          .attack = 0.45f, .decay_power = 1.4f, .volume = 0.10f,
          .filter_start = 0.08f, .filter_end = 0.5f } } },
    [SFX_WAVE_CLEAR] = { .layer_count = 1, .layers = {
        { .wave = WAVE_SQUARE, .freq_start = 523, .freq_end = 523, .duration = 0.5f,
          .attack = 0.003f, .decay_power = 0.6f, .volume = 0.22f, .duty = 0.5f,
          .filter_start = 0.5f, .filter_end = 0.5f, .steps = 4, .step_ratio = 1.26f } } },
    /* UI: a short, soft blip for moving and a two-note rise for confirming. */
    [SFX_MENU_MOVE] = { .layer_count = 1, .layers = {
        { .wave = WAVE_SQUARE, .freq_start = 880, .freq_end = 880, .duration = 0.045f,
          .attack = 0.002f, .decay_power = 1.0f, .volume = 0.12f, .duty = 0.25f,
          .filter_start = 0.4f, .filter_end = 0.4f } } },
    [SFX_MENU_SELECT] = { .layer_count = 1, .layers = {
        { .wave = WAVE_SQUARE, .freq_start = 660, .freq_end = 660, .duration = 0.14f,
          .attack = 0.002f, .decay_power = 0.8f, .volume = 0.16f, .duty = 0.5f,
          .filter_start = 0.45f, .filter_end = 0.45f, .steps = 2, .step_ratio = 1.5f } } },
    /* Achievement: a bright rising arpeggio (4 notes, each a major third up
     * = x1.26) over a softer triangle an octave below, held a little. */
    [SFX_ACHIEVEMENT] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SQUARE, .freq_start = 784, .freq_end = 784, .duration = 0.72f,
          .attack = 0.003f, .decay_power = 0.5f, .volume = 0.17f, .duty = 0.25f,
          .filter_start = 0.5f, .filter_end = 0.35f, .steps = 4, .step_ratio = 1.26f },
        { .wave = WAVE_TRIANGLE, .freq_start = 392, .freq_end = 392, .duration = 0.72f,
          .attack = 0.003f, .decay_power = 0.7f, .volume = 0.22f,
          .filter_start = 1.0f, .filter_end = 1.0f, .steps = 4, .step_ratio = 1.26f } } },
    /* Ground blast: a deep thump (falling sine) under a rumble of noise
     * whose filter closes as it fades, so it sounds heavy and far-reaching. */
    [SFX_BLAST] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 140, .freq_end = 40, .duration = 0.5f,
          .attack = 0.002f, .decay_power = 1.2f, .volume = 0.5f,
          .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_NOISE, .freq_start = 1500, .freq_end = 200, .duration = 0.45f,
          .attack = 0.002f, .decay_power = 1.4f, .volume = 0.3f,
          .filter_start = 0.6f, .filter_end = 0.15f } } },
    /* Boss alarm: four falling notes (steps = 4, each x0.75 of the last) of
     * a square wave over a triangle an octave down: a warning klaxon. */
    [SFX_BOSS_ALARM] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SQUARE, .freq_start = 660, .freq_end = 660, .duration = 0.9f,
          .attack = 0.005f, .decay_power = 0.4f, .volume = 0.16f, .duty = 0.5f,
          .filter_start = 0.4f, .filter_end = 0.35f, .steps = 4, .step_ratio = 0.75f },
        { .wave = WAVE_TRIANGLE, .freq_start = 330, .freq_end = 330, .duration = 0.9f,
          .attack = 0.005f, .decay_power = 0.5f, .volume = 0.2f,
          .filter_start = 1.0f, .filter_end = 1.0f, .steps = 4, .step_ratio = 0.75f } } },
    /* M9 power-ups. A drop is a quiet "ting-ting" (a fifth up), so the
     * player notices a capsule without it being a big moment. */
    [SFX_PICKUP_DROP] = { .layer_count = 1, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 1175, .freq_end = 1175, .duration = 0.22f,
          .attack = 0.002f, .decay_power = 1.2f, .volume = 0.22f,
          .filter_start = 1.0f, .filter_end = 1.0f, .steps = 2, .step_ratio = 1.5f } } },
    /* Caught: six quick notes climbing a whole tone each (x1.122), with a
     * square on top and a triangle an octave down for body. */
    [SFX_POWERUP] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SQUARE, .freq_start = 523, .freq_end = 523, .duration = 0.36f,
          .attack = 0.002f, .decay_power = 0.6f, .volume = 0.16f, .duty = 0.25f,
          .filter_start = 0.55f, .filter_end = 0.45f, .steps = 6, .step_ratio = 1.122f },
        { .wave = WAVE_TRIANGLE, .freq_start = 262, .freq_end = 262, .duration = 0.36f,
          .attack = 0.002f, .decay_power = 0.8f, .volume = 0.2f,
          .filter_start = 1.0f, .filter_end = 1.0f, .steps = 6, .step_ratio = 1.122f } } },
    /* Ran out: two notes going DOWN (step ratio below 1), soft and short. */
    [SFX_POWER_DOWN] = { .layer_count = 1, .layers = {
        { .wave = WAVE_SQUARE, .freq_start = 660, .freq_end = 660, .duration = 0.3f,
          .attack = 0.003f, .decay_power = 0.9f, .volume = 0.15f, .duty = 0.5f,
          .filter_start = 0.4f, .filter_end = 0.3f, .steps = 2, .step_ratio = 0.667f } } },
    /* M9 stage 2: specials. */
    [SFX_SPECIAL_USE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_NOISE, .freq_start = 800, .freq_end = 6000, .duration = 0.35f,
          .attack = 0.05f, .decay_power = 1.2f, .volume = 0.18f,
          .filter_start = 0.2f, .filter_end = 0.7f },
        { .wave = WAVE_TRIANGLE, .freq_start = 660, .freq_end = 660, .duration = 0.4f,
          .attack = 0.002f, .decay_power = 0.7f, .volume = 0.22f,
          .filter_start = 1.0f, .filter_end = 1.0f, .steps = 3, .step_ratio = 1.335f } } },
    [SFX_SMART_BOMB] = { .layer_count = 2, .layers = {
        { .wave = WAVE_NOISE, .freq_start = 2500, .freq_end = 40, .duration = 1.8f,
          .attack = 0.002f, .decay_power = 1.1f, .volume = 0.7f,
          .filter_start = 0.9f, .filter_end = 0.04f },
        { .wave = WAVE_SINE, .freq_start = 120, .freq_end = 25, .duration = 1.4f,
          .attack = 0.002f, .decay_power = 0.9f, .volume = 0.7f,
          .filter_start = 1.0f, .filter_end = 1.0f } } },
    [SFX_SHIELD_BREAK] = { .layer_count = 2, .layers = {
        { .wave = WAVE_NOISE, .freq_start = 9000, .freq_end = 2500, .duration = 0.3f,
          .attack = 0.001f, .decay_power = 1.6f, .volume = 0.3f,
          .filter_start = 0.9f, .filter_end = 0.5f },
        { .wave = WAVE_TRIANGLE, .freq_start = 1800, .freq_end = 600, .duration = 0.25f,
          .attack = 0.001f, .decay_power = 1.4f, .volume = 0.25f,
          .filter_start = 1.0f, .filter_end = 1.0f } } },
    [SFX_COMBO_UP] = { .layer_count = 1, .layers = {
        { .wave = WAVE_SQUARE, .freq_start = 988, .freq_end = 988, .duration = 0.12f,
          .attack = 0.002f, .decay_power = 0.8f, .volume = 0.13f, .duty = 0.25f,
          .filter_start = 0.5f, .filter_end = 0.5f, .steps = 2, .step_ratio = 1.335f } } },
    /* Extra life: eight notes up a major arpeggio-ish ladder, held at the end. */
    [SFX_EXTRA_LIFE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SQUARE, .freq_start = 523, .freq_end = 523, .duration = 0.9f,
          .attack = 0.003f, .decay_power = 0.4f, .volume = 0.17f, .duty = 0.5f,
          .filter_start = 0.5f, .filter_end = 0.4f, .steps = 8, .step_ratio = 1.19f },
        { .wave = WAVE_TRIANGLE, .freq_start = 262, .freq_end = 262, .duration = 0.9f,
          .attack = 0.003f, .decay_power = 0.5f, .volume = 0.22f,
          .filter_start = 1.0f, .filter_end = 1.0f, .steps = 4, .step_ratio = 1.26f } } },
    [SFX_MEDAL] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 2093, .freq_end = 2093, .duration = 0.18f,
          .attack = 0.001f, .decay_power = 1.4f, .volume = 0.25f,
          .filter_start = 1.0f, .filter_end = 1.0f, .steps = 2, .step_ratio = 1.5f },
        { .wave = WAVE_NOISE, .freq_start = 9000, .freq_end = 6000, .duration = 0.05f,
          .attack = 0.001f, .decay_power = 2.0f, .volume = 0.05f,
          .filter_start = 0.8f, .filter_end = 0.6f } } },
    [SFX_DENIED] = { .layer_count = 1, .layers = {
        { .wave = WAVE_SQUARE, .freq_start = 140, .freq_end = 130, .duration = 0.12f,
          .attack = 0.003f, .decay_power = 0.8f, .volume = 0.14f, .duty = 0.5f,
          .filter_start = 0.3f, .filter_end = 0.3f } } },
    /* ---- Neon Thicket's own sounds ---------------------------------------- */
    /* The shot: a triangle dropping fast (soft and glassy) with a quiet
     * square under it for a little bite. Heard constantly, so kept short. */
    [SFX_PRUNER_SHOT] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 2100, .freq_end = 700, .duration = 0.09f,
          .attack = 0.001f, .decay_power = 1.6f, .volume = 0.30f,
          .filter_start = 1.0f, .filter_end = 0.6f },
        { .wave = WAVE_SQUARE, .freq_start = 1050, .freq_end = 350, .duration = 0.06f,
          .attack = 0.001f, .decay_power = 2.0f, .volume = 0.08f, .duty = 0.25f,
          .filter_start = 0.5f, .filter_end = 0.3f } } },
    /* A bead popping: a sine chirping UP an octave, plus a tick of noise. */
    [SFX_SEGMENT_POP] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 740, .freq_end = 1480, .duration = 0.11f,
          .attack = 0.001f, .decay_power = 1.4f, .volume = 0.34f,
          .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_NOISE, .freq_start = 6000, .freq_end = 2500, .duration = 0.05f,
          .attack = 0.001f, .decay_power = 2.0f, .volume = 0.12f,
          .filter_start = 0.7f, .filter_end = 0.4f } } },
    /* A head: a deep thump, and four glass notes falling away over it. */
    [SFX_HEAD_BURST] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 200, .freq_end = 50, .duration = 0.42f,
          .attack = 0.002f, .decay_power = 1.3f, .volume = 0.5f,
          .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_TRIANGLE, .freq_start = 1568, .freq_end = 1568, .duration = 0.36f,
          .attack = 0.001f, .decay_power = 0.9f, .volume = 0.22f,
          .filter_start = 1.0f, .filter_end = 0.7f, .steps = 4, .step_ratio = 0.75f } } },
    /* A cut: two quick bright notes, a fifth apart. */
    [SFX_COIL_SPLIT] = { .layer_count = 1, .layers = {
        { .wave = WAVE_SQUARE, .freq_start = 784, .freq_end = 784, .duration = 0.11f,
          .attack = 0.001f, .decay_power = 1.0f, .volume = 0.14f, .duty = 0.25f,
          .filter_start = 0.6f, .filter_end = 0.5f, .steps = 2, .step_ratio = 1.5f } } },
    /* A Coil arriving: a low filtered saw sliding up, swelling in, over a sine an octave below. */
    [SFX_COIL_ENTER] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SAW, .freq_start = 73, .freq_end = 110, .duration = 0.9f,
          .attack = 0.2f, .decay_power = 0.8f, .volume = 0.2f,
          .filter_start = 0.12f, .filter_end = 0.3f },
        { .wave = WAVE_SINE, .freq_start = 55, .freq_end = 82, .duration = 0.9f,
          .attack = 0.2f, .decay_power = 0.8f, .volume = 0.25f,
          .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* A chip: a very short high sine (a glass "tink") with a breath of hiss. Quiet: it happens a lot. */
    [SFX_CRYSTAL_CHIP] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 2637, .freq_end = 2637, .duration = 0.08f,
          .attack = 0.001f, .decay_power = 2.2f, .volume = 0.2f,
          .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_NOISE, .freq_start = 9000, .freq_end = 6000, .duration = 0.03f,
          .attack = 0.001f, .decay_power = 2.0f, .volume = 0.06f,
          .filter_start = 0.8f, .filter_end = 0.6f } } },
    /* A crystal breaking: three falling glass notes in a hiss that closes. */
    [SFX_CRYSTAL_SHATTER] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 3136, .freq_end = 3136, .duration = 0.26f,
          .attack = 0.001f, .decay_power = 1.1f, .volume = 0.2f,
          .filter_start = 1.0f, .filter_end = 1.0f, .steps = 3, .step_ratio = 0.84f },
        { .wave = WAVE_NOISE, .freq_start = 9000, .freq_end = 1500, .duration = 0.3f,
          .attack = 0.001f, .decay_power = 1.5f, .volume = 0.16f,
          .filter_start = 0.8f, .filter_end = 0.2f } } },
    /* A crystal growing: three soft notes climbing. */
    [SFX_CRYSTAL_SPROUT] = { .layer_count = 1, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 392, .freq_end = 392, .duration = 0.24f,
          .attack = 0.004f, .decay_power = 0.8f, .volume = 0.18f,
          .filter_start = 1.0f, .filter_end = 0.8f, .steps = 3, .step_ratio = 1.26f } } },
    /* The dash: filtered noise that swells in fast and opens up (air
     * rushing past), with a sine gliding up an octave (the glint). Short:
     * it must not hide the sounds around it. */
    [SFX_DASH] = { .layer_count = 2, .layers = {
        { .wave = WAVE_NOISE, .freq_start = 2500, .freq_end = 6000, .duration = 0.18f,
          .attack = 0.02f, .decay_power = 1.2f, .volume = 0.14f,
          .filter_start = 0.2f, .filter_end = 0.6f },
        { .wave = WAVE_SINE, .freq_start = 660, .freq_end = 1320, .duration = 0.12f,
          .attack = 0.004f, .decay_power = 1.0f, .volume = 0.10f,
          .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* Lance ready: three triangle notes, each a fourth up (x1.335), with a
     * quiet sine two octaves higher for sparkle. Crystal, not metal. */
    [SFX_LANCE_READY] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 988, .freq_end = 988, .duration = 0.42f,
          .attack = 0.003f, .decay_power = 0.7f, .volume = 0.18f,
          .filter_start = 1.0f, .filter_end = 0.8f, .steps = 3, .step_ratio = 1.335f },
        { .wave = WAVE_SINE, .freq_start = 3952, .freq_end = 3952, .duration = 0.42f,
          .attack = 0.003f, .decay_power = 1.2f, .volume = 0.05f,
          .filter_start = 1.0f, .filter_end = 1.0f, .steps = 3, .step_ratio = 1.335f } } },
    /* The lance: a saw sliding UP a fifth with its filter closing (the beam
     * punching through), under a high sine falling an octave (the
     * crystals shattering along it). */
    [SFX_LANCE_FIRE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SAW, .freq_start = 220, .freq_end = 330, .duration = 0.5f,
          .attack = 0.003f, .decay_power = 0.9f, .volume = 0.26f,
          .filter_start = 0.9f, .filter_end = 0.2f },
        { .wave = WAVE_SINE, .freq_start = 1760, .freq_end = 880, .duration = 0.38f,
          .attack = 0.002f, .decay_power = 1.1f, .volume = 0.16f,
          .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* A lumen dimmed: two soft triangle notes falling a fourth (x0.75): a
     * small "oh no", quiet because it can happen often. */
    /* The Wyrm arrives: a low saw growl sliding up a fifth with its filter
     * opening (something big waking), over filtered noise like rubble. */
    [SFX_WYRM_ARRIVE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SAW, .freq_start = 55, .freq_end = 82, .duration = 1.4f,
          .attack = 0.25f, .decay_power = 1.0f, .volume = 0.34f,
          .filter_start = 0.08f, .filter_end = 0.45f },
        { .wave = WAVE_NOISE, .freq_start = 600, .freq_end = 150, .duration = 1.2f,
          .attack = 0.1f, .decay_power = 1.2f, .volume = 0.16f,
          .filter_start = 0.2f, .filter_end = 0.05f } } },
    /* A glance off its armour: a crystal clink lower and heavier than a chip
     * (a triangle bending UP, so it rings off), with a click of noise. */
    [SFX_WYRM_GLANCE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 1175, .freq_end = 1400, .duration = 0.16f,
          .attack = 0.001f, .decay_power = 2.0f, .volume = 0.22f,
          .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_NOISE, .freq_start = 7000, .freq_end = 4000, .duration = 0.03f,
          .attack = 0.001f, .decay_power = 2.0f, .volume = 0.08f,
          .filter_start = 0.8f, .filter_end = 0.6f } } },
    /* A core breaks: a deep sine thump under four falling chime notes
     * (a fourth down each): the weak point shattering. */
    [SFX_WYRM_CORE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 170, .freq_end = 45, .duration = 0.5f,
          .attack = 0.002f, .decay_power = 1.2f, .volume = 0.5f,
          .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_TRIANGLE, .freq_start = 2093, .freq_end = 2093, .duration = 0.4f,
          .attack = 0.001f, .decay_power = 0.9f, .volume = 0.2f,
          .filter_start = 1.0f, .filter_end = 0.7f, .steps = 4, .step_ratio = 0.75f } } },
    /* A phase: two notes a fifth apart, twice, square over a saw sweep:
     * a call, telling you it changed. */
    [SFX_WYRM_PHASE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SQUARE, .freq_start = 330, .freq_end = 330, .duration = 0.6f,
          .attack = 0.004f, .decay_power = 0.6f, .volume = 0.16f, .duty = 0.5f,
          .filter_start = 0.4f, .filter_end = 0.4f, .steps = 4, .step_ratio = 1.5f },
        { .wave = WAVE_SAW, .freq_start = 110, .freq_end = 220, .duration = 0.6f,
          .attack = 0.05f, .decay_power = 1.0f, .volume = 0.16f,
          .filter_start = 0.1f, .filter_end = 0.4f } } },
    /* Beaten: a long falling sine boom under a rising five-note arpeggio
     * (major thirds): a big end that turns bright. */
    [SFX_WYRM_DEFEAT] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 130, .freq_end = 30, .duration = 1.6f,
          .attack = 0.002f, .decay_power = 1.0f, .volume = 0.55f,
          .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_TRIANGLE, .freq_start = 523, .freq_end = 523, .duration = 1.0f,
          .attack = 0.003f, .decay_power = 0.6f, .volume = 0.22f,
          .filter_start = 1.0f, .filter_end = 0.8f, .steps = 5, .step_ratio = 1.26f } } },
    /* The Harvest Run: a quick bright run up (whole tones) with a sparkle
     * an octave higher. */
    [SFX_HARVEST_RUN] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 659, .freq_end = 659, .duration = 0.5f,
          .attack = 0.003f, .decay_power = 0.6f, .volume = 0.22f,
          .filter_start = 1.0f, .filter_end = 0.9f, .steps = 6, .step_ratio = 1.122f },
        { .wave = WAVE_SINE, .freq_start = 2637, .freq_end = 2637, .duration = 0.5f,
          .attack = 0.003f, .decay_power = 1.0f, .volume = 0.06f,
          .filter_start = 1.0f, .filter_end = 1.0f, .steps = 6, .step_ratio = 1.122f } } },
    /* It ends: the same run falling, softer. */
    [SFX_HARVEST_END] = { .layer_count = 1, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 1318, .freq_end = 1318, .duration = 0.6f,
          .attack = 0.003f, .decay_power = 0.7f, .volume = 0.18f,
          .filter_start = 0.9f, .filter_end = 0.6f, .steps = 6, .step_ratio = 0.891f } } },
    /* A moth arrives: a soft sine fluttering up and down (eight quick steps
     * alternating up and back), over a whisper of high noise: wings. */
    [SFX_MOTH_ARRIVE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 880, .freq_end = 1100, .duration = 0.45f,
          .attack = 0.05f, .decay_power = 1.0f, .volume = 0.10f,
          .filter_start = 1.0f, .filter_end = 1.0f, .steps = 8, .step_ratio = 1.06f },
        { .wave = WAVE_NOISE, .freq_start = 9000, .freq_end = 6000, .duration = 0.4f,
          .attack = 0.08f, .decay_power = 1.2f, .volume = 0.05f,
          .filter_start = 0.3f, .filter_end = 0.2f } } },
    /* It eats: a tiny crunch: a short noise burst and a low triangle tick.
     * Quiet: it happens a lot. */
    [SFX_MOTH_EAT] = { .layer_count = 2, .layers = {
        { .wave = WAVE_NOISE, .freq_start = 3000, .freq_end = 1500, .duration = 0.05f,
          .attack = 0.001f, .decay_power = 1.8f, .volume = 0.07f,
          .filter_start = 0.4f, .filter_end = 0.3f },
        { .wave = WAVE_TRIANGLE, .freq_start = 600, .freq_end = 420, .duration = 0.06f,
          .attack = 0.001f, .decay_power = 1.5f, .volume = 0.08f,
          .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* Shot: a bright rising pop and three falling sparkle notes. */
    [SFX_MOTH_SHOT] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 500, .freq_end = 1400, .duration = 0.12f,
          .attack = 0.001f, .decay_power = 1.4f, .volume = 0.26f,
          .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_TRIANGLE, .freq_start = 2637, .freq_end = 2637, .duration = 0.3f,
          .attack = 0.002f, .decay_power = 1.0f, .volume = 0.12f,
          .filter_start = 1.0f, .filter_end = 0.8f, .steps = 3, .step_ratio = 0.8f } } },
    /* A Sower: filtered noise swelling in and out like a breath of air, a
     * high sine glinting down over it. */
    [SFX_SOWER_ARRIVE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_NOISE, .freq_start = 2000, .freq_end = 4000, .duration = 0.6f,
          .attack = 0.2f, .decay_power = 1.0f, .volume = 0.08f,
          .filter_start = 0.15f, .filter_end = 0.3f },
        { .wave = WAVE_SINE, .freq_start = 1760, .freq_end = 1320, .duration = 0.4f,
          .attack = 0.05f, .decay_power = 1.0f, .volume = 0.07f,
          .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* A seed falls: one short triangle "pip" bending down. Quiet. */
    [SFX_SEED_DROP] = { .layer_count = 1, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 1400, .freq_end = 900, .duration = 0.08f,
          .attack = 0.001f, .decay_power = 1.5f, .volume = 0.10f,
          .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* A seed shot: a bright snap, square up a fifth, and a click. */
    [SFX_SEED_SHOT] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SQUARE, .freq_start = 988, .freq_end = 988, .duration = 0.12f,
          .attack = 0.001f, .decay_power = 1.2f, .volume = 0.12f, .duty = 0.25f,
          .filter_start = 0.6f, .filter_end = 0.5f, .steps = 2, .step_ratio = 1.5f },
        { .wave = WAVE_NOISE, .freq_start = 8000, .freq_end = 5000, .duration = 0.03f,
          .attack = 0.001f, .decay_power = 2.0f, .volume = 0.06f,
          .filter_start = 0.8f, .filter_end = 0.6f } } },
    /* A Wisp: a sine wavering up and down by small steps (an eerie whistle)
     * over a low detuned saw hum. */
    [SFX_WISP_ARRIVE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 740, .freq_end = 700, .duration = 0.9f,
          .attack = 0.15f, .decay_power = 1.0f, .volume = 0.12f,
          .filter_start = 1.0f, .filter_end = 1.0f, .steps = 6, .step_ratio = 0.97f },
        { .wave = WAVE_SAW, .freq_start = 98, .freq_end = 92, .duration = 0.9f,
          .attack = 0.2f, .decay_power = 1.0f, .volume = 0.10f,
          .filter_start = 0.12f, .filter_end = 0.08f } } },
    /* Infection: two notes a semitone apart, the second sliding flat: sour. */
    [SFX_BLIGHT_SPREAD] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 466, .freq_end = 440, .duration = 0.3f,
          .attack = 0.01f, .decay_power = 1.0f, .volume = 0.12f,
          .filter_start = 0.7f, .filter_end = 0.4f },
        { .wave = WAVE_SQUARE, .freq_start = 494, .freq_end = 430, .duration = 0.3f,
          .attack = 0.01f, .decay_power = 1.2f, .volume = 0.06f, .duty = 0.3f,
          .filter_start = 0.3f, .filter_end = 0.2f } } },
    /* Cleansed: three clear rising notes (fourths) with a sparkle. */
    [SFX_BLIGHT_CLEANSED] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 784, .freq_end = 784, .duration = 0.3f,
          .attack = 0.002f, .decay_power = 0.8f, .volume = 0.16f,
          .filter_start = 1.0f, .filter_end = 0.9f, .steps = 3, .step_ratio = 1.335f },
        { .wave = WAVE_SINE, .freq_start = 3136, .freq_end = 3136, .duration = 0.3f,
          .attack = 0.002f, .decay_power = 1.2f, .volume = 0.05f,
          .filter_start = 1.0f, .filter_end = 1.0f, .steps = 3, .step_ratio = 1.335f } } },
    /* A Weaver lands: a quick run of sine steps spinning upwards, over a soft saw. */
    [SFX_WEAVER_ARRIVE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 660, .freq_end = 660, .duration = 0.45f,
          .attack = 0.01f, .decay_power = 0.9f, .volume = 0.12f,
          .filter_start = 1.0f, .filter_end = 1.0f, .steps = 8, .step_ratio = 1.09f },
        { .wave = WAVE_SAW, .freq_start = 220, .freq_end = 330, .duration = 0.45f,
          .attack = 0.05f, .decay_power = 1.0f, .volume = 0.07f,
          .filter_start = 0.15f, .filter_end = 0.35f } } },
    /* A thread spun: a fast rising zip. */
    [SFX_THREAD_SPIN] = { .layer_count = 1, .layers = {
        { .wave = WAVE_SAW, .freq_start = 400, .freq_end = 1800, .duration = 0.25f,
          .attack = 0.005f, .decay_power = 1.0f, .volume = 0.10f,
          .filter_start = 0.3f, .filter_end = 0.7f } } },
    /* A thread cut: a high triangle twang falling away, and a snap. */
    [SFX_THREAD_CUT] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 1760, .freq_end = 880, .duration = 0.35f,
          .attack = 0.001f, .decay_power = 1.3f, .volume = 0.16f,
          .filter_start = 1.0f, .filter_end = 0.8f },
        { .wave = WAVE_NOISE, .freq_start = 9000, .freq_end = 6000, .duration = 0.025f,
          .attack = 0.001f, .decay_power = 2.0f, .volume = 0.08f,
          .filter_start = 0.9f, .filter_end = 0.7f } } },
    [SFX_LUMEN_DIM] = { .layer_count = 1, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 1046, .freq_end = 1046, .duration = 0.28f,
          .attack = 0.003f, .decay_power = 0.9f, .volume = 0.12f,
          .filter_start = 0.6f, .filter_end = 0.3f, .steps = 2, .step_ratio = 0.75f } } },
};

/* A tiny "xorshift" random number generator for the noise waveform. A fixed
 * starting value means every run generates exactly the same sounds. */
static Uint32 noise_next(Uint32 *state)
{
    Uint32 x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

/* Renders one layer and ADDS it into 'out' (which holds 'count' samples). */
static void render_layer(const Layer *L, int sample_rate, float *out, int count)
{
    Uint32 rng   = 0x9E3779B9u;
    float  phase = 0.0f;        /* position in the current cycle, 0..1 */
    float  noise = 0.0f;        /* current held noise value */
    float  lp    = 0.0f;        /* low-pass filter memory (its last output) */
    int    n     = (int)(L->duration * (float)sample_rate);
    if (n > count) n = count;

    for (int i = 0; i < n; i++) {
        float t = (float)i / (float)n;   /* 0..1 through the layer */

        /* Pitch: exponential slide, optionally stepped into notes. */
        float freq = L->freq_start * SDL_powf(L->freq_end / L->freq_start, t);
        if (L->steps > 1) {
            int step = (int)(t * (float)L->steps);
            freq = L->freq_start * SDL_powf(L->step_ratio, (float)step);
        }

        /* Advance the oscillator. 'phase' counts cycles; we only keep the
         * fractional part, so it always stays within 0..1. */
        float prev_phase = phase;
        phase += freq / (float)sample_rate;
        phase -= SDL_floorf(phase);

        float s = 0.0f;
        switch (L->wave) {
        case WAVE_SQUARE:   s = (phase < L->duty) ? 1.0f : -1.0f;           break;
        case WAVE_SAW:      s = 2.0f * phase - 1.0f;                        break;
        case WAVE_TRIANGLE: s = 1.0f - 4.0f * SDL_fabsf(phase - 0.5f);      break;
        case WAVE_SINE:     s = SDL_sinf(phase * 2.0f * SDL_PI_F);          break;
        case WAVE_NOISE:
            /* Pick a new random value once per cycle ("sample and hold"):
             * higher frequency = hissier, lower = rumblier. */
            if (phase < prev_phase) {
                noise = (float)(noise_next(&rng) & 0xFFFF) / 32767.5f - 1.0f;
            }
            s = noise;
            break;
        }

        /* One-pole low-pass filter: move only part of the way towards the
         * new sample each step, which smooths out the harsh high tones. */
        float k = L->filter_start + (L->filter_end - L->filter_start) * t;
        lp += k * (s - lp);

        /* Volume envelope: quick fade-in, then the decay curve. */
        float tsec = (float)i / (float)sample_rate;
        float env  = SDL_powf(1.0f - t, L->decay_power);
        if (L->attack > 0.0f && tsec < L->attack) {
            env *= tsec / L->attack;
        }
        out[i] += lp * env * L->volume;
    }
}

bool sfx_generate(SfxId id, int sample_rate, float **out_samples, int *out_count)
{
    const SfxDef *def = SFX_DEFS[id].layer_count > 0 ? &SFX_DEFS[id] : &SFX_DEFS_M12[id];

    /* The sound is as long as its longest layer. */
    float longest = 0.0f;
    for (int l = 0; l < def->layer_count; l++) {
        longest = SDL_max(longest, def->layers[l].duration);
    }
    int count = (int)(longest * (float)sample_rate);
    if (count <= 0) {
        return false;
    }

    /* SDL_calloc allocates 'count' floats and sets every byte to zero, so
     * the layers can simply be ADDED in. This runs at start-up only, never
     * during gameplay. */
    float *samples = SDL_calloc((size_t)count, sizeof *samples);
    if (samples == NULL) {
        return false;
    }
    for (int l = 0; l < def->layer_count; l++) {
        render_layer(&def->layers[l], sample_rate, samples, count);
    }
    /* Make sure layers adding up can never go past full scale. */
    for (int i = 0; i < count; i++) {
        samples[i] = SDL_clamp(samples[i], -1.0f, 1.0f);
    }

    *out_samples = samples;   /* hand ownership to the caller */
    *out_count   = count;
    return true;
}

const char *sfx_name(SfxId id)
{
    static const char *const NAMES[SFX_COUNT] = {
        [SFX_ENEMY_EXPLODE]  = "enemy_explode",
        [SFX_PLAYER_EXPLODE] = "player_explode",
        [SFX_WAVE_START]     = "wave_start",
        [SFX_WAVE_CLEAR]     = "wave_clear",
        [SFX_MENU_MOVE]      = "menu_move",
        [SFX_MENU_SELECT]    = "menu_select",
        [SFX_ACHIEVEMENT]    = "achievement",
        [SFX_BLAST]          = "blast",
        [SFX_BOSS_ALARM]     = "boss_alarm",
        [SFX_PICKUP_DROP]    = "pickup_drop",
        [SFX_POWERUP]        = "powerup",
        [SFX_POWER_DOWN]     = "power_down",
        [SFX_SPECIAL_USE]    = "special_use",
        [SFX_SMART_BOMB]     = "smart_bomb",
        [SFX_SHIELD_BREAK]   = "shield_break",
        [SFX_DENIED]         = "denied",
        [SFX_COMBO_UP]       = "combo_up",
        [SFX_EXTRA_LIFE]     = "extra_life",
        [SFX_MEDAL]          = "medal",
        [SFX_PRUNER_SHOT]    = "pruner_shot",
        [SFX_SEGMENT_POP]    = "segment_pop",
        [SFX_HEAD_BURST]     = "head_burst",
        [SFX_COIL_SPLIT]     = "coil_split",
        [SFX_COIL_ENTER]     = "coil_enter",
        [SFX_CRYSTAL_CHIP]   = "crystal_chip",
        [SFX_CRYSTAL_SHATTER] = "crystal_shatter",
        [SFX_CRYSTAL_SPROUT] = "crystal_sprout",
        [SFX_DASH]           = "dash",
        [SFX_LANCE_READY]    = "lance_ready",
        [SFX_LANCE_FIRE]     = "lance_fire",
        [SFX_LUMEN_DIM]      = "lumen_dim",
        [SFX_WYRM_ARRIVE]    = "wyrm_arrive",
        [SFX_WYRM_GLANCE]    = "wyrm_glance",
        [SFX_WYRM_CORE]      = "wyrm_core",
        [SFX_WYRM_PHASE]     = "wyrm_phase",
        [SFX_WYRM_DEFEAT]    = "wyrm_defeat",
        [SFX_HARVEST_RUN]    = "harvest_run",
        [SFX_HARVEST_END]    = "harvest_end",
        [SFX_MOTH_ARRIVE]    = "moth_arrive",
        [SFX_MOTH_EAT]       = "moth_eat",
        [SFX_MOTH_SHOT]      = "moth_shot",
        [SFX_SOWER_ARRIVE]   = "sower_arrive",
        [SFX_SEED_DROP]      = "seed_drop",
        [SFX_SEED_SHOT]      = "seed_shot",
        [SFX_WISP_ARRIVE]    = "wisp_arrive",
        [SFX_BLIGHT_SPREAD]  = "blight_spread",
        [SFX_BLIGHT_CLEANSED] = "blight_cleansed",
        [SFX_WEAVER_ARRIVE]  = "weaver_arrive",
        [SFX_THREAD_SPIN]    = "thread_spin",
        [SFX_THREAD_CUT]     = "thread_cut",
    };
    if (id < 0 || id >= SFX_COUNT) return "unknown";
    return NAMES[id] != NULL ? NAMES[id] : sfx_m12_name(id);   /* the M12 sounds' names are with their designs */
}

bool sfx_important(SfxId id)
{
    switch (id) {
    case SFX_SMART_BOMB: case SFX_PLAYER_EXPLODE: case SFX_EXTRA_LIFE: case SFX_ACHIEVEMENT:
    case SFX_WYRM_ARRIVE: case SFX_WYRM_DEFEAT: case SFX_MATRIARCH_ARRIVE: case SFX_LANTERN_ARRIVE:
    case SFX_TANGLE_ARRIVE: case SFX_HEART_ARRIVE: case SFX_VICTORY:
        return true;
    default:
        return false;
    }
}
