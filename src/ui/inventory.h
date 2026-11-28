/* =============================================================================
 * ui/inventory.h: the things a player carries, and the bar that shows them
 *
 * For games where things are picked up and used (a key, a rope, a rubber
 * chicken). Two parts:
 *
 *   Inventory     the list itself: small whole numbers the GAME gives
 *                 meaning to (its own enum of items). Add, remove, ask.
 *                 One item may be "in hand" (selected): the one the next
 *                 click will be used with.
 *   InventoryBar  where a row of slots sits on the screen (a HUD anchor,
 *                 ui/hud.h) and how big they are. From it: where slot i
 *                 is, and which slot the mouse is on.
 *
 * The engine draws the empty slots; the game draws each item in its slot
 * (it knows what a key looks like). No allocation: an Inventory is a small
 * fixed array, embedded in the World.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "ui/hud.h"

enum { INVENTORY_MAX = 12 };

typedef struct Inventory {
    int items[INVENTORY_MAX];   /* items[0 .. count-1]: the game's own item numbers, in the order they were picked up */
    int count;
    int selected;               /* the slot "in hand", or -1 */
} Inventory;

typedef struct InventoryBar {
    HudAnchor anchor;           /* which corner or edge the row sits at */
    float margin_x, margin_y;   /* how far in from the screen's edges */
    float slot;                 /* a slot's side, game units */
    float gap;                  /* between slots */
    int   slots;                /* how many slots are shown (up to INVENTORY_MAX) */
} InventoryBar;

void inventory_clear(Inventory *inv);

/* Adds 'item' at the end. False (nothing added) when full. The same item
 * may be carried more than once. */
bool inventory_add(Inventory *inv, int item);

/* Takes one 'item' out (the first found); the rest close up. False if
 * there was none. An item in hand is put down. */
bool inventory_remove(Inventory *inv, int item);

/* How many of 'item' are carried (0: none). */
int inventory_count_of(const Inventory *inv, int item);

/* The middle of slot 'index' on the screen. */
Vec2 inventory_slot_center(const InventoryBar *bar, int index);

/* The slot the point 'p' (the mouse, in game units) is on, or -1. */
int inventory_slot_at(const InventoryBar *bar, Vec2 p);

/* Draws the row of slots as outlined boxes, the one in hand brighter. */
void inventory_draw_slots(const Inventory *inv, const InventoryBar *bar, Renderer *r, Color color, float line_width);
