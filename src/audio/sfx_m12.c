/* =============================================================================
 * audio/sfx_m12.c: the sound pass's synth designs (M12, 2026-11-28)
 *
 * Own voices for the things that borrowed another sound (TECH_DEBT TD-011 to
 * TD-014): the mirror, an Armoured plate, each special, Elites, the four new
 * guardians' arrivals and attacks, the modifiers and the victory. The data
 * types and what a layer means are in sfx_internal.h and sfx.c.
 *
 * Each sound was designed as numbers, checked by the audio tests (finite, in
 * range, not silent) and then listened to in the game and approved by the
 * author. To hear one on its own, dump them with `neon_sfx_dump`; change the
 * numbers freely.
 * ============================================================================= */

#include <stddef.h>   /* NULL */
#include "audio/sfx_internal.h"

const SfxDef SFX_DEFS_M12[SFX_COUNT] = {
    /* a bright high ping with a glint on top */
    [SFX_MIRROR_PING] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 2637, .freq_end = 3520, .duration = 0.28f, .attack = 0.001f, .decay_power = 2.0f, .volume = 0.2f, .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_TRIANGLE, .freq_start = 1318, .freq_end = 1760, .duration = 0.18f, .attack = 0.001f, .decay_power = 2.2f, .volume = 0.12f, .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* a dull crystal knock with a click: the plate took it */
    [SFX_PLATE_KNOCK] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 330, .freq_end = 200, .duration = 0.16f, .attack = 0.001f, .decay_power = 2.5f, .volume = 0.35f, .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_NOISE, .freq_start = 3000, .freq_end = 900, .duration = 0.04f, .attack = 0.001f, .decay_power = 2.0f, .volume = 0.15f, .filter_start = 0.6f, .filter_end = 0.4f } } },
    /* a rising shimmer: the crystals change kind */
    [SFX_FIELD_SHIFT] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 300, .freq_end = 1200, .duration = 0.7f, .attack = 0.1f, .decay_power = 0.8f, .volume = 0.22f, .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_TRIANGLE, .freq_start = 600, .freq_end = 2400, .duration = 0.7f, .attack = 0.15f, .decay_power = 1.0f, .volume = 0.1f, .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* an angry rising warble */
    [SFX_FRENZY] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SAW, .freq_start = 300, .freq_end = 300, .duration = 0.35f, .attack = 0.005f, .decay_power = 1.0f, .volume = 0.16f, .filter_start = 0.4f, .filter_end = 0.4f, .steps = 3, .step_ratio = 1.19f },
        { .wave = WAVE_SQUARE, .freq_start = 150, .freq_end = 260, .duration = 0.35f, .attack = 0.005f, .decay_power = 1.0f, .volume = 0.1f, .filter_start = 0.3f, .filter_end = 0.3f, .duty = 0.25f } } },
    /* a long sweeping whoosh over a falling boom */
    [SFX_SPECIAL_PRUNE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_NOISE, .freq_start = 4000, .freq_end = 300, .duration = 0.9f, .attack = 0.02f, .decay_power = 1.1f, .volume = 0.35f, .filter_start = 0.7f, .filter_end = 0.1f },
        { .wave = WAVE_SINE, .freq_start = 600, .freq_end = 60, .duration = 0.8f, .attack = 0.002f, .decay_power = 1.2f, .volume = 0.35f, .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* a low thunk and a small chime: planted */
    [SFX_SPECIAL_MINE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 200, .freq_end = 70, .duration = 0.18f, .attack = 0.001f, .decay_power = 1.5f, .volume = 0.45f, .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_TRIANGLE, .freq_start = 880, .freq_end = 880, .duration = 0.12f, .attack = 0.002f, .decay_power = 1.0f, .volume = 0.15f, .filter_start = 1.0f, .filter_end = 1.0f, .steps = 2, .step_ratio = 0.75f } } },
    /* a glassy sweep falling as time freezes */
    [SFX_SPECIAL_STASIS] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 1760, .freq_end = 220, .duration = 1.0f, .attack = 0.01f, .decay_power = 0.7f, .volume = 0.22f, .filter_start = 1.0f, .filter_end = 0.3f },
        { .wave = WAVE_SINE, .freq_start = 880, .freq_end = 110, .duration = 1.0f, .attack = 0.05f, .decay_power = 1.0f, .volume = 0.15f, .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* a flash of noise over a falling ring */
    [SFX_SPECIAL_BURST] = { .layer_count = 2, .layers = {
        { .wave = WAVE_NOISE, .freq_start = 6000, .freq_end = 400, .duration = 0.6f, .attack = 0.001f, .decay_power = 1.6f, .volume = 0.4f, .filter_start = 0.9f, .filter_end = 0.2f },
        { .wave = WAVE_SINE, .freq_start = 1200, .freq_end = 200, .duration = 0.5f, .attack = 0.001f, .decay_power = 1.2f, .volume = 0.3f, .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* a rising hum that locks on */
    [SFX_SPECIAL_DRONE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 220, .freq_end = 660, .duration = 0.5f, .attack = 0.08f, .decay_power = 0.6f, .volume = 0.25f, .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_SQUARE, .freq_start = 440, .freq_end = 1320, .duration = 0.5f, .attack = 0.08f, .decay_power = 1.0f, .volume = 0.08f, .filter_start = 0.4f, .filter_end = 0.4f, .duty = 0.25f } } },
    /* a low brassy two-note horn */
    [SFX_ELITE_ARRIVE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SAW, .freq_start = 110, .freq_end = 110, .duration = 0.6f, .attack = 0.08f, .decay_power = 0.8f, .volume = 0.25f, .filter_start = 0.2f, .filter_end = 0.4f, .steps = 2, .step_ratio = 1.5f },
        { .wave = WAVE_SQUARE, .freq_start = 55, .freq_end = 55, .duration = 0.6f, .attack = 0.05f, .decay_power = 1.0f, .volume = 0.15f, .filter_start = 0.2f, .filter_end = 0.2f, .duty = 0.5f, .steps = 2, .step_ratio = 1.5f } } },
    /* a heavy clank */
    [SFX_ELITE_HIT] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 220, .freq_end = 140, .duration = 0.12f, .attack = 0.001f, .decay_power = 2.5f, .volume = 0.4f, .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_NOISE, .freq_start = 2500, .freq_end = 800, .duration = 0.05f, .attack = 0.001f, .decay_power = 2.0f, .volume = 0.2f, .filter_start = 0.5f, .filter_end = 0.4f } } },
    /* a soft rising chord */
    [SFX_UPGRADE_OFFER] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 523, .freq_end = 523, .duration = 0.6f, .attack = 0.01f, .decay_power = 0.6f, .volume = 0.25f, .filter_start = 1.0f, .filter_end = 1.0f, .steps = 3, .step_ratio = 1.26f },
        { .wave = WAVE_SINE, .freq_start = 262, .freq_end = 262, .duration = 0.6f, .attack = 0.01f, .decay_power = 0.8f, .volume = 0.2f, .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* a warm pad swelling open */
    [SFX_MATRIARCH_ARRIVE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 110, .freq_end = 220, .duration = 1.2f, .attack = 0.4f, .decay_power = 0.7f, .volume = 0.35f, .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_TRIANGLE, .freq_start = 330, .freq_end = 330, .duration = 1.0f, .attack = 0.3f, .decay_power = 0.8f, .volume = 0.15f, .filter_start = 1.0f, .filter_end = 1.0f, .steps = 3, .step_ratio = 1.2f } } },
    /* a long sonar ping over a deep drone */
    [SFX_LANTERN_ARRIVE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 880, .freq_end = 880, .duration = 1.4f, .attack = 0.005f, .decay_power = 1.3f, .volume = 0.3f, .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_SINE, .freq_start = 110, .freq_end = 82, .duration = 1.4f, .attack = 0.3f, .decay_power = 1.0f, .volume = 0.3f, .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* a creaking, rustling growl */
    [SFX_TANGLE_ARRIVE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SAW, .freq_start = 80, .freq_end = 55, .duration = 1.0f, .attack = 0.2f, .decay_power = 0.9f, .volume = 0.3f, .filter_start = 0.12f, .filter_end = 0.3f },
        { .wave = WAVE_NOISE, .freq_start = 600, .freq_end = 200, .duration = 1.0f, .attack = 0.3f, .decay_power = 1.0f, .volume = 0.15f, .filter_start = 0.15f, .filter_end = 0.15f } } },
    /* two slow heartbeats */
    [SFX_HEART_ARRIVE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 70, .freq_end = 45, .duration = 0.25f, .attack = 0.001f, .decay_power = 1.5f, .volume = 0.6f, .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_SINE, .freq_start = 55, .freq_end = 35, .duration = 0.5f, .attack = 0.15f, .decay_power = 1.0f, .volume = 0.5f, .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* a ring and a thump */
    [SFX_GUARD_HIT] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 700, .freq_end = 350, .duration = 0.15f, .attack = 0.001f, .decay_power = 2.0f, .volume = 0.3f, .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_SINE, .freq_start = 120, .freq_end = 60, .duration = 0.2f, .attack = 0.001f, .decay_power = 1.5f, .volume = 0.4f, .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* a rising three-note call */
    [SFX_GUARD_OPEN] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 440, .freq_end = 440, .duration = 0.3f, .attack = 0.01f, .decay_power = 0.8f, .volume = 0.25f, .filter_start = 1.0f, .filter_end = 1.0f, .steps = 3, .step_ratio = 1.26f },
        { .wave = WAVE_SINE, .freq_start = 220, .freq_end = 220, .duration = 0.3f, .attack = 0.01f, .decay_power = 1.0f, .volume = 0.15f, .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* a falling pair and a soft shut */
    [SFX_GUARD_CLOSE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 880, .freq_end = 880, .duration = 0.25f, .attack = 0.005f, .decay_power = 1.2f, .volume = 0.22f, .filter_start = 1.0f, .filter_end = 1.0f, .steps = 2, .step_ratio = 0.7f },
        { .wave = WAVE_NOISE, .freq_start = 1500, .freq_end = 300, .duration = 0.15f, .attack = 0.001f, .decay_power = 1.5f, .volume = 0.1f, .filter_start = 0.3f, .filter_end = 0.2f } } },
    /* a spitting whoosh */
    [SFX_GUARD_VOLLEY] = { .layer_count = 2, .layers = {
        { .wave = WAVE_NOISE, .freq_start = 3000, .freq_end = 1000, .duration = 0.3f, .attack = 0.01f, .decay_power = 1.2f, .volume = 0.25f, .filter_start = 0.5f, .filter_end = 0.4f },
        { .wave = WAVE_SQUARE, .freq_start = 500, .freq_end = 900, .duration = 0.25f, .attack = 0.005f, .decay_power = 1.0f, .volume = 0.1f, .filter_start = 0.4f, .filter_end = 0.4f, .duty = 0.25f } } },
    /* a rising sonar: the pull is coming */
    [SFX_GUARD_WARN] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 440, .freq_end = 880, .duration = 0.9f, .attack = 0.05f, .decay_power = 0.5f, .volume = 0.25f, .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_TRIANGLE, .freq_start = 330, .freq_end = 660, .duration = 0.9f, .attack = 0.05f, .decay_power = 0.6f, .volume = 0.12f, .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* a deep rumble */
    [SFX_GUARD_PULL] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 90, .freq_end = 35, .duration = 1.0f, .attack = 0.02f, .decay_power = 1.1f, .volume = 0.55f, .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_NOISE, .freq_start = 800, .freq_end = 150, .duration = 1.0f, .attack = 0.02f, .decay_power = 1.0f, .volume = 0.25f, .filter_start = 0.2f, .filter_end = 0.1f } } },
    /* a creak */
    [SFX_GUARD_VINE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SAW, .freq_start = 150, .freq_end = 90, .duration = 0.5f, .attack = 0.05f, .decay_power = 1.0f, .volume = 0.2f, .filter_start = 0.15f, .filter_end = 0.3f },
        { .wave = WAVE_NOISE, .freq_start = 500, .freq_end = 300, .duration = 0.5f, .attack = 0.05f, .decay_power = 1.0f, .volume = 0.1f, .filter_start = 0.2f, .filter_end = 0.2f } } },
    /* a deep beat */
    [SFX_GUARD_PULSE] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 60, .freq_end = 40, .duration = 0.35f, .attack = 0.001f, .decay_power = 1.3f, .volume = 0.6f, .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_SINE, .freq_start = 600, .freq_end = 200, .duration = 0.25f, .attack = 0.001f, .decay_power = 1.5f, .volume = 0.1f, .filter_start = 1.0f, .filter_end = 1.0f } } },
    /* a two-tone fanfare */
    [SFX_MODIFIER] = { .layer_count = 2, .layers = {
        { .wave = WAVE_TRIANGLE, .freq_start = 330, .freq_end = 330, .duration = 0.5f, .attack = 0.01f, .decay_power = 0.7f, .volume = 0.25f, .filter_start = 1.0f, .filter_end = 1.0f, .steps = 2, .step_ratio = 1.335f },
        { .wave = WAVE_SQUARE, .freq_start = 165, .freq_end = 165, .duration = 0.5f, .attack = 0.01f, .decay_power = 1.0f, .volume = 0.1f, .filter_start = 0.3f, .filter_end = 0.3f, .duty = 0.5f, .steps = 2, .step_ratio = 1.335f } } },
    /* a long rising run: the thicket is quiet */
    [SFX_VICTORY] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SQUARE, .freq_start = 392, .freq_end = 392, .duration = 1.4f, .attack = 0.003f, .decay_power = 0.5f, .volume = 0.17f, .filter_start = 0.5f, .filter_end = 0.35f, .duty = 0.25f, .steps = 6, .step_ratio = 1.122f },
        { .wave = WAVE_TRIANGLE, .freq_start = 196, .freq_end = 196, .duration = 1.4f, .attack = 0.003f, .decay_power = 0.7f, .volume = 0.25f, .filter_start = 1.0f, .filter_end = 1.0f, .steps = 6, .step_ratio = 1.122f } } },
    /* a big rising sweep over a rising chord */
    [SFX_SURGE_ON] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 200, .freq_end = 1600, .duration = 0.5f, .attack = 0.02f, .decay_power = 0.7f, .volume = 0.3f, .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_TRIANGLE, .freq_start = 400, .freq_end = 400, .duration = 0.5f, .attack = 0.01f, .decay_power = 0.6f, .volume = 0.2f, .filter_start = 1.0f, .filter_end = 1.0f, .steps = 4, .step_ratio = 1.26f } } },
    /* a crackle of lightning */
    [SFX_SPECIAL_ARC] = { .layer_count = 2, .layers = {
        { .wave = WAVE_NOISE, .freq_start = 8000, .freq_end = 2000, .duration = 0.3f, .attack = 0.001f, .decay_power = 1.5f, .volume = 0.3f, .filter_start = 0.9f, .filter_end = 0.5f },
        { .wave = WAVE_SAW, .freq_start = 1800, .freq_end = 200, .duration = 0.25f, .attack = 0.001f, .decay_power = 1.8f, .volume = 0.15f, .filter_start = 0.5f, .filter_end = 0.3f } } },
    /* a rising bell-like hum */
    [SFX_SPECIAL_SHIELD] = { .layer_count = 2, .layers = {
        { .wave = WAVE_SINE, .freq_start = 500, .freq_end = 900, .duration = 0.4f, .attack = 0.02f, .decay_power = 0.8f, .volume = 0.25f, .filter_start = 1.0f, .filter_end = 1.0f },
        { .wave = WAVE_TRIANGLE, .freq_start = 1000, .freq_end = 1000, .duration = 0.3f, .attack = 0.005f, .decay_power = 1.0f, .volume = 0.12f, .filter_start = 1.0f, .filter_end = 1.0f, .steps = 2, .step_ratio = 1.5f } } },
};

const char *sfx_m12_name(SfxId id)
{
    static const char *const NAMES[SFX_COUNT] = {
        [SFX_MIRROR_PING] = "mirror_ping",
        [SFX_PLATE_KNOCK] = "plate_knock",
        [SFX_FIELD_SHIFT] = "field_shift",
        [SFX_FRENZY] = "frenzy",
        [SFX_SPECIAL_PRUNE] = "special_prune",
        [SFX_SPECIAL_MINE] = "special_mine",
        [SFX_SPECIAL_STASIS] = "special_stasis",
        [SFX_SPECIAL_BURST] = "special_burst",
        [SFX_SPECIAL_DRONE] = "special_drone",
        [SFX_ELITE_ARRIVE] = "elite_arrive",
        [SFX_ELITE_HIT] = "elite_hit",
        [SFX_UPGRADE_OFFER] = "upgrade_offer",
        [SFX_MATRIARCH_ARRIVE] = "matriarch_arrive",
        [SFX_LANTERN_ARRIVE] = "lantern_arrive",
        [SFX_TANGLE_ARRIVE] = "tangle_arrive",
        [SFX_HEART_ARRIVE] = "heart_arrive",
        [SFX_GUARD_HIT] = "guard_hit",
        [SFX_GUARD_OPEN] = "guard_open",
        [SFX_GUARD_CLOSE] = "guard_close",
        [SFX_GUARD_VOLLEY] = "guard_volley",
        [SFX_GUARD_WARN] = "guard_warn",
        [SFX_GUARD_PULL] = "guard_pull",
        [SFX_GUARD_VINE] = "guard_vine",
        [SFX_GUARD_PULSE] = "guard_pulse",
        [SFX_MODIFIER] = "modifier",
        [SFX_VICTORY] = "victory",
        [SFX_SURGE_ON] = "surge_on",
        [SFX_SPECIAL_ARC] = "special_arc",
        [SFX_SPECIAL_SHIELD] = "special_shield",
    };
    return (id >= 0 && id < SFX_COUNT && NAMES[id] != NULL) ? NAMES[id] : "unknown";
}
