/* =============================================================================
 * states/howto.h: what a HOW TO PLAY page is made of
 *
 * The screen (states/howto.c) is the kit's; the PAGES are the game's: it
 * supplies them with game_howto_pages() (in its own game/howto_pages.c).
 * Each page is a coloured heading and up to eight ROWS. A row is a sprite
 * (the same one the game draws), a name in its own colour, and a line saying
 * what it is and does; a row with no sprite (icon = ART_COUNT) is a "key and
 * what it does" row for the controls page.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "render/renderer.h"
#include "render/art.h"   /* ArtId: the game's list of images */

enum { HOWTO_ROWS_MAX = 8 };

typedef struct HowtoRow {
    ArtId       icon;      /* its sprite; ART_COUNT = a text row (the controls page) */
    Color       tint;      /* multiplies the sprite */
    Color       color;     /* the name's colour and the row's accent */
    bool        ring;      /* a ring round the sprite (something special) */
    const char *name;
    const char *text;
} HowtoRow;

typedef struct HowtoPage {
    const char *title;
    const char *subtitle;
    Color       color;     /* the heading's colour */
    int         row_count;
    HowtoRow    rows[HOWTO_ROWS_MAX];
} HowtoPage;

/* THE GAME SUPPLIES THIS: its pages, and how many through '*count' (at
 * least one). The pointer is into a static table: never free it. */
const HowtoPage *game_howto_pages(int *count);
