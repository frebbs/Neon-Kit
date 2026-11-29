/* =============================================================================
 * states/howto.h: what a HOW TO PLAY page is made of
 *
 * The screen (states/howto.c) is the kit's; the PAGES are the game's: it
 * supplies them with game_howto_pages() (in its own game/howto_pages.c).
 * Each page is a coloured heading and up to eight ROWS. A row is a sprite
 * (the same one the game draws), a name in its own colour, and a line saying
 * what it is and does; a row with no sprite (icon = ART_COUNT) is a "key and
 * what it does" row for the controls page.
 *
 * Every example game supplies pages (sample, arena, rooms, orbit, halls:
 * each game/howto_pages.c). The pattern: a hook the game defines and the
 * engine calls, returning a pointer into a static const table that the
 * game owns for the whole run; the screen only borrows and reads it.
 * The read-only accessors (howto_title, howto_line...) are below; states/
 * state.h includes this file, so its includers see them too.
 *
 * Example (from sample/game/howto_pages.c):
 *     static const HowtoPage PAGES[] = {
 *         { "CONTROLS", "KEYS AND WHAT THEY DO", { 0.3f, 0.9f, 1.0f, 1.0f }, 1, {
 *             { ART_COUNT, { 1, 1, 1, 1 }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "ESC", "PAUSE" },
 *         } },
 *     };
 *     const HowtoPage *game_howto_pages(int *count)
 *     {
 *         *count = (int)(sizeof PAGES / sizeof PAGES[0]);
 *         return PAGES;
 *     }
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "render/renderer.h"
#include "render/art.h"   /* ArtId: the game's list of images */

/* The most rows a page holds (the size of HowtoPage.rows). */
enum { HOWTO_ROWS_MAX = 8 };

/* One row of a page. The strings are BORROWED: string literals in the
 * game's table, which live for the whole run. The vector font draws only
 * A-Z 0-9 and a few signs, so the words are written in capitals. */
typedef struct HowtoRow {
    ArtId       icon;      /* its sprite; ART_COUNT = a text row (the controls page) */
    Color       tint;      /* multiplies the sprite */
    Color       color;     /* the name's colour and the row's accent */
    bool        ring;      /* a ring round the sprite (something special) */
    const char *name;      /* the row's name (a controls row: the key) */
    const char *text;      /* the line saying what it is or does */
} HowtoRow;

/* One page: a heading, a line under it and its rows. Only the first
 * 'row_count' of rows[] are shown. */
typedef struct HowtoPage {
    const char *title;
    const char *subtitle;  /* the smaller line under the heading */
    Color       color;     /* the heading's colour */
    int         row_count; /* rows used, 0 .. HOWTO_ROWS_MAX */
    HowtoRow    rows[HOWTO_ROWS_MAX];
} HowtoPage;

/* THE GAME SUPPLIES THIS: its pages, and how many through '*count' (at
 * least one). The pointer is into a static table: never free it. */
const HowtoPage *game_howto_pages(int *count);

/* The screen's layout of a row, also read by the tests. */
enum {
    HOWTO_KEY_WIDTH  = 420,   /* a controls row: the key column's width, px */
    HOWTO_TEXT_X     = 240,   /* a row with a sprite: where its name and text start, px */
};

/* Read-only views of the game's pages (defined in states/howto.c), for the
 * screen and the tests. An out-of-range page or line gives "" (or 0, or
 * false). The strings are BORROWED from the game's static table: never
 * free them. */
int         howto_page_count(void);           /* how many pages the game supplies */
const char *howto_title(int page);
int         howto_line_count(int page);
const char *howto_line(int page, int line);   /* a row's text */
const char *howto_name(int page, int line);   /* a row's name (a controls row's key) */
bool        howto_has_icon(int page, int line);   /* false: a controls row */
