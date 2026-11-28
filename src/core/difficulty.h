/* =============================================================================
 * core/difficulty.h: difficulty levels as DATA
 *
 * A DifficultyProfile is a bundle of multipliers and numbers. The game rules
 * read them wherever difficulty matters, instead of scattering
 * "if (difficulty == HARD)" checks through the code. The numbers are in
 * data/tuning.cfg: one line per field, one column per level
 * (difficulty_lives = 5 3 3 2); difficulty.c keeps the names.
 *
 * The engine owns the four levels (its launch screen, save file and score
 * tables use them) and these fields, which every game needs. A game sets
 * the numbers in its tuning file and adds numbers of its own (enemy speed,
 * spawn rates...) as per-level rows there.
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
 * quickly at first, then levels off. Every
 * per-wave increase (enemy speed, spawn rates...) is scaled by
 * it, so late waves get harder SLOWLY instead of without limit. Harder
 * levels START further along it (pressure_head_start), Easy climbs less
 * high (pressure_scale). */
float wave_pressure(int wave, Difficulty d);

/* The profile for 'd'. An out-of-range value gets NORMAL, so a corrupted
 * save file can never crash the game. The returned pointer points into a
 * static table: never free it. */
const DifficultyProfile *difficulty_profile(Difficulty d);
