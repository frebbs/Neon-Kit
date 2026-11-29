/* =============================================================================
 * states/hiscores.c: the high-score tables (M13)
 *
 * One top-10 table at a time: LEFT / RIGHT pick the mode (Classic, Endless,
 * Daily), UP / DOWN the difficulty: twelve tables. Each row: place, initials,
 * score, the wave reached and the craft flown, and after it the game's
 * word for the run's mark, if it has one (GAME_SCORE_MARK_WORD, 0.18: a
 * run flown with help, say). The Daily table is today's
 * only (the day is UTC's, so it is the same day for everyone, unless the game
 * defines GAME_DAILY_LOCAL_DAY: core/game_mode.h).
 *
 * Opened from the title (HIGH SCORES), or by the name entry after a game
 * that made a table: then it opens on that table with the new row lit, and
 * leaving goes back to the game-over screen underneath (FIRE there plays
 * again, Esc goes to the title), the same as when no table was made.
 * ============================================================================= */

#include "states/state.h"
#include "ui/theme.h"   /* the colours by role (engine 0.28) */

#include <stdio.h>    /* snprintf */
#include "core/app.h"
#include "core/config.h"
#include "render/font.h"
#include "render/neon.h"
#include "core/words.h"    /* the game's words for a wave and a craft */
#include "game/ship.h"     /* the craft's name, for the CRAFT column */
#include "game/game_info.h" /* GAME_SCORE_MARK_WORD, if the game marks its scores */
#include "core/tuning.h"   /* tune.*: the tuned numbers */

#define HEAD_COLOR (ui_theme()->heading)
#define SUB_COLOR  color_with_alpha(ui_theme()->subtitle, 0.85f)
#define ROW_COLOR  (ui_theme()->row)
#define GOLD       (ui_theme()->best)
#define HINT_COLOR (ui_theme()->hint)
#define EMPTY_COLOR (ui_theme()->empty)

static void hiscores_enter(App *app)
{
    ScoresScreen *s = &app->screens.scores;
    /* A Daily table from yesterday is not today's: start a fresh one. Not
     * right after a game, though: a Daily run that went past midnight was
     * yesterday's run, and its new entry should be shown, not wiped. */
    if (!s->after_game && scores_set_today(&app->scores, app_today())) app_record_progress(app);
    if (!s->after_game) s->highlight = -1;
    app_play_music(app, MUSIC_MENU);
}

static void hiscores_update(App *app, float dt)
{
    (void)dt;
    ScoresScreen *s = &app->screens.scores;
    Input *in = &app->input;
    bool leave = input_pressed(in, ACTION_BACK) || input_pressed(in, ACTION_MENU) || input_confirm_pressed(in);
    if (leave) {
        app_ui_sound(app, SFX_MENU_SELECT);
        s->after_game = false;
        state_pop(app);   /* to the title, or to the game-over screen */
        return;
    }
    /* Browsing: any change of table drops the highlight (it belongs to one table). */
    int dm = (input_pressed(in, ACTION_MENU_RIGHT) ? 1 : 0) - (input_pressed(in, ACTION_MENU_LEFT) ? 1 : 0);
    int dd = (input_pressed(in, ACTION_DOWN) ? 1 : 0) - (input_pressed(in, ACTION_UP) ? 1 : 0);
    if (dm != 0) {
        s->mode = game_mode_step(s->mode, dm);   /* only the modes the game offers */
        s->highlight = -1;
        app_ui_sound(app, SFX_MENU_MOVE);
    }
    if (dd != 0) {
        s->difficulty = (Difficulty)(((int)s->difficulty + dd + DIFFICULTY_COUNT) % DIFFICULTY_COUNT);
        s->highlight = -1;
        app_ui_sound(app, SFX_MENU_MOVE);
    }
}

static void hiscores_draw(App *app, float alpha)
{
    Renderer *r = &app->renderer;
    const ScoresScreen *s = &app->screens.scores;
    const float cx = (float)GAME_WIDTH * 0.5f;
    backdrop_draw_title(r, &app->art, app->ui_ticks, alpha);   /* the title loop under the lights */
    backdrop_draw(r, &app->art, app->ui_ticks, alpha, 1.0f, NULL);

    font_draw_text(r, "HIGH SCORES", vec2(cx, tune.hiscores_heading_y), tune.hiscores_heading_size, FONT_ALIGN_CENTER, color_scale(HEAD_COLOR, tune.hiscores_heading_brightness));
    float w = font_text_width("HIGH SCORES", tune.hiscores_heading_size) * 0.5f;
    neon_line(r, vec2(cx - w, tune.hiscores_heading_line_y), vec2(cx + w, tune.hiscores_heading_line_y), tune.hiscores_heading_line_width, HEAD_COLOR);

    /* Which table: "< CLASSIC >   < NORMAL >". */
    char text[96];
    snprintf(text, sizeof text, "< %s >      < %s >", game_mode_name(s->mode), difficulty_profile(s->difficulty)->name);
    font_draw_text(r, text, vec2(cx, tune.hiscores_table_name_y), tune.hiscores_table_name_size, FONT_ALIGN_CENTER, SUB_COLOR);
    if (s->mode == MODE_DAILY) {
        int date = app->scores.daily_date;
        snprintf(text, sizeof text, "THE RUN OF %04d-%02d-%02d%s", date / 10000, (date / 100) % 100, date % 100,
                 game_mode_daily_local() ? "" : " UTC");
        font_draw_text(r, text, vec2(cx, tune.hiscores_date_y), tune.hiscores_date_size, FONT_ALIGN_CENTER, HINT_COLOR);
    }

    /* Columns (x of each, by alignment). */
    const float x_rank = tune.hiscores_rank_x, x_name = tune.hiscores_name_x, x_score = tune.hiscores_score_x, x_wave = tune.hiscores_wave_x;
    const float head_y = tune.hiscores_head_y, row_y = tune.hiscores_row_y, step = tune.hiscores_row_step, size = tune.hiscores_row_size;
    font_draw_text(r, "NAME",  vec2(x_name, head_y), tune.hiscores_head_size, FONT_ALIGN_LEFT, HINT_COLOR);
    font_draw_text(r, "SCORE", vec2(x_score, head_y), tune.hiscores_head_size, FONT_ALIGN_RIGHT, HINT_COLOR);
    font_draw_text(r, GAME_WORD_WAVE,  vec2(x_wave, head_y), tune.hiscores_head_size, FONT_ALIGN_RIGHT, HINT_COLOR);
    font_draw_text(r, GAME_WORD_CRAFT, vec2(tune.hiscores_ship_x, head_y), tune.hiscores_head_size, FONT_ALIGN_LEFT, HINT_COLOR);

    const ScoreTable *t = scores_table(&app->scores, s->mode, s->difficulty);
    for (int i = 0; i < SCORES_TOP; i++) {
        float y = row_y + (float)i * step;
        snprintf(text, sizeof text, "%d", i + 1);
        if (i >= t->count) {   /* an empty place */
            font_draw_text(r, text, vec2(x_rank, y), size, FONT_ALIGN_RIGHT, EMPTY_COLOR);
            font_draw_text(r, "...", vec2(x_name, y), size, FONT_ALIGN_LEFT, EMPTY_COLOR);
            font_draw_text(r, "-------", vec2(x_score, y), size, FONT_ALIGN_RIGHT, EMPTY_COLOR);
            continue;
        }
        const ScoreEntry *e = &t->entries[i];
        Color c = (i == 0) ? GOLD : ROW_COLOR;
        if (i == s->highlight) {
            /* The new entry: a glowing band behind it, pulsing. */
            float pulse = 0.5f + 0.5f * SDL_sinf(app->ui_time * tune.hiscores_highlight_pulse_speed);
            renderer_rect(r, vec2(tune.hiscores_highlight_x, y + size * 0.5f), tune.hiscores_highlight_width, step - tune.hiscores_highlight_gap,
                          color_with_alpha(HEAD_COLOR, 0.12f + 0.12f * pulse));
            c = color_scale(GOLD, tune.hiscores_highlight_bright_base + tune.hiscores_highlight_bright_amp * pulse);
        }
        font_draw_text(r, text, vec2(x_rank, y), size, FONT_ALIGN_RIGHT, c);
        font_draw_text(r, e->initials, vec2(x_name, y), size, FONT_ALIGN_LEFT, c);
        snprintf(text, sizeof text, "%07d", e->score);
        font_draw_text(r, text, vec2(x_score, y), size, FONT_ALIGN_RIGHT, c);
        if (e->wave > 0) {
            snprintf(text, sizeof text, "%d", e->wave);
            font_draw_text(r, text, vec2(x_wave, y), size, FONT_ALIGN_RIGHT, c);
        }
        /* The craft flown. The file's number is checked here (a hand-edited
         * 57 is shown as nothing rather than indexing outside the table). */
        float mark_x = tune.hiscores_ship_x;
        if (e->ship >= 0 && e->ship < SHIP_COUNT) {
            const char *name = ship_def((ShipType)e->ship)->name;
            font_draw_text(r, name, vec2(tune.hiscores_ship_x, y + size * 0.15f), size * 0.7f, FONT_ALIGN_LEFT, c);
            mark_x += font_text_width(name, size * 0.7f) + size * 0.7f;
        }
#ifdef GAME_SCORE_MARK_WORD
        /* The run's mark, smaller and dimmer: a note on the entry, not a column of its own. */
        const char *mark = e->mark > 0 ? GAME_SCORE_MARK_WORD(e->mark) : NULL;
        if (mark != NULL) font_draw_text(r, mark, vec2(mark_x, y + size * 0.25f), size * 0.5f, FONT_ALIGN_LEFT, color_scale(c, 0.7f));
#else
        (void)mark_x;
#endif
    }

    font_draw_text(r, "LEFT / RIGHT: MODE   UP / DOWN: DIFFICULTY   ESC: BACK", vec2(cx, tune.hiscores_hint_y), tune.hiscores_hint_size,
                   FONT_ALIGN_CENTER, HINT_COLOR);
}

const StateDef STATE_DEF_HISCORES = {
    .name    = "high scores",
    .overlay = false,
    .enter   = hiscores_enter,
    .update  = hiscores_update,
    .draw    = hiscores_draw,
};
