/* =============================================================================
 * game/mode.h: the ways to play
 *
 * A tiny header of its own so that the save file (systems/save.h) and the
 * score tables can store the chosen mode without pulling in the game rules.
 * The kit keeps one high-score table per mode and difficulty; MODE_DAILY's
 * is "the best of today".
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>   /* Uint64 */

/* Each mode decides where the waves come from (game/world.c). */
typedef enum GameMode {
    MODE_CLASSIC,   /* the same waves every game */
    MODE_ENDLESS,   /* a new seed every game */
    MODE_DAILY,     /* the seed is today's date, so everyone gets the same run */
    MODE_COUNT
} GameMode;

/* "CLASSIC", "ENDLESS", "DAILY" (for menus); "?" if out of range. */
const char *game_mode_name(GameMode mode);

/* One line about the mode for the launch screen (the vector font's
 * characters only); Classic's if out of range. */
const char *game_mode_about(GameMode mode);

/* The Daily run's seed for the date 'date' (yyyymmdd, UTC): the same for
 * everyone that day, and nothing like the day before's. */
Uint64 game_mode_daily_seed(int date);
