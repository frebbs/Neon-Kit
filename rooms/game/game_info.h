/* =============================================================================
 * game/game_info.h: the game's name and where its files live
 *
 * The one place the engine asks the game "what are you called". The title
 * screen, the window title and the folder the saves go in all read it. Part
 * of the game manifest (the headers a game supplies to the engine).
 *
 * EVERY GAME NEEDS ITS OWN SAVE NAMES: two games with the same GAME_SAVE_ORG
 * and GAME_SAVE_APP would read and overwrite each other's settings, scores
 * and progress. Changing them after a game is out hides the players' old
 * files (they stay on disk, under the old folder).
 * ============================================================================= */
#pragma once

#define GAME_NAME         "NEON ROOMS"           /* the logo on the title screen (the vector font: A-Z 0-9 and a few signs); a working name */
#define GAME_TAGLINE      "CLEAR THE ROOM"       /* the line under it */
#define GAME_WINDOW_NAME  "Neon Rooms"           /* the window's title */
#define GAME_SAVE_ORG     "neonkit"              /* SDL pref path: the folder of the maker ...  */
#define GAME_SAVE_APP     "neon-rooms"           /* ... and the game: ~/.local/share/neonkit/neon-rooms/ */

/* The engine's screens call a stage a WAVE and the player's choice a CRAFT
 * unless the game says otherwise (core/words.h). Here they are rooms and heroes. */
#define GAME_WORD_WAVE    "ROOM"
#define GAME_WORD_WAVES   "ROOMS"
#define GAME_WORD_CRAFT   "HERO"
