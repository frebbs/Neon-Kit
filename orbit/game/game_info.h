/* =============================================================================
 * game/game_info.h: the game's name, where its files live, and its hooks
 *
 * The one place the kit asks the game "what are you called". The title screen,
 * the window title and the folder the saves go in all read it. Part of the
 * game manifest (the headers a game supplies to the kit).
 *
 * The HOOKS below are functions of the game's own that the engine calls when
 * they are named here (ARCHITECTURE.md lists them all). Each is declared
 * here, so the engine file that calls it sees its type.
 *
 * EVERY GAME NEEDS ITS OWN SAVE NAMES: two games with the same GAME_SAVE_ORG
 * and GAME_SAVE_APP would read and overwrite each other's settings, scores
 * and progress.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <stddef.h>   /* size_t */

#define GAME_NAME         "NEON ORBIT"                 /* the logo on the title screen (the vector font: A-Z 0-9 and a few signs) */
#define GAME_TAGLINE      "GUARD THE SPINDLE"          /* the line under it */
#define GAME_WINDOW_NAME  "Neon Orbit"                 /* the window's title */
#define GAME_SAVE_ORG     "neonkit"                    /* SDL pref path: the folder of the maker ...  */
#define GAME_SAVE_APP     "neon-orbit"                 /* ... and the game: ~/.local/share/neonkit/neon-orbit/ */
#define GAME_WORD_CRAFT   "FIGHTER"                    /* the engine's screens: what the player chooses */

/* While a game is played the engine captures the pointer, and the mouse's
 * motion (Input.mouse_dx / mouse_dy) turns the fighter. */
#define GAME_MOUSE_LOOK   1

/* The game's own settings (game/settings.def) reach the World (game/world.c). */
struct World;
void orbit_apply_settings(struct World *w, const int *values);
#define GAME_APPLY_SETTINGS orbit_apply_settings

/* The launch screen's line of numbers about a fighter (game/ship.c). */
struct ShipDef;
void orbit_ship_stats(const struct ShipDef *def, char *text, size_t size);
#define GAME_SHIP_STATS orbit_ship_stats

/* The Bastion opens with the achievement DOCK MASTER (game/ship.c). */
const char *orbit_ship_achievement(int ship);
#define GAME_SHIP_ACHIEVEMENT orbit_ship_achievement

/* Debug builds: NEON_ORBIT_VIEW and NEON_ARMS (game/dev.c). */
void orbit_dev_scene(struct World *w, int stage);
#define GAME_DEV_SCENE orbit_dev_scene
