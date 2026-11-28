/* =============================================================================
 * states/controls.c: the controls screen: rebind keys, pad and mouse buttons
 *
 * A DEVICE row (keyboard and mouse / gamepad), then one row per rebindable
 * action, in the order of the GAME's list (game/actions.def) and in its
 * words, then PAUSE. On the keyboard page each row has two key slots and a
 * mouse button slot; on the gamepad page two button slots. Up/down choose
 * the action, left/right the slot, Enter starts listening: the next key (or
 * mouse button, or pad button) pressed is bound there (and taken away from
 * any other action that had it). While listening, Esc cancels and Backspace
 * empties the slot. RESET DEFAULTS puts this page's device back. On the
 * gamepad page B cancels and BACK empties the slot.
 *
 * The menu keys themselves (Enter, Esc, Backspace) can't be bound at all,
 * and the menu's arrows, W, S and the d-pad only to actions the game flags
 * INPUT_ACTION_MOVES, so the menus always work, whatever the player does
 * here; neither can the pad's B, Start or Guide.
 *
 * Changes go straight into app->input (so they work at once) and are copied
 * into the settings and saved when leaving the screen.
 * ============================================================================= */

#include "states/state.h"

#include <stdio.h>    /* snprintf */
#include "core/app.h"
#include "core/config.h"
#include "render/font.h"
#include "render/neon.h"
#include "core/tuning.h"   /* tune.*: the tuned numbers */

/* The rows: the game's rebindable actions in its list's order, then PAUSE,
 * then two buttons. Worked out from the list once (rows_count == 0 until then). */
static Action rows[ACTION_COUNT];
static int rows_count;

static void build_rows(void)
{
    rows_count = 0;
    for (int a = 0; a < ACTION_GAME_COUNT; a++) {
        if (input_action_rebindable((Action)a) && !(input_action_flags((Action)a) & INPUT_ACTION_HIDDEN)) rows[rows_count++] = (Action)a;
    }
    rows[rows_count++] = ACTION_MENU;
}

/* Row 0 picks the device (keyboard and mouse, or gamepad); the action rows follow. */
enum { ITEM_DEVICE = 0, FIRST_ACTION = 1 };
static int item_reset(void) { return FIRST_ACTION + rows_count; }
static int item_back(void)  { return item_reset() + 1; }
static int item_count(void) { return item_back() + 1; }

/* The slots of a row: two keys and a mouse button on the keyboard page
 * (PAUSE takes no mouse button), two pad buttons on the gamepad page. */
enum { MOUSE_SLOT = INPUT_KEYS_PER_ACTION };
static int slot_count(const App *app, Action action)
{
    return (app->screens.controls.pad || action == ACTION_MENU) ? INPUT_KEYS_PER_ACTION : INPUT_KEYS_PER_ACTION + 1;
}

/* The rows' spacing: the tuned one, or less when the game lists so many
 * actions that they would not fit above the notes at the bottom. */
/* The space under the DEVICE row for the column headings, in rows. */
#define HEADINGS_GAP 0.7f

static float row_height(void)
{
    const float room = tune.controls_note_y - tune.controls_menu_y - tune.controls_note_size * 2.0f;
    return SDL_min(tune.controls_row_height, room / ((float)item_count() + HEADINGS_GAP));
}

/* The action on menu row 'item' (only for FIRST_ACTION .. item_reset()-1). */
static Action row_action(int item)
{
    return rows[item - FIRST_ACTION];
}

static bool is_action_row(int item)
{
    return item >= FIRST_ACTION && item < item_reset();
}

static const Color HEADING    = { 1.0f, 0.25f, 0.8f, 1.0f };
static const Color HINT_COLOR = { 0.3f, 0.6f, 0.8f, 0.7f };
static const Color LISTEN     = { 1.0f, 0.55f, 0.1f, 1.0f };
static const Color SELECTED   = { 1.0f, 0.3f, 0.85f, 1.0f };   /* the selected row's words (as the menus' selected item) */
static const Color VALUE      = { 1.0f, 0.85f, 0.3f, 1.0f };   /* the selected slot */
static const Color ITEM       = { 0.3f, 0.9f, 1.0f, 1.0f };

static void controls_enter(App *app)
{
    build_rows();
    menu_init(&app->screens.controls.menu, item_count(), FIRST_ACTION);
    app->screens.controls.menu.row_height = row_height();   /* many rows: closer together than the standard */
    app->screens.controls.menu.text_size = SDL_min(tune.menu_text_size, row_height() * 0.6f);   /* and smaller words, so they never touch */
    app->screens.controls.menu.gap_after = ITEM_DEVICE;   /* room for the column headings under the DEVICE row */
    app->screens.controls.menu.gap = row_height() * HEADINGS_GAP;
    app->screens.controls.slot      = 0;
    app->screens.controls.listening = false;
    app->screens.controls.pad       = false;
}

/* Copies the bindings into the settings. Done after every change (M14
 * review: a window closed while on this screen used to save the old
 * bindings), and app_save writes them when leaving the screen. */
static void store_bindings(App *app)
{
    for (int a = 0; a < ACTION_COUNT; a++) {
        for (int b = 0; b < INPUT_KEYS_PER_ACTION; b++) {
            app->save.settings.keys[a][b] = (int)app->input.keys[a][b];
            app->save.settings.pads[a][b] = app->input.pads[a][b];
        }
        app->save.settings.mice[a] = input_mouse_binding(&app->input, (Action)a);
    }
}

/* BACK, Esc, the right mouse button: save the bindings and go back to the
 * screen this one was opened from. (Before engine 0.10 this saved but never
 * left: the screen could not be closed.) */
static void leave(App *app)
{
    store_bindings(app);
    app_save(app);
    app_ui_sound(app, SFX_MENU_SELECT);
    state_pop(app);
}

/* Listening on the gamepad page: the next fresh pad press decides (the
 * keyboard's Esc / Backspace work too). */
static void update_listening_pad(App *app)
{
    Action action = row_action(app->screens.controls.menu.selected);
    SDL_Scancode key = input_take_key(&app->input);
    int button = input_take_button(&app->input);
    if (key == SDL_SCANCODE_ESCAPE || button == SDL_GAMEPAD_BUTTON_EAST) {          /* cancel */
        app->screens.controls.listening = false;
        app_ui_sound(app, SFX_MENU_MOVE);
    } else if (key == SDL_SCANCODE_BACKSPACE || button == SDL_GAMEPAD_BUTTON_BACK) { /* empty */
        input_bind_button(&app->input, action, app->screens.controls.slot, INPUT_PAD_NONE);
        store_bindings(app);
        app->screens.controls.listening = false;
        app_ui_sound(app, SFX_MENU_SELECT);
    } else if (button == INPUT_PAD_NONE) {
        return;                                                                    /* nothing yet */
    } else if (input_bind_button(&app->input, action, app->screens.controls.slot, button)) {
        store_bindings(app);
        app->screens.controls.listening = false;
        app_ui_sound(app, SFX_MENU_SELECT);
    } else {
        app_ui_sound(app, SFX_DENIED);                                             /* Start, Guide */
    }
}

/* Listening for a key: the next fresh key press decides. */
static void update_listening(App *app)
{
    if (app->screens.controls.pad) {
        update_listening_pad(app);
        return;
    }
    Action action = row_action(app->screens.controls.menu.selected);
    SDL_Scancode key = input_take_key(&app->input);
    if (app->screens.controls.slot == MOUSE_SLOT) {          /* the mouse slot: a mouse button decides */
        const int button = input_take_mouse(&app->input);
        if (key == SDL_SCANCODE_ESCAPE) {
            app->screens.controls.listening = false;
            app_ui_sound(app, SFX_MENU_MOVE);
        } else if (key == SDL_SCANCODE_BACKSPACE || button != INPUT_MOUSE_NONE) {
            if (input_bind_mouse(&app->input, action, key == SDL_SCANCODE_BACKSPACE ? INPUT_MOUSE_NONE : button)) {
                store_bindings(app);
                app_ui_sound(app, SFX_MENU_SELECT);
            } else {
                app_ui_sound(app, SFX_DENIED);               /* PAUSE takes no mouse button */
            }
            app->screens.controls.listening = false;
        }
        return;
    }
    if (key == SDL_SCANCODE_UNKNOWN) return;
    if (key == SDL_SCANCODE_ESCAPE) {                       /* cancel */
        app->screens.controls.listening = false;
        app_ui_sound(app, SFX_MENU_MOVE);
    } else if (key == SDL_SCANCODE_BACKSPACE) {             /* empty this slot */
        input_bind_key(&app->input, action, app->screens.controls.slot, SDL_SCANCODE_UNKNOWN);
        store_bindings(app);
        app->screens.controls.listening = false;
        app_ui_sound(app, SFX_MENU_SELECT);
    } else if (input_bind_key(&app->input, action, app->screens.controls.slot, key)) {
        store_bindings(app);
        app->screens.controls.listening = false;
        app_ui_sound(app, SFX_MENU_SELECT);
    } else {
        app_ui_sound(app, SFX_DENIED);                      /* Enter, F9...: can't be bound */
    }
}

static void controls_update(App *app, float dt)
{
    if (app->screens.controls.listening) {
        update_listening(app);
        return;   /* no menu navigation while listening: arrows could be the new key */
    }
    Menu *m = &app->screens.controls.menu;
    menu_set_area(m, tune.controls_menu_y, tune.controls_menu_width);   /* the same place menu_draw puts the rows: the mouse can point at them */
    const MenuEvent menu_event = menu_update(m, &app->input, dt);
    switch (menu_event) {
    case MENU_EVENT_MOVED:
        if (is_action_row(m->selected)) {   /* PAUSE has no mouse slot */
            const int n = slot_count(app, row_action(m->selected));
            if (app->screens.controls.slot >= n) app->screens.controls.slot = n - 1;
        }
        app_ui_sound(app, SFX_MENU_MOVE);
        break;
    case MENU_EVENT_LEFT:
    case MENU_EVENT_RIGHT:
        if (m->selected == ITEM_DEVICE) {
            app->screens.controls.pad = !app->screens.controls.pad;          /* keyboard and mouse <-> gamepad */
            app->screens.controls.slot = 0;
            app_ui_sound(app, SFX_MENU_MOVE);
        } else if (is_action_row(m->selected)) {
            const int n = slot_count(app, row_action(m->selected)), step = (menu_event == MENU_EVENT_LEFT) ? n - 1 : 1;
            app->screens.controls.slot = (app->screens.controls.slot + step) % n;
            app_ui_sound(app, SFX_MENU_MOVE);
        }
        break;
    case MENU_EVENT_CONFIRM:
        if (m->selected == ITEM_DEVICE) {
            app->screens.controls.pad = !app->screens.controls.pad;
            app->screens.controls.slot = 0;
            app_ui_sound(app, SFX_MENU_MOVE);
        } else if (is_action_row(m->selected)) {
            app->screens.controls.listening = true;
            input_take_key(&app->input);      /* forget the Enter / A / click that started this */
            input_take_button(&app->input);
            input_take_mouse(&app->input);
            app_ui_sound(app, SFX_MENU_SELECT);
        } else if (m->selected == item_reset()) {
            if (app->screens.controls.pad) input_reset_buttons(&app->input);   /* only this page's device */
            else                   input_reset_keys(&app->input);
            store_bindings(app);
            app_ui_sound(app, SFX_MENU_SELECT);
        } else {
            leave(app);
        }
        break;
    case MENU_EVENT_BACK:
        leave(app);
        break;
    case MENU_EVENT_NONE:
        break;
    }
}

/* "SPACE" or "-" for an empty slot. SDL knows each key's name. */
static const char *key_name(SDL_Scancode key)
{
    if (key == SDL_SCANCODE_UNKNOWN) return "-";
    const char *name = SDL_GetScancodeName(key);
    return (name != NULL && name[0] != '\0') ? name : "?";
}

/* One slot's text: the binding, in < > when it is the selected slot of
 * the selected row, or what to press while listening for it. */
static void slot_text(const App *app, int row, int b, char *out, size_t size)
{
    const Action act = rows[row];
    const bool pad = app->screens.controls.pad;
    const char *name = b == MOUSE_SLOT ? input_mouse_name(input_mouse_binding(&app->input, act))
                     : pad ? input_button_name(app->input.pads[act][b]) : key_name(app->input.keys[act][b]);
    const bool here = FIRST_ACTION + row == app->screens.controls.menu.selected && b == app->screens.controls.slot;
    if (here && app->screens.controls.listening) snprintf(out, size, "%s", pad ? "< PRESS >" : b == MOUSE_SLOT ? "< CLICK >" : "< PRESS >");
    else if (here)                               snprintf(out, size, "< %s >", name);
    else                                         snprintf(out, size, "%s", name);
}

static void controls_draw(App *app, float alpha)
{
    (void)alpha;
    Renderer *r = &app->renderer;
    const float cx = (float)GAME_WIDTH * 0.5f;
    backdrop_draw(r, &app->art, app->ui_ticks, alpha, 1.0f, NULL);
    font_draw_text(r, "CONTROLS", vec2(cx, tune.controls_heading_y), tune.controls_heading_size, FONT_ALIGN_CENTER, HEADING);

    /* A table: the game's words for each action on the left, then one
     * column per slot, each under its heading. The menu (menu_draw) draws
     * the rows without values: it keeps the selection's chevrons and the
     * rows' places, where the mouse points. */
    const Menu *m = &app->screens.controls.menu;
    const bool pad = app->screens.controls.pad;
    const float row = m->row_height, top = tune.controls_menu_y, width = tune.controls_menu_width;
    /* The table is wider than the menu's own rows: the words, then three columns. */
    const float table = SDL_min((float)GAME_WIDTH - 160.0f, width * 1.45f), left = cx - table * 0.5f;
    const float size = SDL_min(tune.menu_text_size, row * 0.6f), head = SDL_max(size * 0.55f, 13.0f);
    const float col[3] = { left + table * 0.42f, left + table * 0.63f, left + table * 0.84f };
    const char *heads[3] = { pad ? "BUTTON 1" : "KEY 1", pad ? "BUTTON 2" : "KEY 2", "MOUSE" };
    const int columns = pad ? 2 : 3;
    for (int c = 0; c < columns; c++) {
        font_draw_text(r, heads[c], vec2(col[c], menu_row_y(m, top, FIRST_ACTION) - head - row * 0.25f), head, FONT_ALIGN_CENTER, HINT_COLOR);
    }
    static MenuItemView items[ACTION_COUNT + 4];   /* static: big enough for every action, kept off the stack */
    items[ITEM_DEVICE] = (MenuItemView){ .label = "DEVICE", .value = pad ? "< GAMEPAD >" : "< KEYBOARD AND MOUSE >" };
    for (int i = 0; i < rows_count; i++) items[FIRST_ACTION + i] = (MenuItemView){ .label = "" };
    items[item_reset()] = (MenuItemView){ .label = "RESET DEFAULTS" };
    items[item_back()]  = (MenuItemView){ .label = "BACK" };
    /* On an action row the chevrons go round the whole table, not the menu's narrower width. */
    Menu shown = *m;
    if (is_action_row(m->selected)) shown.selected = -1;
    menu_draw(&shown, r, items, top, width, app->ui_time);
    if (is_action_row(m->selected)) {
        const float ym = menu_row_y(m, top, m->selected) + size * 0.5f, k = head;
        const float lx = left - 24.0f, rx = left + table + 24.0f;
        neon_line(r, vec2(lx - k, ym - k), vec2(lx, ym), tune.menu_chevron_width, SELECTED);
        neon_line(r, vec2(lx - k, ym + k), vec2(lx, ym), tune.menu_chevron_width, SELECTED);
        neon_line(r, vec2(rx + k, ym - k), vec2(rx, ym), tune.menu_chevron_width, SELECTED);
        neon_line(r, vec2(rx + k, ym + k), vec2(rx, ym), tune.menu_chevron_width, SELECTED);
    }
    for (int i = 0; i < rows_count; i++) {
        const bool sel = FIRST_ACTION + i == m->selected;
        const float y = menu_row_y(m, top, FIRST_ACTION + i);
        font_draw_text(r, input_action_label(rows[i]), vec2(left, y), size, FONT_ALIGN_LEFT, sel ? SELECTED : ITEM);
        for (int b = 0; b < slot_count(app, rows[i]); b++) {
            char text[48];
            slot_text(app, i, b, text, sizeof text);
            const bool here = sel && b == app->screens.controls.slot;
            font_draw_text(r, text, vec2(col[b], y), size, FONT_ALIGN_CENTER, here ? (app->screens.controls.listening ? LISTEN : VALUE) : ITEM);
        }
    }

    const char *hint;
    if (app->screens.controls.listening && pad) hint = "PRESS THE NEW BUTTON   B: CANCEL   BACK: EMPTY";
    else if (app->screens.controls.listening && app->screens.controls.slot == MOUSE_SLOT) hint = "CLICK THE NEW MOUSE BUTTON   ESC: CANCEL   BACKSPACE: EMPTY";
    else if (app->screens.controls.listening) hint = "PRESS THE NEW KEY   ESC: CANCEL   BACKSPACE: EMPTY";
    else hint = "UP / DOWN: ACTION   LEFT / RIGHT: SLOT   ENTER: CHANGE   ESC: BACK";
    font_draw_text(r, hint, vec2(cx, tune.controls_hint_y), tune.controls_hint_size, FONT_ALIGN_CENTER, app->screens.controls.listening ? LISTEN : HINT_COLOR);
    font_draw_text(r, pad ? "B START AND GUIDE ALWAYS WORK THE MENUS   THE STICK ALWAYS MOVES"
                          : "MENU KEYS ARROWS ENTER ESC ALWAYS WORK",
                   vec2(cx, tune.controls_note_y), tune.controls_note_size, FONT_ALIGN_CENTER, HINT_COLOR);
}

const StateDef STATE_DEF_CONTROLS = {
    .name    = "controls",
    .overlay = false,
    .enter   = controls_enter,
    .update  = controls_update,
    .draw    = controls_draw,
};
