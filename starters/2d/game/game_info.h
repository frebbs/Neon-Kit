/* =============================================================================
 * game/game_info.h: the game's name and where its files live
 *
 * The one place the engine asks the game "what are you called". The title
 * screen, the window title and the folder the saves go in all read it.
 * Optional hooks (ARCHITECTURE.md: "Optional hooks") are named here too.
 *
 * EVERY GAME NEEDS ITS OWN SAVE NAMES: two games with the same GAME_SAVE_ORG
 * and GAME_SAVE_APP would read and overwrite each other's settings, scores
 * and progress. Changing them after a game is out hides the players' old
 * files (they stay on disk, under the old folder).
 * ============================================================================= */
#pragma once

/* YOUR GAME: your names (the logo and tagline use the vector font: A-Z 0-9 and a few signs). */
#define GAME_NAME         "NEON STARTER 2D"   /* the logo on the title screen */
#define GAME_TAGLINE      "YOUR GAME HERE"    /* the line under it */
#define GAME_WINDOW_NAME  "Neon Starter 2D"   /* the window's title */
#define GAME_SAVE_ORG     "neonkit"           /* SDL pref path: the folder of the maker ... */
#define GAME_SAVE_APP     "neon-starter-2d"   /* ... and of the game: ~/.local/share/<org>/<app>/ */

/* The attract-mode demo plays CLASSIC (the same waves every time), so its
 * HUD's HI is the best of the table players fill first. */
#define GAME_DEMO_MODE    MODE_CLASSIC

/* Debug builds: NEON_GAME_VIEW sets up a picture to look at (game/dev.c).
 * 'struct World;' only says the type exists: no need to include world.h. */
struct World;
void starter_dev_scene(struct World *w, int stage);
#define GAME_DEV_SCENE starter_dev_scene
