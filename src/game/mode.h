/* =============================================================================
 * game/mode.h: the ways to play (M8)
 *
 * A tiny header of its own so that the save file (systems/save.h) can store
 * the chosen mode without pulling in the game rules. M0 plays an empty field
 * in every mode; Classic's hand-made groves and the Endless / Daily
 * generator arrive in M10.
 * ============================================================================= */
#pragma once

/* Each mode decides where the waves come from (M10). */
typedef enum GameMode {
    MODE_CLASSIC,   /* the hand-made groves (data/groves/classic.txt, M10) */
    MODE_ENDLESS,   /* generated waves; a new seed every game */
    MODE_DAILY,     /* generated waves; the seed is today's date, so everyone gets the same run */
    MODE_COUNT
} GameMode;

/* "CLASSIC", "ENDLESS", "DAILY" (for menus); "?" if out of range. Defined in mode.c. */
const char *game_mode_name(GameMode mode);
