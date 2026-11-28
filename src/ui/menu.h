/* =============================================================================
 * ui/menu.h: a vertical list menu (title, pause and settings screens)
 *
 * The Menu only knows HOW MANY items there are and which one is selected.
 * What the items mean is up to the screen that owns it: each tick it calls
 * menu_update(), which moves the selection and returns an EVENT ("confirm",
 * "left", "right", "back") for the screen to act on. To draw, the screen
 * passes a list of MenuItemView: the text (and optional value) of each item.
 *
 * Keeping meaning out of the widget lets one small module serve every menu.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "input/input.h"
#include "render/renderer.h"

/* How far a parked pointer must move before it selects rows again, game units (the screen is 1920 wide). */
#define MENU_MOUSE_WAKE 24.0f

typedef enum MenuEvent {
    MENU_EVENT_NONE,
    MENU_EVENT_MOVED,     /* selection changed (play a blip) */
    MENU_EVENT_CONFIRM,   /* FIRE / Enter on the selected item */
    MENU_EVENT_LEFT,      /* left on the selected item (decrease a value) */
    MENU_EVENT_RIGHT,     /* right on the selected item (increase a value) */
    MENU_EVENT_BACK,      /* Esc / Backspace / pad B / Start */
} MenuEvent;

typedef struct Menu {
    int   count;          /* number of items */
    int   selected;       /* 0 .. count-1 */
    int   held;           /* direction held last tick (for key repeat), 0 = none */
    float repeat_timer;   /* seconds until a held direction repeats */
    float row_height;     /* spacing of the rows when drawn; 0 = the standard 74 */
    float text_size;      /* size of the rows' words; 0 = the standard (tune.menu_text_size). A screen with many close rows makes it smaller */
    int   gap_after;      /* a space of 'gap' units after this row (for headings under it); used only when gap > 0 */
    float gap;
    bool  area_set;       /* menu_set_area was called: the mouse can point at the rows */
    float area_top;       /* where the rows are on screen: the same 'top_y' and 'width' as menu_draw is given */
    float area_width;
    bool  mouse_parked;   /* the pointer is where it was when the menu opened or a key was last used: it selects nothing until it has moved well away */
    bool  park_known;     /* 'park_x / park_y' hold that place */
    float park_x, park_y;
} Menu;

/* What one item looks like this frame. 'value' may be NULL (a plain item,
 * drawn centred). If 'bar_max' > 0, a bar of 'bar_max' segments with
 * 'bar' of them lit is drawn instead of the value text. */
typedef struct MenuItemView {
    const char *label;
    const char *value;
    int         bar;
    int         bar_max;
} MenuItemView;

void menu_init(Menu *m, int count, int selected);

/* Where row 'i' is drawn when the rows start at 'top_y' (its top edge, as
 * menu_draw puts it): the row spacing, plus the gap for the rows after it. */
float menu_row_y(const Menu *m, float top_y, int i);

/* Tells the menu where its rows are drawn (the 'top_y' and 'width' given to
 * menu_draw), so the MOUSE can use it: moving the pointer onto a row
 * selects it, a left click confirms it, the right button goes back. A menu
 * that is never told this ignores the mouse.
 *
 * The keys keep the last word: after a key is used (and when the menu
 * opens) the pointer is "parked" and selects nothing until it has been
 * moved MENU_MOUSE_WAKE units from where it lay, so a mouse that is nudged
 * or drifts cannot take the selection from a keyboard or gamepad player.
 * A click always counts. */
void menu_set_area(Menu *m, float top_y, float width);

/* The row the point (x, y) is on, or -1. (Only after menu_set_area.) */
int menu_row_at(const Menu *m, float x, float y);

/* Reads the menu actions for this tick. Holding up/down/left/right repeats
 * after a short delay, like a keyboard does. */
MenuEvent menu_update(Menu *m, const Input *input, float dt);

/* Draws the items as rows starting at 'top_y', centred on the screen.
 * 'width' > 0 puts labels on the left and values on the right of a row that
 * wide; the selected row is highlighted and pulses with 'time' (seconds). */
void menu_draw(const Menu *m, Renderer *r, const MenuItemView *items, float top_y,
               float width, float time);
