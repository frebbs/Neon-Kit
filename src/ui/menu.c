/* =============================================================================
 * ui/menu.c: menu navigation and drawing
 * ============================================================================= */

#include "ui/menu.h"

#include "core/config.h"
#include "core/math.h"
#include "render/font.h"
#include "render/neon.h"
#include "core/tuning.h"   /* tune.*: the tuned numbers */


/* Directions as small numbers, so "the same as last tick" is one compare. */
enum { DIR_NONE, DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT };

static const Color COLOR_ITEM     = { 0.35f, 0.75f, 0.9f, 1.0f };
static const Color COLOR_SELECTED = { 1.0f, 0.3f, 0.85f, 1.0f };
static const Color COLOR_VALUE    = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color COLOR_BAR_OFF  = { 0.12f, 0.18f, 0.25f, 1.0f };

void menu_init(Menu *m, int count, int selected)
{
    m->count        = count;
    m->selected     = (selected >= 0 && selected < count) ? selected : 0;
    m->held         = DIR_NONE;
    m->repeat_timer = 0.0f;
    m->mouse_parked = true;    /* a pointer that happens to lie on a row must not pick it as the menu opens */
    m->park_known   = false;
}

/* A key was used: the pointer selects nothing until it moves well away from where it is now. */
static void park_mouse(Menu *m, const Input *in)
{
    m->mouse_parked = true;
    m->park_known = in->mouse_seen;
    m->park_x = in->mouse_x;
    m->park_y = in->mouse_y;
}

void menu_set_area(Menu *m, float top_y, float width)
{
    m->area_set   = true;
    m->area_top   = top_y;
    m->area_width = width;
}

/* The size of the rows' words: the menu's own, or the standard. */
static float text_size(const Menu *m)
{
    return m->text_size > 0.0f ? m->text_size : tune.menu_text_size;
}

float menu_row_y(const Menu *m, float top_y, int i)
{
    const float row = (m->row_height > 0.0f) ? m->row_height : tune.menu_row_height;
    const float gap = (m->gap > 0.0f && i > m->gap_after) ? m->gap : 0.0f;
    return top_y + (float)i * row + gap;
}

int menu_row_at(const Menu *m, float x, float y)
{
    if (!m->area_set || m->count <= 0) return -1;
    const float row = (m->row_height > 0.0f) ? m->row_height : tune.menu_row_height;
    /* A row's text is drawn from its top; the band that counts as "on the
     * row" is one row high and centred on the text. Menus with no width
     * of their own (centred words) get a band 700 wide. */
    const float half = ((m->area_width > 0.0f) ? m->area_width : 700.0f) * 0.5f + 60.0f;
    const float first = m->area_top + text_size(m) * 0.5f - row * 0.5f;
    if (x < (float)GAME_WIDTH * 0.5f - half || x > (float)GAME_WIDTH * 0.5f + half || y < first) return -1;
    /* Each row's band, from where it is drawn (a gap between rows belongs to none). */
    for (int i = 0; i < m->count; i++) {
        const float band = menu_row_y(m, first, i);
        if (y >= band && y < band + row) return i;
    }
    return -1;
}

/* The mouse's part of menu_update: MENU_EVENT_NONE if it did nothing. */
static MenuEvent read_mouse(Menu *m, const Input *in)
{
    if (!m->area_set || !in->mouse_seen) return MENU_EVENT_NONE;
    if (in->mouse_pressed[INPUT_MOUSE_RIGHT]) return MENU_EVENT_BACK;
    const int row = menu_row_at(m, in->mouse_x, in->mouse_y);
    if (row < 0 && !m->mouse_parked) return MENU_EVENT_NONE;
    if (row >= 0 && in->mouse_pressed[INPUT_MOUSE_LEFT]) {
        m->selected = row;
        m->mouse_parked = false;
        return MENU_EVENT_CONFIRM;
    }
    if (m->mouse_parked) {
        if (!m->park_known) {              /* first sight of the pointer since the menu opened: this is where it lies */
            m->park_known = true;
            m->park_x = in->mouse_x;
            m->park_y = in->mouse_y;
        }
        const float dx = in->mouse_x - m->park_x, dy = in->mouse_y - m->park_y;
        if (dx * dx + dy * dy < MENU_MOUSE_WAKE * MENU_MOUSE_WAKE) return MENU_EVENT_NONE;
        m->mouse_parked = false;
    }
    /* Only a MOVING pointer selects: one left lying on a row must not
     * fight the keys. */
    if (row >= 0 && in->mouse_moved && row != m->selected) {
        m->selected = row;
        return MENU_EVENT_MOVED;
    }
    return MENU_EVENT_NONE;
}

/* Which direction is pushed this tick (vertical wins over horizontal). */
static int read_direction(const Input *in)
{
    if (in->menu_y < -tune.menu_stick_threshold) return DIR_UP;     /* fixed menu keys too */
    if (in->menu_y >  tune.menu_stick_threshold) return DIR_DOWN;
    if (in->menu_x < -tune.menu_stick_threshold) return DIR_LEFT;    /* fixed menu keys (M10): never rebound */
    if (in->menu_x >  tune.menu_stick_threshold) return DIR_RIGHT;
    return DIR_NONE;
}

MenuEvent menu_update(Menu *m, const Input *input, float dt)
{
    if (input_pressed(input, ACTION_BACK) || input_pressed(input, ACTION_MENU)) {
        return MENU_EVENT_BACK;
    }
    if (input_confirm_pressed(input)) {   /* Enter, pad A, and the game's actions that confirm (by default FIRE and JUMP: Ctrl and Space) */
        park_mouse(m, input);
        return MENU_EVENT_CONFIRM;
    }

    const MenuEvent by_mouse = read_mouse(m, input);
    if (by_mouse != MENU_EVENT_NONE) return by_mouse;

    /* A direction "fires" when first pushed, then again every
     * REPEAT_INTERVAL once it has been held for REPEAT_DELAY. */
    int dir = read_direction(input);
    bool fire = false;
    if (dir != m->held) {
        fire = (dir != DIR_NONE);
        m->repeat_timer = tune.menu_repeat_delay;
    } else if (dir != DIR_NONE) {
        m->repeat_timer -= dt;
        if (m->repeat_timer <= 0.0f) {
            fire = true;
            m->repeat_timer += tune.menu_repeat_interval;
        }
    }
    m->held = dir;
    if (!fire || m->count <= 0) {
        return MENU_EVENT_NONE;
    }
    park_mouse(m, input);

    switch (dir) {
    case DIR_UP:
        /* '+ count' before '%' keeps the result positive: in C, -1 % 5 is -1. */
        m->selected = (m->selected - 1 + m->count) % m->count;
        return MENU_EVENT_MOVED;
    case DIR_DOWN:
        m->selected = (m->selected + 1) % m->count;
        return MENU_EVENT_MOVED;
    case DIR_LEFT:
        return MENU_EVENT_LEFT;
    case DIR_RIGHT:
        return MENU_EVENT_RIGHT;
    default:
        return MENU_EVENT_NONE;
    }
}

/* A row of 'max' small blocks with the first 'lit' bright: a volume bar. */
static void draw_bar(Renderer *r, float right_x, float y, float height, int lit, int max, Color on)
{
    const float block = tune.menu_bar_block, gap = tune.menu_bar_gap;
    float x = right_x - (float)max * (block + gap) + gap + block * 0.5f;
    for (int i = 0; i < max; i++) {
        Color c = (i < lit) ? color_scale(on, tune.menu_bar_on_brightness) : COLOR_BAR_OFF;
        renderer_rect(r, vec2(x, y), block, height, c);
        x += block + gap;
    }
}

void menu_draw(const Menu *m, Renderer *r, const MenuItemView *items, float top_y,
               float width, float time)
{
    const float cx = (float)GAME_WIDTH * 0.5f;
    const float ts = text_size(m);

    for (int i = 0; i < m->count; i++) {
        const MenuItemView *item = &items[i];   /* pointer to element i of the caller's array */
        bool  sel = (i == m->selected);
        float y   = menu_row_y(m, top_y, i);
        Color c   = sel ? COLOR_SELECTED : COLOR_ITEM;

        bool has_value = (item->value != NULL || item->bar_max > 0);
        if (width > 0.0f && has_value) {
            float left = cx - width * 0.5f, right = cx + width * 0.5f;
            font_draw_text(r, item->label, vec2(left, y), ts, FONT_ALIGN_LEFT, c);
            if (item->bar_max > 0) {
                draw_bar(r, right, y + ts * 0.5f, ts, item->bar, item->bar_max, COLOR_VALUE);
            } else {
                font_draw_text(r, item->value, vec2(right, y), ts, FONT_ALIGN_RIGHT,
                               sel ? COLOR_VALUE : COLOR_ITEM);
            }
        } else {
            font_draw_text(r, item->label, vec2(cx, y), ts, FONT_ALIGN_CENTER, c);
        }

        if (sel) {
            /* Pulsing chevrons either side of the selected row. */
            float half = (width > 0.0f && has_value)
                       ? width * 0.5f
                       : font_text_width(item->label, ts) * 0.5f;
            float pulse = tune.menu_chevron_pulse_base + tune.menu_chevron_pulse_amp * SDL_sinf(time * tune.menu_chevron_pulse_speed);
            float ym = y + ts * 0.5f;
            float lx = cx - half - tune.menu_chevron_gap - pulse, rx = cx + half + tune.menu_chevron_gap + pulse;
            neon_line(r, vec2(lx - tune.menu_chevron_size, ym - tune.menu_chevron_size), vec2(lx, ym), tune.menu_chevron_width, COLOR_SELECTED);
            neon_line(r, vec2(lx - tune.menu_chevron_size, ym + tune.menu_chevron_size), vec2(lx, ym), tune.menu_chevron_width, COLOR_SELECTED);
            neon_line(r, vec2(rx + tune.menu_chevron_size, ym - tune.menu_chevron_size), vec2(rx, ym), tune.menu_chevron_width, COLOR_SELECTED);
            neon_line(r, vec2(rx + tune.menu_chevron_size, ym + tune.menu_chevron_size), vec2(rx, ym), tune.menu_chevron_width, COLOR_SELECTED);
        }
    }
}
