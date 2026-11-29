/* =============================================================================
 * game/game_info.h: the game's name and where its files live
 *
 * The one place the kit asks the game "what are you called". The title screen,
 * the window title and the folder the saves go in all read it. Part of the
 * game manifest (the headers a game supplies to the kit).
 *
 * EVERY GAME NEEDS ITS OWN SAVE NAMES: two games with the same GAME_SAVE_ORG
 * and GAME_SAVE_APP would read and overwrite each other's settings, scores
 * and progress. Changing them after a game is out hides the players' old
 * files (they stay on disk, under the old folder).
 * ============================================================================= */
#pragma once

#define GAME_NAME         "NEON SAMPLE"          /* the logo on the title screen (the vector font: A-Z 0-9 and a few signs) */
#define GAME_TAGLINE      "MOVE AND SHOOT"       /* the line under it */
#define GAME_WINDOW_NAME  "Neon Sample"          /* the window's title */
#define GAME_SAVE_ORG     "neonkit"              /* SDL pref path: the folder of the maker ...  */
#define GAME_SAVE_APP     "neon-sample"          /* ... and the game: ~/.local/share/neonkit/neon-sample/ */

/* HOW TO PLAY draws the craft and the pod as their vector shapes while
 * their images are not there (game/howto_pages.c; states/howto.h). The
 * structs are only named here ('struct Renderer;' would do): this header
 * is included everywhere and pulls in nothing. */
#include <stdbool.h>
struct Renderer;
struct HowtoRow;
#define GAME_HOWTO_PICTURE sample_howto_picture
bool sample_howto_picture(struct Renderer *r, const struct HowtoRow *row, float x, float y, float size, float time);
