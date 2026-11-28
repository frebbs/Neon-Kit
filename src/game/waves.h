/* =============================================================================
 * game/waves.h: what a wave IS (WaveDef), the hand-made Classic waves, and
 * the names of the grove modifiers (M10)
 *
 * A WaveDef describes one wave completely: which Coils come (how long, of
 * which type, from which side, when), how fast they are, which creatures
 * may come and how often, the palette, and the guardian if it is a guardian
 * wave. The rules (world_waves.c) only ever see a WaveDef. They don't care
 * where it came from:
 *
 *     data/groves/classic.txt --baked into the build--> WaveSet --+
 *                                                                 +--> WaveDef --> World
 *     seed + wave number -------- the generator (world_waves.c) --+
 *
 * CLASSIC is data: data/groves/classic.txt, a text file anyone can edit.
 * The build checks it and bakes it in (tools/bake_waves.py, the same idea
 * as data/tuning.cfg: a typo stops the build), so the game, the tests and
 * a Release build all play the same waves and need no file at run time. A
 * Debug build re-reads the file with F7 (waves_classic_load_file), which is
 * why this file has a parser of its own; a test checks that the baker and
 * this parser agree on the real file.
 *
 * THE FILE, line by line ('#' starts a comment):
 *
 *     grove glasswood                     <- the five groves, in the game's order
 *     wave coils=10L                      <- one Coil, 10 segments, from the left
 *     wave coils=12L,6aR@3.5  speed=1.1   <- then an Armoured 6 from the right at 3.5 s; 10% faster
 *     wave coils=12L,6R  creatures=moth,sower:2   <- only moths and Sowers, Sowers twice as often
 *     guardian wyrm                       <- the grove's last line: its guardian wave
 *
 *   A Coil is  LENGTH [TYPE] SIDE [@SECONDS]:  TYPE is a (Armoured), p
 *   (Phase), r (Root) or nothing (plain); SIDE is L, R or ? (either: decided
 *   by the game's seed); without @SECONDS it comes tune.coil_spawn_gap after
 *   the Coil before it. Optional fields on a wave line: speed= (x the wave's
 *   usual Coil speed), creatures= (none, or a list of moth sower wisp weaver,
 *   each with an optional :RATE, 2 = twice as often; left out: the usual
 *   creatures for that wave number), palette= (a palette index; left out:
 *   one of the grove's, as before). A guardian line may have palette= too.
 *   Every grove has tune.wyrm_every lines: its waves, then its guardian.
 *
 * Ownership: a WaveDef and a WaveSet are plain values with no pointers, so
 * they can be copied, compared and zeroed freely.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <SDL3/SDL_stdinc.h>
#include "game/rewards.h"   /* CreatureKind: one rate per kind of creature */

enum {
    WAVE_SPAWN_MAX = 12,   /* Coils one wave can schedule (SWARM doubles a generated wave's) */
    WAVES_MAX      = 40,   /* waves a file can hold (Classic has 25) */
    WAVE_AUTO      = -1,   /* "not said": the game decides (a Coil's delay, its type, a palette, a creature's rate) */
    WAVE_LENGTH_MAX = 40,  /* segments in one Coil of a wave file */
};

/* One Coil of a wave. */
typedef struct WaveCoil {
    float delay;     /* seconds into the wave; below 0 = tune.coil_spawn_gap after the Coil before it */
    int   length;    /* segments */
    int   side;      /* +1 from the left, -1 from the right, 0 = either (the seed decides) */
    int   type;      /* a CoilType, or WAVE_AUTO: rolled by the grove's chances (generated waves) */
} WaveCoil;

typedef struct WaveDef {
    int      coil_count;
    WaveCoil coils[WAVE_SPAWN_MAX];           /* in order of arrival */
    float    speed;                           /* x the Coil speed this wave number would have (1 = unchanged) */
    float    creatures[CREATURE_KIND_COUNT];  /* x how often each kind comes: 0 never, 1 as tuned, below 0 = the usual for the wave number */
    int      palette;                         /* a palette index, or WAVE_AUTO */
    int      guardian;                        /* a GuardianKind, or WAVE_AUTO: not a guardian wave */
} WaveDef;

/* A list of waves read from a file. About 9 KB: keep it 'static', not on the stack. */
typedef struct WaveSet {
    WaveDef waves[WAVES_MAX];   /* waves[0] is wave 1 */
    int     count;
} WaveSet;

/* The twist a whole grove can have in Endless and Daily (one is rolled per
 * grove: world_waves.c has the rules, tuning.cfg the numbers). */
typedef enum GroveModifier {
    MOD_NONE,
    MOD_DARK,         /* DARK GROVE: you only see near light */
    MOD_OVERGROWTH,   /* OVERGROWTH: crystals heal (and the Rootline sprouts) twice as fast */
    MOD_SWARM,        /* SWARM: twice the Coils at half the length */
    MOD_BRITTLE,      /* BRITTLE: crystals break in one hit */
    MOD_FRENZY,       /* FRENZY: every Coil comes in frenzied */
    MOD_COUNT
} GroveModifier;

const char *grove_modifier_name(GroveModifier m);   /* "DARK GROVE" (for the HUD); "" for MOD_NONE */
const char *grove_modifier_hint(GroveModifier m);   /* one line: what it does */

/* An empty wave: no Coils, speed 1, everything else "not said". */
void wave_def_clear(WaveDef *def);

/* Reads a wave file from text in memory. True: 'set' holds the waves.
 * False: 'set' is empty and 'error' (if not NULL) says what is wrong and on
 * which line, e.g. "line 12: Coil '6xR': unknown type 'x'". */
bool waves_parse(WaveSet *set, const char *text, char *error, size_t error_size);

/* The Classic waves in use: at first the ones baked into the build. The
 * pointer is to a static table: never free it, and don't keep it across a
 * waves_classic_load_file. */
const WaveSet *waves_classic(void);

/* Debug builds (F7): re-reads the file. A file with a mistake is refused
 * (logged, false) and the waves in use stay as they were. */
bool waves_classic_load_file(const char *path);

/* Back to the baked waves (the tests call this after trying others). */
void waves_classic_reset(void);

/* Replaces the Classic waves with 'set' (NULL or an empty set: none, so
 * Classic falls back to generated waves). For the tests. */
void waves_classic_use(const WaveSet *set);

/* The seed of a day's Daily run from its date as yyyymmdd (UTC): the same
 * date always gives the same seed, neighbouring days unrelated ones. */
Uint64 waves_daily_seed(int date);
