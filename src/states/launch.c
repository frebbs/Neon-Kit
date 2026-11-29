/* =============================================================================
 * states/launch.c: the launch screen (M12): choose how to play, then START
 *
 * Opened by PLAY on the title. Three choices, each changed with left/right:
 *   MODE        Classic, Endless or Daily (and Campaign, if the game offers it)
 *   DIFFICULTY  Easy .. Insane
 *   CRAFT       one of the game's craft (game/ship.h)
 * and START at the bottom, with the hi-score for the chosen mode and
 * difficulty underneath. On the right, the chosen craft: its picture, a
 * line about it and its numbers, or (still locked) how to earn it. START
 * refuses a locked craft. Esc goes back to the title.
 *
 * The choices live in app->save.settings (mode, difficulty, ship), so they
 * are remembered between games and between runs of the game.
 * ============================================================================= */

#include "states/state.h"
#include "ui/theme.h"   /* the colours by role (engine 0.28) */
#include "core/words.h"   /* the game's words for a wave and a craft */

#include <stdio.h>   /* snprintf */
#include "core/app.h"
#include "core/config.h"
#include "render/font.h"
#include "render/neon.h"
#include "core/tuning.h"   /* tune.*: the tuned numbers */

enum { ITEM_MODE, ITEM_DIFFICULTY, ITEM_SHIP, ITEM_START, ITEM_COUNT };

#define HEAD_COLOR (ui_theme()->heading)
#define SUB_COLOR  (ui_theme()->subtitle)
#define HINT_COLOR (ui_theme()->hint)

static void launch_enter(App *app)
{
    /* Open on START: most of the time the last choices are what you want. */
    menu_init(&app->screens.launch.menu, ITEM_COUNT, ITEM_START);
    app->screens.launch.menu.row_height = tune.launch_row_height;
    if (!game_mode_offered((GameMode)app->save.settings.mode)) app->save.settings.mode = MODE_CLASSIC;   /* a save from a build that offered more */
    if (scores_set_today(&app->scores, app_today())) app_record_progress(app);   /* see title_enter */
}

/* Steps one of the settings by 'delta' (+1 or -1), wrapping round 'count'.
 * 'value' points at the setting inside app->save.settings, so one helper
 * serves both (a pointer lets a function change the caller's variable). */
static void step(App *app, int *value, int count, int delta)
{
    *value = (*value + delta + count) % count;
    app_ui_sound(app, SFX_MENU_MOVE);
}

static void change(App *app, int item, int delta)
{
    Settings *s = &app->save.settings;
    if (item == ITEM_MODE) {   /* only the modes the game offers (core/game_mode.h) */
        s->mode = (int)game_mode_step((GameMode)s->mode, delta);
        app_ui_sound(app, SFX_MENU_MOVE);
    }
    if (item == ITEM_DIFFICULTY) step(app, &s->difficulty, DIFFICULTY_COUNT, delta);
    if (item == ITEM_SHIP)       step(app, &s->ship, SHIP_COUNT, delta);
}

static void launch_update(App *app, float dt)
{
    Menu *m = &app->screens.launch.menu;

#ifdef NEON_DEV_CHEATS
    /* F8 (Debug builds only): every craft
     * open for this session, for testing. Nothing is saved, and a game in an
     * unearned craft is marked cheated. */
    if (input_pressed(&app->input, ACTION_DEV_UNLOCK)) {
        app->dev_unlock_all = !app->dev_unlock_all;
        app_ui_sound(app, SFX_MENU_SELECT);
        SDL_Log("Dev cheat: every craft unlocked %s", app->dev_unlock_all ? "ON" : "OFF");
    }
#endif

    menu_set_area(m, tune.launch_menu_y, tune.launch_menu_width);   /* the same place menu_draw puts the rows: the mouse can point at them */
    switch (menu_update(m, &app->input, dt)) {
    case MENU_EVENT_MOVED:
        app_ui_sound(app, SFX_MENU_MOVE);
        break;
    case MENU_EVENT_LEFT:
        change(app, m->selected, -1);
        break;
    case MENU_EVENT_RIGHT:
        change(app, m->selected, +1);
        break;
    case MENU_EVENT_CONFIRM:
        if (m->selected != ITEM_START) {
            change(app, m->selected, +1);   /* OK on a choice steps it on */
            break;
        }
        if (!app_ship_unlocked(app, (ShipType)app->save.settings.ship)) {
            app_ui_sound(app, SFX_DENIED);   /* that craft is still locked */
            m->selected = ITEM_SHIP;          /* show why */
            break;
        }
        app_ui_sound(app, SFX_MENU_SELECT);
        app_save(app);   /* remember the choices */
        app_start_game(app);
        state_reset(app, STATE_PLAY);
        return;
    case MENU_EVENT_BACK:
        app_ui_sound(app, SFX_MENU_MOVE);
        app_save(app);
        state_pop(app);   /* back to the title */
        return;
    case MENU_EVENT_NONE:
        break;
    }
}

/* The size at which 'text', centred on 'x', stays on the screen: 'size',
 * or smaller for a line too long for the room between 'x' and the nearer
 * edge (less a margin). The craft's panel sits off the middle, so a long
 * line of numbers would otherwise run off the right edge. */
static float fit_size(const char *text, float x, float size)
{
    enum { EDGE = 24 };   /* game units kept clear at the screen's edge */
    const float room = 2.0f * (SDL_min(x, (float)GAME_WIDTH - x) - (float)EDGE);
    const float width = font_text_width(text, size);
    return (width > room && room > 0.0f) ? size * room / width : size;
}

/* The chosen craft on the right: its picture, a line about it and its
 * numbers; or, still locked, a dim outline and how to earn it. */
static void draw_ship_preview(App *app, ShipType ship)
{
    Renderer *r = &app->renderer;
    const ShipDef *def = ship_def(ship);
    const bool open = app_ship_unlocked(app, ship);
    const float x = tune.launch_ship_x, y = tune.launch_ship_y, size = tune.launch_ship_text_size, line = size * 1.9f;
    float below = y + tune.launch_ship_size * 0.75f;
    /* A locked craft is drawn dim and without art (NULL: its vector outline). */
    ship_draw(r, open ? &app->art : NULL, ship, vec2(x, y), tune.launch_ship_size, 0.0f, open ? 1.0f : tune.launch_locked_alpha);
    font_draw_text(r, def->name, vec2(x, below), fit_size(def->name, x, size * 1.8f), FONT_ALIGN_CENTER, open ? def->color : HINT_COLOR);
    below += size * 1.8f + line * 0.6f;
    if (!open) {
        font_draw_text(r, "LOCKED", vec2(x, below), size * 1.3f, FONT_ALIGN_CENTER, HINT_COLOR);
        font_draw_text(r, def->unlock_text, vec2(x, below + line * 1.2f), fit_size(def->unlock_text, x, size), FONT_ALIGN_CENTER, SUB_COLOR);
        return;
    }
    font_draw_text(r, def->about, vec2(x, below), fit_size(def->about, x, size), FONT_ALIGN_CENTER, SUB_COLOR);
    char text[64];
#ifdef GAME_SHIP_STATS
    GAME_SHIP_STATS(def, text, sizeof text);   /* the game's own line of numbers about the craft (optional hook) */
#else
    snprintf(text, sizeof text, "SPEED %d%%   SHOT SPEED %d%%   SHOTS %d", (int)(def->speed * 100.0f + 0.5f),
             (int)(def->shot_speed * 100.0f + 0.5f), tune.player_shots + def->extra_shots);
#endif
    font_draw_text(r, text, vec2(x, below + line), fit_size(text, x, size), FONT_ALIGN_CENTER, HINT_COLOR);
}

static void launch_draw(App *app, float alpha)
{
    Renderer *r = &app->renderer;
    const float cx = (float)GAME_WIDTH * 0.5f;
    backdrop_draw_title(r, &app->art, app->ui_ticks, alpha);   /* the title loop under the lights */
    backdrop_draw(r, &app->art, app->ui_ticks, alpha, 1.0f, NULL);

    font_draw_text(r, "LAUNCH", vec2(cx, tune.launch_heading_y), tune.launch_heading_size, FONT_ALIGN_CENTER, color_scale(HEAD_COLOR, tune.launch_heading_brightness));
    float w = font_text_width("LAUNCH", tune.launch_heading_size) * 0.5f;
    neon_line(r, vec2(cx - w, tune.launch_heading_line_y), vec2(cx + w, tune.launch_heading_line_y), tune.launch_heading_line_width, HEAD_COLOR);

    const Difficulty d = (Difficulty)app->save.settings.difficulty;
    const GameMode mode = (GameMode)app->save.settings.mode;
    const ShipType ship = (ShipType)app->save.settings.ship;
    char mode_text[32], diff_text[32], ship_text[40];
    snprintf(ship_text, sizeof ship_text, "< %s >", ship_def(ship)->name);
    snprintf(mode_text, sizeof mode_text, "< %s >", game_mode_name(mode));
    snprintf(diff_text, sizeof diff_text, "< %s >", difficulty_profile(d)->name);

    const MenuItemView items[ITEM_COUNT] = {
        [ITEM_MODE]       = { .label = "MODE", .value = mode_text },
        [ITEM_DIFFICULTY] = { .label = "DIFFICULTY", .value = diff_text },
        [ITEM_SHIP]       = { .label = GAME_WORD_CRAFT, .value = ship_text },
        [ITEM_START]      = { .label = "START" },
    };
    menu_draw(&app->screens.launch.menu, r, items, tune.launch_menu_y, tune.launch_menu_width, app->ui_time);
    draw_ship_preview(app, ship);
    if (app->dev_unlock_all) {
        font_draw_text(r, "DEV: EVERY " GAME_WORD_CRAFT " UNLOCKED", vec2(cx, tune.launch_hint_y + tune.launch_hint_size * 1.6f), tune.launch_hint_size * 0.8f,
                       FONT_ALIGN_CENTER, ui_theme()->warning);
    }


    /* The best of this mode and difficulty (Daily: today's), and whose. */
    const ScoreTable *t = scores_table(&app->scores, mode, d);
    char hi_text[80];
    snprintf(hi_text, sizeof hi_text, "%s  %s %07d", mode == MODE_DAILY ? "BEST TODAY" : "HI SCORE",
             t->count > 0 ? t->entries[0].initials : "...", t->count > 0 ? t->entries[0].score : 0);
    font_draw_text(r, hi_text, vec2(cx, tune.launch_hiscore_y), tune.launch_hiscore_size, FONT_ALIGN_CENTER, SUB_COLOR);
    char about_text[96];
    snprintf(about_text, sizeof about_text, "%s", game_mode_about(mode));   /* the game's own line about the mode */
    if (mode == MODE_DAILY) {   /* which day's run it is (UTC, so the same day for everyone, unless the game keeps local days) */
        const int date = app_today();
        snprintf(about_text, sizeof about_text, "%s   %04d-%02d-%02d%s", game_mode_about(MODE_DAILY), date / 10000, (date / 100) % 100, date % 100,
                 game_mode_daily_local() ? "" : " UTC");
    }
    font_draw_text(r, about_text, vec2(cx, tune.launch_mode_about_y), tune.launch_mode_about_size, FONT_ALIGN_CENTER, HINT_COLOR);

    font_draw_text(r, "UP / DOWN: CHOOSE   LEFT / RIGHT: CHANGE   ENTER: START   ESC: BACK", vec2(cx, tune.launch_hint_y), tune.launch_hint_size,
                   FONT_ALIGN_CENTER, HINT_COLOR);
}

const StateDef STATE_DEF_LAUNCH = {
    .name    = "launch",
    .overlay = false,
    .enter   = launch_enter,
    .update  = launch_update,
    .draw    = launch_draw,
};
