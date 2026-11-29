/* =============================================================================
 * game/game_info.h: the game's names, its save folder, and its hooks
 *
 * The one place the engine asks "what are you called". The HOOKS below are
 * functions of this game that the engine calls because they are named here
 * (ARCHITECTURE.md lists every hook). Every engine file that asks
 * "#ifdef GAME_..." includes this header.
 *
 * EVERY GAME NEEDS ITS OWN SAVE NAMES: two games with the same GAME_SAVE_ORG
 * and GAME_SAVE_APP read and overwrite each other's files.
 * ============================================================================= */
#pragma once

#include <stddef.h>   /* size_t */

/* YOUR GAME: its names (tools/new_game.py writes them) and its tagline. */
#define GAME_NAME         "NEON STARTER DEPTH"   /* the title's logo (the vector font: A-Z 0-9 and a few signs) */
#define GAME_TAGLINE      "YOUR GAME HERE"
#define GAME_WINDOW_NAME  "Neon Starter Depth"
#define GAME_SAVE_ORG     "neonkit"
#define GAME_SAVE_APP     "neon-starter-depth"   /* ~/.local/share/<org>/<app>/ */
#define GAME_WORD_CRAFT   "KIT"                  /* the engine's screens: what the player chooses (game/ship.h) */

/* While the game is played the engine captures the pointer; Input.mouse_dx
 * and mouse_dy say how far the mouse moved since the last tick. */
#define GAME_MOUSE_LOOK   1

/* The attract-mode demo plays CLASSIC (the only mode game/modes.def lists). */
#define GAME_DEMO_MODE    MODE_CLASSIC

/* Called every drawn frame, before world_draw: the mouse's motion since the
 * last tick, so the view turns between ticks (game/world.c). */
struct World;
struct Input;
void world_frame_input(struct World *w, const struct Input *in);
#define GAME_FRAME_INPUT world_frame_input

/* Releases the lit pass's GPU objects at shutdown (game/world_draw.c). */
struct SDL_GPUDevice;
void scene_gpu_shutdown(struct SDL_GPUDevice *gpu);
#define GAME_GPU_SHUTDOWN scene_gpu_shutdown

/* The launch screen's line of numbers about a kit (game/ship.c). */
struct ShipDef;
void ship_stats_line(const struct ShipDef *def, char *text, size_t size);
#define GAME_SHIP_STATS ship_stats_line

/* Debug builds: NEON_GAME_VIEW puts the player somewhere to look at (game/dev.c). */
void starter_dev_scene(struct World *w, int stage);
#define GAME_DEV_SCENE starter_dev_scene
