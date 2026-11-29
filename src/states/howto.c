/* =============================================================================
 * states/howto.c: HOW TO PLAY: pages of rows
 *
 * From the title. LEFT / RIGHT turn the page, ESC or ENTER goes back. The
 * pages themselves (their words and sprites) are the GAME's: see
 * states/howto.h and the game's game/howto_pages.c. This file only knows how
 * to turn pages and draw a row: a KEYS row asks the App's Input for the
 * player's keys every frame, so it says what is bound NOW, and a row whose
 * image is not loaded asks the game's GAME_HOWTO_PICTURE hook for its shape.
 * ============================================================================= */

#include "states/state.h"
#include "ui/theme.h"   /* the colours by role (engine 0.28) */

#include <SDL3/SDL.h>
#include "core/app.h"
#include "core/config.h"
#include "game/game_info.h"   /* GAME_HOWTO_PICTURE, if the game has one */
#include "game/backdrop.h"
#include "states/howto.h"
#include "core/tuning.h"
#include "render/font.h"
#include "render/neon.h"

/* The game's pages (borrowed: a static table in the game's code). */
static const HowtoPage *pages(void)
{
    int count;
    return game_howto_pages(&count);
}

int howto_page_count(void)
{
    int count;
    game_howto_pages(&count);
    return count;
}

const char *howto_title(int page)
{
    return (page >= 0 && page < howto_page_count()) ? pages()[page].title : "";
}

int howto_line_count(int page)
{
    return (page >= 0 && page < howto_page_count()) ? pages()[page].row_count : 0;
}

const char *howto_line(int page, int line)
{
    if (page < 0 || page >= howto_page_count() || line < 0 || line >= pages()[page].row_count) return "";
    return pages()[page].rows[line].text;
}

const char *howto_name(int page, int line)
{
    if (page < 0 || page >= howto_page_count() || line < 0 || line >= pages()[page].row_count) return "";
    return pages()[page].rows[line].name;
}

bool howto_has_icon(int page, int line)
{
    if (page < 0 || page >= howto_page_count() || line < 0 || line >= pages()[page].row_count) return false;
    return pages()[page].rows[line].icon < ART_COUNT;   /* ART_COUNT and the KEYS values past it are text rows */
}

/* The action a KEYS icon carries, or -1: the reverse of HOWTO_KEYS_OF. */
static int keys_action_of(ArtId icon)
{
    const int a = (int)icon - (int)ART_COUNT - 1;
    return (a >= 0 && a < (int)ACTION_COUNT) ? a : -1;
}

bool howto_keys_action(int page, int line, Action *action)
{
    if (page < 0 || page >= howto_page_count() || line < 0 || line >= pages()[page].row_count) return false;
    const int a = keys_action_of(pages()[page].rows[line].icon);
    if (a < 0) return false;
    *action = (Action)a;
    return true;
}

/* Adds 'word' to the string in 'out' (capitals), " OR " first unless it is
 * the first word. SDL_strlcat never writes past 'size' bytes and always
 * ends the string, so a long list is cut short, never overflows. */
static void add_word(char *out, size_t size, const char *word)
{
    if (out[0] != '\0') SDL_strlcat(out, " OR ", size);
    const size_t start = SDL_strlen(out);
    SDL_strlcat(out, word, size);
    for (char *p = out + start; *p != '\0'; p++) *p = (char)SDL_toupper((unsigned char)*p);
}

const char *howto_keys_words(const Input *in, Action action, char *out, size_t size)
{
    if (size == 0) return out;
    out[0] = '\0';
    if ((int)action < 0 || action >= ACTION_COUNT) {
        SDL_strlcpy(out, "-", size);
        return out;
    }
    for (int slot = 0; slot < INPUT_KEYS_PER_ACTION; slot++) {
        const SDL_Scancode key = in->keys[action][slot];
        const char *name = key != SDL_SCANCODE_UNKNOWN ? SDL_GetScancodeName(key) : NULL;   /* SDL's static string: "Left Ctrl" */
        if (name != NULL && name[0] != '\0') add_word(out, size, name);
    }
    const int mouse = input_mouse_binding(in, action);
    if (mouse != INPUT_MOUSE_NONE) add_word(out, size, input_mouse_name(mouse));
    if (out[0] == '\0') SDL_strlcpy(out, "-", size);
    return out;
}

const char *howto_key_words(const Input *in, int page, int line, char *out, size_t size)
{
    if (size == 0) return out;
    out[0] = '\0';
    if (page < 0 || page >= howto_page_count() || line < 0 || line >= pages()[page].row_count) return out;
    const HowtoRow *row = &pages()[page].rows[line];
    if (row->icon < ART_COUNT) return out;   /* a row with a sprite has no key column */
    const char *name = row->name != NULL ? row->name : "";
    Action action;
    if (!howto_keys_action(page, line, &action)) {   /* a plain text row: its name */
        SDL_strlcpy(out, name, size);
        return out;
    }
    char keys[96];   /* on the stack: lives until this function returns, so it is copied into 'out' */
    howto_keys_words(in, action, keys, sizeof keys);
    SDL_snprintf(out, size, "%s%s%s", name, name[0] != '\0' ? " " : "", keys);
    return out;
}

float howto_key_column(const Input *in, int page)
{
    float widest = -1.0f;
    for (int i = 0; i < howto_line_count(page); i++) {
        if (howto_has_icon(page, i)) continue;
        char words[128];
        widest = SDL_max(widest, font_text_width(howto_key_words(in, page, i, words, sizeof words), tune.howto_name_size));
    }
    return widest < 0.0f ? 0.0f : widest + (float)HOWTO_KEY_GAP;
}

#define HINT_COLOR  color_with_alpha(ui_theme()->hint, 0.8f)
#define TEXT_COLOR  (ui_theme()->text)
#define HEADING     (ui_theme()->heading)

static void howto_enter(App *app)
{
    app->screens.howto.page = 0;
    menu_init(&app->screens.howto.menu, 1, 0);   /* only for its key handling */
}

static void howto_update(App *app, float dt)
{
    HowtoScreen *h = &app->screens.howto;
    switch (menu_update(&h->menu, &app->input, dt)) {
    case MENU_EVENT_LEFT:
        h->page = (h->page + howto_page_count() - 1) % howto_page_count();
        app_ui_sound(app, SFX_MENU_MOVE);
        break;
    case MENU_EVENT_RIGHT:
        h->page = (h->page + 1) % howto_page_count();
        app_ui_sound(app, SFX_MENU_MOVE);
        break;
    case MENU_EVENT_BACK:
    case MENU_EVENT_CONFIRM:
        app_ui_sound(app, SFX_MENU_SELECT);
        state_pop(app);
        break;
    case MENU_EVENT_MOVED:
    case MENU_EVENT_NONE:
        break;
    }
}

/* A circle of 'radius' round 'c' drawn as a closed outline (a row with 'ring' set). */
static void draw_ring(Renderer *r, Vec2 c, float radius, Color col)
{
    enum { POINTS = 14 };
    Vec2 pts[POINTS];
    for (int i = 0; i < POINTS; i++) {
        const float a = (float)i / (float)POINTS * 2.0f * SDL_PI_F;
        pts[i] = vec2(SDL_cosf(a) * radius, SDL_sinf(a) * radius);
    }
    neon_poly(r, pts, POINTS, c, 2.5f, col);
}

/* The picture of a row whose image is not loaded: the game's vector shape
 * if it draws one (GAME_HOWTO_PICTURE), else a bright dot. */
static void draw_shape(Renderer *r, const HowtoRow *row, Vec2 c, float t)
{
    bool drawn = false;
#ifdef GAME_HOWTO_PICTURE
    drawn = GAME_HOWTO_PICTURE(r, row, c.x, c.y, tune.howto_icon_size, t);
#else
    (void)t;
#endif
    if (!drawn) renderer_glow(r, c, tune.howto_icon_size * 0.3f, color_scale(row->color, 1.6f));
}

/* One row: a dark panel with a coloured accent bar, the sprite in a soft
 * glow of the row's colour, the name over the line of text. A text row (no
 * sprite) has the key on the left and its meaning 'key_column' px further
 * right; 'key' is what goes on the left (its name, or a KEYS row's keys).
 * 'y' is the row's middle; font_draw_text wants the TOP of the letters. */
static void draw_row(Renderer *r, const Art *art, const HowtoRow *row, const char *key, float key_column, float y, float t)
{
    const float left = tune.howto_left, width = (float)GAME_WIDTH - 2.0f * left, h = tune.howto_row_height;
    renderer_rect(r, vec2((float)GAME_WIDTH * 0.5f, y), width, h, (Color){ 0.03f, 0.08f, 0.14f, 0.62f });
    renderer_rect(r, vec2(left + 3.0f, y), 6.0f, h, color_scale(row->color, 1.2f));   /* the accent bar */
    if (row->icon >= ART_COUNT) {   /* a text row, or a KEYS row */
        font_draw_text(r, key, vec2(left + 40.0f, y - tune.howto_name_size * 0.5f), tune.howto_name_size, FONT_ALIGN_LEFT, row->color);
        font_draw_text(r, row->text, vec2(left + 40.0f + key_column, y - tune.howto_size * 0.5f), tune.howto_size, FONT_ALIGN_LEFT, TEXT_COLOR);
        return;
    }
    const Vec2 c = vec2(left + 36.0f + tune.howto_icon_size * 0.5f, y);
    renderer_glow(r, c, tune.howto_icon_size * 0.95f, color_with_alpha(row->color, 0.28f + 0.08f * SDL_sinf(t * 2.0f + y * 0.05f)));
    const Texture *tex = art_get(art, row->icon);
    if (tex != NULL) {
        const float fit = tune.howto_icon_size / (float)SDL_max(tex->width, tex->height);
        renderer_sprite(r, tex, c, (float)tex->width * fit, (float)tex->height * fit, 0.0f, row->tint);
    } else {
        draw_shape(r, row, c, t);   /* no art (or GRAPHICS = VECTORS): the game's shape, or a dot */
    }
    if (row->ring) draw_ring(r, c, tune.howto_icon_size * 0.62f, color_scale(row->color, 1.4f));
    const float x = HOWTO_TEXT_X;
    font_draw_text(r, row->name, vec2(x, y - h * 0.5f + 7.0f), tune.howto_name_size, FONT_ALIGN_LEFT, row->color);
    font_draw_text(r, row->text, vec2(x, y + 12.0f), tune.howto_size, FONT_ALIGN_LEFT, TEXT_COLOR);
}

static void howto_draw(App *app, float alpha)
{
    Renderer *r = &app->renderer;
    const HowtoScreen *h = &app->screens.howto;
    const HowtoPage *page = &pages()[h->page];
    const float cx = (float)GAME_WIDTH * 0.5f;
    backdrop_draw_title(r, &app->art, app->ui_ticks, alpha);
    backdrop_draw(r, &app->art, app->ui_ticks, alpha, 1.0f, NULL);
    renderer_rect(r, vec2(cx, (float)GAME_HEIGHT * 0.5f), (float)GAME_WIDTH, (float)GAME_HEIGHT, (Color){ 0.0f, 0.0f, 0.0f, 0.35f });   /* calms the backdrop behind the text */
    font_draw_text(r, "HOW TO PLAY", vec2(cx, tune.howto_heading_y), tune.howto_heading_size, FONT_ALIGN_CENTER, HEADING);
    /* The page: its title in its own colour with a line under it, and what it is about. */
    const float ty = tune.howto_heading_y + tune.howto_heading_size * 1.45f;
    const float tw = font_text_width(page->title, tune.howto_title_size) * 0.5f;
    font_draw_text(r, page->title, vec2(cx, ty), tune.howto_title_size, FONT_ALIGN_CENTER, page->color);
    neon_line(r, vec2(cx - tw - 24.0f, ty + tune.howto_title_size * 1.25f), vec2(cx + tw + 24.0f, ty + tune.howto_title_size * 1.25f), 2.5f, color_scale(page->color, 0.9f));
    font_draw_text(r, page->subtitle, vec2(cx, ty + tune.howto_title_size * 1.6f), tune.howto_size, FONT_ALIGN_CENTER, HINT_COLOR);
    /* Arrows at the sides of the title say there are more pages. */
    font_draw_text(r, "<", vec2(cx - tw - 90.0f, ty), tune.howto_title_size, FONT_ALIGN_CENTER, HINT_COLOR);
    font_draw_text(r, ">", vec2(cx + tw + 90.0f, ty), tune.howto_title_size, FONT_ALIGN_CENTER, HINT_COLOR);
    /* The key column is sized from this page's words as the player's keys
     * are now (a rebinding on the controls screen shows here at once). */
    const float key_column = howto_key_column(&app->input, h->page);
    for (int i = 0; i < page->row_count; i++) {
        char key[128];   /* this row's key words, made fresh each frame */
        howto_key_words(&app->input, h->page, i, key, sizeof key);
        draw_row(r, &app->art, &page->rows[i], key, key_column, tune.howto_top + (float)i * tune.howto_step, app->ui_time);
    }
    /* A dot for each page, the current one lit in its colour. */
    for (int p = 0; p < howto_page_count(); p++) {
        const Vec2 d = vec2(cx + ((float)p - (float)(howto_page_count() - 1) * 0.5f) * 34.0f, tune.howto_hint_y - 30.0f);
        renderer_glow(r, d, p == h->page ? 12.0f : 6.0f, p == h->page ? color_scale(page->color, 1.5f) : color_with_alpha(HINT_COLOR, 0.6f));
    }
    font_draw_text(r, "LEFT / RIGHT: PAGE   ESC: BACK", vec2(cx, tune.howto_hint_y), tune.title_hint_size, FONT_ALIGN_CENTER, HINT_COLOR);
}

const StateDef STATE_DEF_HOWTO = {
    .name    = "howto",
    .overlay = false,
    .enter   = howto_enter,
    .update  = howto_update,
    .draw    = howto_draw,
};
