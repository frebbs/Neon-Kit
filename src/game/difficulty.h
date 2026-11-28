/* =============================================================================
 * game/difficulty.h: difficulty levels as DATA
 *
 * A DifficultyProfile is a bundle of multipliers and numbers. The game rules
 * read them wherever difficulty matters, instead of scattering
 * "if (difficulty == HARD)" checks through the code. The numbers are in
 * data/tuning.cfg: one line per field, one column per level
 * (difficulty_lives = 5 3 3 2); difficulty.c keeps the names.
 *
 * M0 has the fields every game needs; each milestone adds its own (Coil
 * speed and length in M2, regrowth in M6, creature rates in M7...).
 * ============================================================================= */
#pragma once

typedef enum Difficulty {
    DIFFICULTY_EASY,
    DIFFICULTY_NORMAL,
    DIFFICULTY_HARD,
    DIFFICULTY_INSANE,
    DIFFICULTY_COUNT
} Difficulty;

typedef struct DifficultyProfile {
    const char *name;          /* shown in menus, e.g. "NORMAL" */
    int   lives;               /* lives at the start of a game (fixed lives: DESIGN.md 8) */
    float respawn_invuln;      /* seconds of invulnerability after respawning      */
    float score_multiplier;    /* harder levels score more (applied to all points) */
    int   pressure_head_start; /* harder levels start this many waves further along the wave curve */
    float pressure_scale;      /* x the wave curve (Easy climbs less high) */
} DifficultyProfile;

/* How much later waves press the player, from 0 towards 1: it rises
 * quickly at first, then levels off (Neon Bulwark M8's curve). Every
 * per-wave increase (Coil speed and length, creature rates...) is scaled by
 * it, so late waves get harder SLOWLY instead of without limit. Harder
 * levels START further along it (pressure_head_start), Easy climbs less
 * high (pressure_scale). */
float wave_pressure(int wave, Difficulty d);

/* The profile for 'd'. An out-of-range value gets NORMAL, so a corrupted
 * save file can never crash the game. The returned pointer points into a
 * static table: never free it. */
const DifficultyProfile *difficulty_profile(Difficulty d);
