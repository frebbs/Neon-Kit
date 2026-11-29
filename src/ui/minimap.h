/* =============================================================================
 * ui/minimap.h: a map of a whole world that wraps, in a corner of the HUD
 *
 * A square on the screen showing the whole world at a glance, north up.
 * The world's x runs right and its z (north) up the map, so the map's y
 * grows the other way from the screen's: a row further north is drawn
 * higher.
 *
 * The parts, each optional, drawn in the order the game calls them:
 *   minimap_back    a filled square behind it all
 *   minimap_cells   a grid of 'cells' x 'cells' blocks; the game's query
 *                   says what is at block (x, y) and in what colour, or
 *                   nothing (a blight, the explored part, the sea)
 *   minimap_blips   things by their world place (ui/blip.h)
 *   minimap_frame   a neon frame round it
 * and two placings for a game's own marks: minimap_world (a world point:
 * a craft, an enemy) and minimap_corner (a corner of the world's grid: a
 * landing pad).
 *
 * A Minimap is a small value (where the square is and what world it
 * shows), made each frame with minimap_place; nothing is kept between
 * frames. Neon Skimmer's map (its game/minimap.c) made general: the same
 * vertices for the same world.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "render/renderer.h"
#include "ui/blip.h"

typedef struct Minimap {
    float left, top, size;   /* the square on the screen: its top left corner and its side */
    float right;             /* its right edge, as given (left + size can differ from it in the last bit) */
    int   corners;           /* the world's grid, corners across (a height map's size) */
    float world;             /* the world's width in world units (corners x tile) */
} Minimap;

/* A map 'size' across with its top RIGHT corner at (right, top), of a
 * world 'world' units across on a grid of 'corners'. */
Minimap minimap_place(float right, float top, float size, int corners, float world);

/* A filled square behind the map. */
void minimap_back(const Minimap *m, Renderer *r, Color back);

/* What is at block (x, y) of the map's grid (0, 0 the south-west block;
 * y grows north): true and its colour, or false for nothing. */
typedef bool (*MinimapCell)(const void *ctx, int x, int y, Color *color);

/* Asks 'query' about each of the cells x cells blocks and draws a square
 * for each it answers. 'ctx' is the game's, handed back to the query. */
void minimap_cells(const Minimap *m, Renderer *r, int cells, MinimapCell query, const void *ctx);

/* Where the world point (x, z) is on the map: its share of the world
 * across (physics/wrap.h's wrap_share), so x and z should be inside the
 * world (0 .. world). */
Vec2 minimap_world(const Minimap *m, float x, float z);

/* Where corner (i, j) of the world's grid is on the map. */
Vec2 minimap_corner(const Minimap *m, int i, int j);

/* A square for each of 'count' blips at its world place. */
void minimap_blips(const Minimap *m, Renderer *r, const HudBlip *blips, int count);

/* A neon frame round the map, 'width' wide. */
void minimap_frame(const Minimap *m, Renderer *r, float width, Color color);
