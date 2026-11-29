/* =============================================================================
 * game/game_info.h: the game's name, where its files live, and its hooks
 *
 * The one place the engine asks the game "what are you called". The title
 * screen, the window title and the folder the saves go in all read it. The
 * HOOKS below are functions of the game's own that the engine calls because
 * they are named here (ARCHITECTURE.md lists every hook).
 *
 * EVERY GAME NEEDS ITS OWN SAVE NAMES: two games with the same GAME_SAVE_ORG
 * and GAME_SAVE_APP would read and overwrite each other's settings, scores
 * and progress. Never change them once players have saves.
 * ============================================================================= */
#pragma once

/* YOUR GAME: its name, tagline, window title and save folder. */
#define GAME_NAME         "NEON STARTER PROJECTED"     /* the title screen's logo (the vector font: A-Z 0-9 and a few signs) */
#define GAME_TAGLINE      "YOUR GAME HERE"             /* the line under it */
#define GAME_WINDOW_NAME  "Neon Starter Projected"     /* the window's title */
#define GAME_SAVE_ORG     "neonkit"                    /* SDL pref path: the maker's folder ... */
#define GAME_SAVE_APP     "neon-starter-projected"     /* ... and the game's: ~/.local/share/<org>/<app>/ */

/* While a game is played the engine captures the pointer, and the mouse's
 * motion (Input.mouse_dx / mouse_dy) turns the view (game/world.c). */
#define GAME_MOUSE_LOOK   1

/* Called every drawn frame of play, before world_draw: the mouse's motion
 * not yet used by a tick, so the view turns between ticks (game/world.c).
 * 'struct World;' only says the type exists: this header need not include
 * world.h to name a pointer to one. */
struct World;
struct Input;
void world_frame_input(struct World *w, const struct Input *in);
#define GAME_FRAME_INPUT world_frame_input

/* The attract-mode demo plays CLASSIC (the same field every time), so its
 * HUD's HI is the best of the table players fill first. */
#define GAME_DEMO_MODE    MODE_CLASSIC

/* Debug builds: NEON_GAME_VIEW sets up a picture to look at (game/dev.c). */
void starter_dev_scene(struct World *w, int stage);
#define GAME_DEV_SCENE starter_dev_scene
