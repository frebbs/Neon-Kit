/* =============================================================================
 * core/game_mode.h: the ways to play
 *
 * The engine owns the three modes: its launch screen offers them, its save
 * file stores the one chosen, and it keeps one high-score table per mode
 * and difficulty. What a mode MEANS is the game's (its world reads
 * World.mode), and so are the words: each game lists a name and one line
 * about each mode in its game/modes.def:
 *
 *     GAME_MODE(CLASSIC, "CLASSIC", "THE SAME WAVES EVERY GAME")
 *     GAME_MODE(ENDLESS, "ENDLESS", "NEW WAVES EVERY GAME")
 *     GAME_MODE(DAILY,   "DAILY",   "THE DAILY RUN: THE SAME WAVES FOR EVERYONE")
 *
 * (All three, in any order; the vector font's characters only.)
 * The kit keeps one high-score table per mode and difficulty; MODE_DAILY's
 * is "the best of today".
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>   /* Uint64 */

/* Each mode decides where the game's stages come from (the game's world.c). */
typedef enum GameMode {
    MODE_CLASSIC,   /* the same waves every game */
    MODE_ENDLESS,   /* a new seed every game */
    MODE_DAILY,     /* the seed is today's date, so everyone gets the same run */
    MODE_COUNT
} GameMode;

/* The game's name for the mode (for menus); "?" if out of range or not listed. */
const char *game_mode_name(GameMode mode);

/* The game's one line about the mode, for the launch screen; Classic's if
 * out of range. */
const char *game_mode_about(GameMode mode);

/* The Daily run's seed for the date 'date' (yyyymmdd, UTC): the same for
 * everyone that day, and nothing like the day before's. */
Uint64 game_mode_daily_seed(int date);
