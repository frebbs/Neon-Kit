/* =============================================================================
 * physics/mapgen.h: a map of rooms and corridors, made up from a seed
 *
 * For top-down games: fills a Tilemap (physics/tilemap.h) with solid rock
 * and carves ROOMS out of it, each joined to the one before by a CORRIDOR,
 * so every room can be reached from every other. The game is told where the
 * rooms are and decides what goes in them (where the hero starts, where the
 * monsters wait, where the treasure is).
 *
 * The map is a PURE FUNCTION of the rules: the same seed and sizes always
 * give the same map, so a level can be named by a number, a daily challenge
 * is the same for everyone, and a test can check a map it has never seen.
 *
 * No globals and no allocation: the rules are a small struct of the game's
 * own numbers, and the rooms go into an array the caller owns.
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>
#include "physics/tilemap.h"

enum { MAP_ROOMS_MAX = 24 };

/* A room: its open floor, in cells (the walls are the rock round it). */
typedef struct MapRoom {
    int col, row;      /* its top-left floor cell */
    int cols, rows;    /* how many cells across and down */
} MapRoom;

typedef struct MapRules {
    Uint64 seed;       /* the map: the same seed is the same map */
    int cols, rows;    /* the map's size in cells (up to TILEMAP_COLS_MAX x TILEMAP_ROWS_MAX) */
    int rooms;         /* how many rooms to try for (up to MAP_ROOMS_MAX; a crowded map gets fewer) */
    int room_min, room_max;   /* a room's side, in cells: between these */
    int corridor;      /* how wide the corridors are, in cells (1 to 3) */
} MapRules;

/* Makes the map into 'm' (cells 'cell' units big, its top-left at 'origin')
 * and writes the rooms into 'rooms', an array of MAP_ROOMS_MAX that the
 * CALLER owns. Returns how many rooms were made: at least 1. The rooms are
 * in the order they were joined up: rooms[0] is one end of the map. */
int map_generate(Tilemap *m, const MapRules *rules, float cell, Vec2 origin, MapRoom *rooms);

/* The middle of a room, as a point on the map. */
Vec2 map_room_center(const Tilemap *m, const MapRoom *room);
