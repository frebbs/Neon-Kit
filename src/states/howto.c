/* =============================================================================
 * states/howto.c: HOW TO PLAY (M13, redone 2026-11-28): six pages of rows
 *
 * From the title. LEFT / RIGHT turn the page, ESC or ENTER goes back. Each
 * page is a coloured heading and up to eight ROWS. A row is a sprite (the
 * same one the game draws), a name in its own colour, and a line saying what
 * it is and does; the controls page has no sprite, only the key in gold and
 * what it does beside it. The last page says WHEN power-ups drop.
 *
 * The words live in one table (HOWTO_PAGES). They may only use the characters
 * the vector font has (A-Z 0-9 - + . : ! < > / % and space: no commas,
 * brackets or apostrophes); a test checks that, and that every row fits.
 * ============================================================================= */

#include "states/state.h"

#include <SDL3/SDL.h>
#include "core/app.h"
#include "core/config.h"
#include "game/backdrop.h"
#include "game/tuning.h"
#include "render/font.h"
#include "render/neon.h"

enum { HOWTO_ROWS_MAX = 8 };

typedef struct HowtoRow {
    ArtId       icon;      /* its sprite; ART_COUNT = a text row (the controls page) */
    Color       tint;      /* multiplies the sprite (a Phase Coil is the ordinary bead in ice blue) */
    Color       color;     /* the name's colour and the row's accent */
    bool        ring;      /* an Elite: a magenta ring round the sprite */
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

static const HowtoPage HOWTO_PAGES[HOWTO_PAGE_COUNT] = {
    { "CONTROLS", "KEYS AND WHAT THEY DO", { 0.3f, 0.9f, 1.0f, 1.0f }, 8, {
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "ARROWS OR WASD", "MOVE THE PRUNER IN THE ROOT ZONE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "HOLD SPACE", "FIRE. ONE SHOT AT A TIME UNTIL YOU FIND POWER-UPS" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "SHIFT", "SLIP DASH. A QUICK HOP THAT NOTHING CAN HIT" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "E OR C", "USE THE FIRST SPECIAL IN YOUR RACK" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "TAP SPACE", "WHEN THE LANCE IS CHARGED: A BEAM THROUGH EVERYTHING" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "BREAK CRYSTALS", "EVERY ONE YOU BREAK CHARGES THE LANCE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "ESC", "PAUSE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "SETTINGS", "CONTROLS CHANGES THE KEYS. A GAMEPAD WORKS TOO" },
    } },
    { "CRYSTALS", "WHAT GROWS IN THE FIELD", { 0.3f, 0.9f, 1.0f, 1.0f }, 6, {
        { ART_CRYSTAL, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.9f, 1.0f, 1.0f }, false, "CRYSTAL", "THREE HITS TO BREAK. A SHOT COIL SEGMENT LEAVES ONE" },
        { ART_CRYSTAL_LUMEN, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "LUMEN", "PAYS AT THE END OF A WAVE. KEEP IT AWAY FROM COILS" },
        { ART_CRYSTAL_BLOOM, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.55f, 0.25f, 1.0f }, false, "BLOOM", "BURSTS WHEN BROKEN AND SETS OFF ITS NEIGHBOURS" },
        { ART_CRYSTAL_MIRROR, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.85f, 0.95f, 1.0f, 1.0f }, false, "MIRROR", "TURNS YOUR SHOT AWAY AT AN ANGLE" },
        { ART_CRYSTAL_THORN, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.8f, 0.55f, 1.0f, 1.0f }, false, "THORN", "ARMOURED. TAKES MANY MORE HITS" },
        { ART_CRYSTAL_BLIGHT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.6f, 1.0f, 0.35f, 1.0f }, false, "BLIGHT", "GREEN ROT THAT SPREADS. A SHOT CLEANSES IT" },
    } },
    { "COILS AND CREATURES", "WHO IS COMING", { 1.0f, 0.35f, 0.85f, 1.0f }, 8, {
        { ART_COIL_HEAD_ARMOURED, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.65f, 0.3f, 1.0f }, false, "ARMOURED COIL", "SHOOT THE PLATE ON ITS HEAD FIRST" },
        { ART_COIL_SEGMENT, { 0.55f, 0.85f, 1.0f, 1.0f }, { 0.55f, 0.85f, 1.0f, 1.0f }, false, "PHASE COIL", "PALE GHOST SEGMENTS LET YOUR SHOTS PASS THROUGH" },
        { ART_COIL_SEGMENT, { 0.6f, 1.0f, 0.35f, 1.0f }, { 0.6f, 1.0f, 0.35f, 1.0f }, false, "ROOT COIL", "WALKS THROUGH CRYSTALS AND ROTS THEM" },
        { ART_MOTH, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "LANTERN MOTH", "EATS CRYSTALS. SHOOT IT FOR POINTS" },
        { ART_SOWER, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.6f, 1.0f, 0.35f, 1.0f }, false, "SOWER", "DROPS SEEDS THAT SPROUT. SHOOT THE SEEDS FIRST" },
        { ART_WISP, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.8f, 0.55f, 1.0f, 1.0f }, false, "BLIGHT WISP", "INFECTS CRYSTALS. SHOOT IT DOWN" },
        { ART_WEAVER, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.85f, 0.95f, 1.0f, 1.0f }, false, "WEAVER", "SPINS THREADS THAT STOP SHOTS. CUT AN ANCHOR" },
        { ART_MOTH, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.35f, 0.85f, 1.0f }, true, "ELITE", "BIGGER AND TOUGHER. ALWAYS DROPS A CAPSULE" },
    } },
    { "WEAPONS AND SURGES", "TIMED WEAPONS AND RARE BURSTS OF POWER", { 1.0f, 0.85f, 0.3f, 1.0f }, 8, {
        { ART_CAPSULE_RAPID, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.9f, 1.0f, 1.0f }, false, "RAPID", "MORE SHOTS IN THE AIR AND FASTER. LEVEL UP TO 3" },
        { ART_CAPSULE_SPREAD, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.35f, 0.85f, 1.0f }, false, "SPREAD", "A FAN OF SHOTS. LEVEL UP TO 3" },
        { ART_CAPSULE_LANCE, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "LANCE+", "THE LANCE CHARGES SOONER AND HITS WIDER" },
        { ART_CAPSULE_PIERCE, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.6f, 1.0f, 0.35f, 1.0f }, false, "PIERCE", "SHOTS GO THROUGH SEGMENTS. LEVEL UP TO 3" },
        { ART_SURGE_OVERDRIVE, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.75f, 0.2f, 1.0f }, false, "OVERDRIVE", "SURGE. MANY MORE FAST PIERCING SHOTS AND DOUBLE SCORE" },
        { ART_SURGE_CHAIN, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.4f, 0.25f, 1.0f }, false, "CHAIN REACTION", "SURGE. EVERY SEGMENT YOU DESTROY BLOWS UP ITS NEIGHBOURS" },
        { ART_SURGE_BEAM, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.85f, 0.95f, 1.0f, 1.0f }, false, "LANCE STORM", "SURGE. THE LANCE FIRES BY ITSELF AGAIN AND AGAIN" },
        { ART_SURGE_GHOST, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.8f, 0.55f, 1.0f, 1.0f }, false, "GHOST FORM", "SURGE. NOTHING CAN HURT YOU. ONLY A FEW SECONDS" },
    } },
    { "SPECIALS", "YOU HOLD THREE. E USES THE FIRST", { 0.4f, 1.0f, 0.9f, 1.0f }, 7, {
        { ART_SPECIAL_PRUNE, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.6f, 1.0f, 0.35f, 1.0f }, false, "PRUNE WAVE", "CLEARS EVERY CRYSTAL IN THE ROOT ZONE" },
        { ART_SPECIAL_MINE, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.55f, 0.25f, 1.0f }, false, "SEED MINE", "LEAVE IT. A COIL HEAD THAT TOUCHES IT LOSES SEGMENTS" },
        { ART_SPECIAL_STASIS, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.55f, 0.85f, 1.0f, 1.0f }, false, "STASIS", "FREEZES THE COILS FOR A FEW SECONDS" },
        { ART_SPECIAL_BURST, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "LUMEN BURST", "A BLAST ALL AROUND YOU" },
        { ART_SPECIAL_DRONE, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.8f, 0.55f, 1.0f, 1.0f }, false, "GUARDIAN", "A DRONE CIRCLES YOU AND DESTROYS WHAT IT TOUCHES" },
        { ART_SPECIAL_ARC, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 0.4f, 1.0f }, false, "ARC", "LIGHTNING STRIKES THE NEAREST SEGMENTS" },
        { ART_SPECIAL_SHIELD, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.4f, 1.0f, 0.9f, 1.0f }, false, "SHIELD", "ABSORBS THE NEXT HIT THAT WOULD DESTROY YOU" },
    } },
    { "WHEN THEY DROP", "HOW TO GET POWER-UPS", { 1.0f, 0.85f, 0.3f, 1.0f }, 8, {
        { ART_COIL_HEAD, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.35f, 0.85f, 1.0f }, false, "COIL HEADS", "EVERY HEAD YOU DESTROY MAY DROP A CAPSULE" },
        { ART_CAPSULE_SPREAD, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.9f, 1.0f, 1.0f }, false, "A LONG DRY SPELL", "THE LONGER SINCE THE LAST DROP THE BETTER THE CHANCE" },
        { ART_CRYSTAL_LUMEN, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "FLAWLESS WAVE", "CLEAR A WAVE WITHOUT LOSING A LIFE AND ONE FALLS" },
        { ART_MOTH, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.6f, 1.0f, 0.35f, 1.0f }, false, "CREATURES", "A SHOT MOTH SOWER WISP OR WEAVER MAY DROP ONE" },
        { ART_MOTH, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.35f, 0.85f, 1.0f }, true, "ELITES", "ALWAYS DROP ONE. OFTEN A SURGE" },
        { ART_WYRM_HEAD, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.75f, 0.2f, 1.0f }, false, "GUARDIANS", "ALWAYS DROP A SURGE. THE BIG PRIZE" },
        { ART_SURGE_OVERDRIVE, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.75f, 0.2f, 1.0f }, false, "SURGES", "THE RAREST CAPSULE. THEY LAST ONLY SECONDS" },
        { ART_CAPSULE_RAPID, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.85f, 0.95f, 1.0f, 1.0f }, false, "PICKING UP", "WALK INTO IT. IT FADES AFTER A FEW SECONDS" },
    } },
};

const char *howto_title(int page)
{
    return (page >= 0 && page < HOWTO_PAGE_COUNT) ? HOWTO_PAGES[page].title : "";
}

int howto_line_count(int page)
{
    return (page >= 0 && page < HOWTO_PAGE_COUNT) ? HOWTO_PAGES[page].row_count : 0;
}

const char *howto_line(int page, int line)
{
    if (page < 0 || page >= HOWTO_PAGE_COUNT || line < 0 || line >= HOWTO_PAGES[page].row_count) return "";
    return HOWTO_PAGES[page].rows[line].text;
}

const char *howto_name(int page, int line)
{
    if (page < 0 || page >= HOWTO_PAGE_COUNT || line < 0 || line >= HOWTO_PAGES[page].row_count) return "";
    return HOWTO_PAGES[page].rows[line].name;
}

bool howto_has_icon(int page, int line)
{
    if (page < 0 || page >= HOWTO_PAGE_COUNT || line < 0 || line >= HOWTO_PAGES[page].row_count) return false;
    return HOWTO_PAGES[page].rows[line].icon != ART_COUNT;
}

static const Color HINT_COLOR  = { 0.3f, 0.6f, 0.8f, 0.8f };
static const Color TEXT_COLOR  = { 0.75f, 0.92f, 1.0f, 1.0f };
static const Color HEADING     = { 1.0f, 0.25f, 0.8f, 1.0f };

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
        h->page = (h->page + HOWTO_PAGE_COUNT - 1) % HOWTO_PAGE_COUNT;
        app_ui_sound(app, SFX_MENU_MOVE);
        break;
    case MENU_EVENT_RIGHT:
        h->page = (h->page + 1) % HOWTO_PAGE_COUNT;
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

/* A circle of 'radius' round 'c' drawn as a closed outline (an Elite's ring). */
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

/* One row: a dark panel with a coloured accent bar, the sprite in a soft
 * glow of the row's colour, the name over the line of text. A text row (no
 * sprite) has the key on the left and its meaning beside it. 'y' is the
 * row's middle; font_draw_text wants the TOP of the letters. */
static void draw_row(Renderer *r, const Art *art, const HowtoRow *row, float y, float t)
{
    const float left = tune.howto_left, width = (float)GAME_WIDTH - 2.0f * left, h = tune.howto_row_height;
    renderer_rect(r, vec2((float)GAME_WIDTH * 0.5f, y), width, h, (Color){ 0.03f, 0.08f, 0.14f, 0.62f });
    renderer_rect(r, vec2(left + 3.0f, y), 6.0f, h, color_scale(row->color, 1.2f));   /* the accent bar */
    if (row->icon == ART_COUNT) {
        font_draw_text(r, row->name, vec2(left + 40.0f, y - tune.howto_name_size * 0.5f), tune.howto_name_size, FONT_ALIGN_LEFT, row->color);
        font_draw_text(r, row->text, vec2(left + 40.0f + (float)HOWTO_KEY_WIDTH, y - tune.howto_size * 0.5f), tune.howto_size, FONT_ALIGN_LEFT, TEXT_COLOR);
        return;
    }
    const Vec2 c = vec2(left + 36.0f + tune.howto_icon_size * 0.5f, y);
    renderer_glow(r, c, tune.howto_icon_size * 0.95f, color_with_alpha(row->color, 0.28f + 0.08f * SDL_sinf(t * 2.0f + y * 0.05f)));
    const Texture *tex = art_get(art, row->icon);
    if (tex != NULL) {
        const float fit = tune.howto_icon_size / (float)SDL_max(tex->width, tex->height);
        renderer_sprite(r, tex, c, (float)tex->width * fit, (float)tex->height * fit, 0.0f, row->tint);
    } else {
        renderer_glow(r, c, tune.howto_icon_size * 0.3f, color_scale(row->color, 1.6f));   /* no art (GRAPHICS = VECTORS): a bright dot */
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
    const HowtoPage *page = &HOWTO_PAGES[h->page];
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
    for (int i = 0; i < page->row_count; i++) {
        draw_row(r, &app->art, &page->rows[i], tune.howto_top + (float)i * tune.howto_step, app->ui_time);
    }
    /* A dot for each page, the current one lit in its colour. */
    for (int p = 0; p < HOWTO_PAGE_COUNT; p++) {
        const Vec2 d = vec2(cx + ((float)p - (float)(HOWTO_PAGE_COUNT - 1) * 0.5f) * 34.0f, tune.howto_hint_y - 30.0f);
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
