/* =============================================================================
 * physics/landgen.h: land that is made up as the game moves through it
 *
 * A side-view world can be far longer than the Ground's window
 * (physics/ground.h). This module fills the window with generated land:
 * flat stretches, hills, plateaus to jump onto, pools of water and bridges
 * over some of them, and slides the window along as the game's focus (the
 * player, the camera) moves, generating the part that comes into it.
 *
 * The world is cut into CHUNKS of LAND_CHUNK stretches. What is in chunk
 * number n is a PURE FUNCTION of the rules and n: the generator makes its
 * random choices from a seed mixed with the chunk's number, never from
 * what came before. So walking away and coming back finds the same land,
 * two players with the same seed see the same world, and a test can ask
 * for chunk 500 without building the 499 before it.
 *
 * Every chunk starts and ends flat at the rules' base height, so any two
 * chunks join without a step. Chunk 0 (the start of the world) is flat.
 * Features are kept walkable: a plateau is no higher than plateau_height
 * and a pool no wider than gap_width, which the game sets from how high and
 * far its player can jump.
 *
 * No globals and no allocation: the rules are a small struct of the game's
 * own numbers, passed in.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "physics/ground.h"

/* Stretches in one chunk. The window (GROUND_POINTS - 1 = 256) holds 8. */
enum { LAND_CHUNK = 32, LAND_WINDOW_CHUNKS = (GROUND_POINTS - 1) / LAND_CHUNK };

/* What one chunk holds (land_chunk_feature: for tests and for a game that
 * wants to put something special on, say, every plateau). */
typedef enum LandFeature { LAND_FLAT, LAND_HILL, LAND_PLATEAU, LAND_POOL, LAND_BRIDGED_POOL } LandFeature;

typedef struct LandRules {
    Uint64 seed;             /* the world: the same seed is the same land */
    float  base_y;           /* the height the land returns to between features */
    float  hill_height;      /* the tallest hill (gentle sides: walked over) */
    float  plateau_height;   /* the tallest plateau (steep sides: it must be jumpable) */
    float  gap_width;        /* the widest pool (it must be jumpable) */
    float  water_depth;      /* how deep the pools are dug */
    /* How often each feature comes, as weights: 2 comes twice as often as 1.
     * All zero gives flat land everywhere. */
    float  flat_weight, hill_weight, plateau_weight, pool_weight;
    float  bridge_chance;    /* 0..1: the share of pools that have a bridge */
} LandRules;

/* Which chunk world x 'x' is in, for a ground with that spacing. */
long land_chunk_at(const Ground *g, float x);

/* What chunk number 'chunk' holds under these rules. */
LandFeature land_chunk_feature(const LandRules *rules, long chunk);

/* Makes the window start at chunk 'first_chunk' and generates every chunk
 * in it. Call once when a game starts (after ground_init). */
void land_fill(Ground *g, const LandRules *rules, long first_chunk);

/* Keeps world x 'focus_x' near the middle of the window: slides the window
 * a chunk at a time (never left of chunk 0) and generates what came in.
 * Call every tick with the player's or the camera's x. Returns true if the
 * window moved. */
bool land_follow(Ground *g, const LandRules *rules, float focus_x);
