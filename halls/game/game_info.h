/* =============================================================================
 * game/game_info.h: the game's name, where its files live, and its hooks
 *
 * The one place the kit asks the game "what are you called". The HOOKS
 * below are functions of the game's own that the engine calls when they are
 * named here (ARCHITECTURE.md lists them all).
 *
 * EVERY GAME NEEDS ITS OWN SAVE NAMES: two games with the same GAME_SAVE_ORG
 * and GAME_SAVE_APP would read and overwrite each other's files.
 * ============================================================================= */
#pragma once

#define GAME_NAME         "NEON HALLS"                 /* the logo on the title screen (the vector font) */
#define GAME_TAGLINE      "FIND THE KEY. FIND THE WAY OUT"
#define GAME_WINDOW_NAME  "Neon Halls"
#define GAME_SAVE_ORG     "neonkit"
#define GAME_SAVE_APP     "neon-halls"                 /* ~/.local/share/neonkit/neon-halls/ */
#define GAME_WORD_CRAFT   "KIT"                        /* the engine's screens: what the player chooses */

/* While a game is played the engine captures the pointer, and the mouse's
 * motion (Input.mouse_dx / mouse_dy) turns the view. */
#define GAME_MOUSE_LOOK   1

/* The 3D pass's GPU objects (render3d/depth3d.h), released at shutdown
 * while the device still exists (game/world_draw.c). */
struct SDL_GPUDevice;
void halls_gpu_shutdown(struct SDL_GPUDevice *gpu);
#define GAME_GPU_SHUTDOWN halls_gpu_shutdown

/* The launch screen's line of numbers about a kit (game/ship.c). */
#include <stddef.h>   /* size_t */
struct ShipDef;
void halls_ship_stats(const struct ShipDef *def, char *text, size_t size);
#define GAME_SHIP_STATS halls_ship_stats

/* Debug builds: NEON_HALLS_VIEW puts the player somewhere to look at (game/dev.c). */
struct World;
void halls_dev_scene(struct World *w, int stage);
#define GAME_DEV_SCENE halls_dev_scene
