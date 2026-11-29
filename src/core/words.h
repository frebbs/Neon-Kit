/* =============================================================================
 * core/words.h: the nouns the engine's screens use, which a game may change
 *
 * The engine's own screens (launch, high scores, name entry, statistics)
 * have to call two things something: a STAGE of the game ("WAVE 7") and the
 * thing the player CHOOSES to play as ("CRAFT"). Those words came from the
 * shooters the engine grew out of; a game about rooms and heroes says so in
 * its game/game_info.h:
 *
 *     #define GAME_WORD_WAVE   "ROOM"
 *     #define GAME_WORD_WAVES  "ROOMS"
 *     #define GAME_WORD_CRAFT  "HERO"
 *
 * A game that defines none of them gets the words below. They are string
 * literals on purpose: C joins literals that stand side by side at compile
 * time, so "NEW " GAME_WORD_CRAFT ": %s" is ONE string ("NEW HERO: %s")
 * with no code run to build it. Use the vector font's characters only.
 * Macros only: no functions, nothing to own.
 *
 * Example (from rooms/game/game_info.h, and their use in src/systems/stats.c):
 *     #define GAME_WORD_WAVE    "ROOM"
 *     #define GAME_WORD_WAVES   "ROOMS"
 *     [STAT_BEST_WAVE] = { "best_wave", "FURTHEST " GAME_WORD_WAVE, STAT_BEST },
 * ============================================================================= */
#pragma once

#include "game/game_info.h"

#ifndef GAME_WORD_WAVE
#define GAME_WORD_WAVE "WAVE"       /* one stage: "WAVE 7" */
#endif
#ifndef GAME_WORD_WAVES
#define GAME_WORD_WAVES "WAVES"     /* several: "WAVES CLEARED" */
#endif
#ifndef GAME_WORD_CRAFT
#define GAME_WORD_CRAFT "CRAFT"     /* what the player chooses to play as */
#endif
