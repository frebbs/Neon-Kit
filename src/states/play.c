/* =============================================================================
 * states/play.c: playing the game

 * Runs the World one tick at a time, then dispatches the events it emitted
 * (sounds and achievements react to them, see app_dispatch_events).
 * Esc / Start pauses; on the game-over screen it returns to the title.
 * ============================================================================= */

#include "states/state.h"

#include "core/app.h"
#include "core/config.h"
#include "game/tuning.h"   /* F7: reload the tuning file (Debug) */
#include "render/font.h"
#include "render/neon.h"

#ifdef NEON_DEV_CHEATS
/* Developer cheats (Debug builds only, see CMakeLists.txt), to test and move
 * through the game fast. Every one marks the run cheated (a "DEV" run never
 * enters the tables). F1 shows the list on screen. The App keeps the
 * switches (immortal, speed) so they survive starting a new game; the World
 * is told about immortality every tick. */
static const int DEV_SPEEDS[] = { 2, 4, 8, 1 };   /* half-ticks per tick: 1x, 2x, 4x, 1/2x */
enum { DEV_SPEED_COUNT = sizeof DEV_SPEEDS / sizeof DEV_SPEEDS[0] };

static void update_dev_keys(App *app)
{
    World *w = &app->world;
    const Input *in = &app->input;
    if (input_pressed(in, ACTION_DEV_HELP)) app->dev_help = !app->dev_help;
    if (input_pressed(in, ACTION_DEV_IMMORTAL)) {
        app->dev_immortal = !app->dev_immortal;
        SDL_Log("Dev cheat: immortal %s", app->dev_immortal ? "ON" : "OFF");
    }
    if (w->cheat_immortal != app->dev_immortal) world_cheat_set_immortal(w, app->dev_immortal);
    if (input_pressed(in, ACTION_DEV_SPEED)) {
        app->dev_speed = (app->dev_speed + 1) % DEV_SPEED_COUNT;
        w->cheated = true;
    }
#ifdef NEON_TUNING_FILE
    /* M15: try new numbers without rebuilding. The values apply at once; a
     * rebuild bakes the file into every build anyway. */
    if (input_pressed(in, ACTION_DEV_TUNING)) tuning_load_file(&tune, NEON_TUNING_FILE);
#endif
#ifdef NEON_WAVES_FILE
    /* M10: the same key re-reads Classic's hand-made waves (from the next
     * wave on; a file with a mistake is refused and logged). */
    if (input_pressed(in, ACTION_DEV_TUNING)) waves_classic_load_file(NEON_WAVES_FILE);
#endif
    if (input_pressed(in, ACTION_DEV_SKIP)) world_cheat_skip_wave(w);
    if (input_pressed(in, ACTION_DEV_GUARDIAN)) world_cheat_to_guardian(w);
    if (input_pressed(in, ACTION_DEV_CLEAR)) world_cheat_clear_wave(w);
    if (input_pressed(in, ACTION_DEV_LANCE)) world_cheat_charge_lance(w);
    if (input_pressed(in, ACTION_DEV_MOTH)) world_cheat_spawn_creature(w);
    if (input_pressed(in, ACTION_DEV_CAPSULE)) world_cheat_capsule(w);
    if (input_pressed(in, ACTION_DEV_MODIFIER)) world_cheat_next_modifier(w);
}

/* How many World ticks to run this App tick at the cheat speed: 2x / 4x
 * run two / four; 1/2x runs one every other tick. */
static int dev_ticks(App *app)
{
    int half_ticks = DEV_SPEEDS[app->dev_speed % DEV_SPEED_COUNT];
    app->dev_tick_carry += half_ticks;
    int ticks = app->dev_tick_carry / 2;
    app->dev_tick_carry %= 2;
    return ticks;
}

/* The cheat list (F1), and a reminder of what's on. */
static void draw_dev(const App *app, Renderer *r)
{
    static const char *const LINES[] = {
        "F1  THIS LIST", "F2  A CAPSULE OR A SPECIAL NOW (IN TURN)", "F3  THE NEXT GROVE MODIFIER (IN TURN; SWARM FROM THE NEXT WAVE)", "F4  GAME SPEED", "F5  A CREATURE / A COIL TYPE / AN ELITE NOW (IN TURN)",
        "F6  CLEAR THE WAVE (BEATS A GUARDIAN, ENDS A HARVEST RUN)", "F7  RELOAD TUNING AND THE CLASSIC WAVES", "F8  CHARGE THE LANCE (LAUNCH SCREEN: EVERY CRAFT)",
        "F9  IMMORTAL", "F10 SKIP A WAVE", "F11 SKIP TO THE NEXT GUARDIAN (EACH GROVE HAS ITS OWN)",
    };
    static const char *const SPEED_NAMES[] = { "", "SPEED 2X", "SPEED 4X", "SPEED 1/2X" };
    const Color dev = { 1.0f, 0.55f, 0.1f, 1.0f };
    char status[64];
    SDL_snprintf(status, sizeof status, "%s %s", app->dev_immortal ? "IMMORTAL" : "",
                 SPEED_NAMES[app->dev_speed % DEV_SPEED_COUNT]);
    /* Beside the HUD's "DEV" mark, the same size. */
    const float size = tune.hud_text_size * 0.7f;
    font_draw_text(r, status, vec2(tune.hud_margin + font_text_width("DEV  ", size), tune.hud_text_y + tune.hud_text_size * 1.6f),
                   size, FONT_ALIGN_LEFT, dev);
    if (!app->dev_help) return;
    const int n = (int)(sizeof LINES / sizeof LINES[0]);
    const float line = tune.hud_hint_size * 1.6f, top = (float)GAME_HEIGHT * 0.5f - line * (float)n * 0.5f;
    /* The panel fits its longest line. */
    float widest = 0.0f;
    for (int i = 0; i < n; i++) widest = SDL_max(widest, font_text_width(LINES[i], tune.hud_hint_size));
    neon_panel(r, vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f), vec2(widest + 100.0f, line * (float)n + 60.0f), dev, 0.85f);
    for (int i = 0; i < n; i++) {
        font_draw_text(r, LINES[i], vec2((float)GAME_WIDTH * 0.5f - widest * 0.5f, top + line * (float)i), tune.hud_hint_size, FONT_ALIGN_LEFT, dev);
    }
}
#endif

/* The music for what's happening (the grove's track; boss and bonus music
 * arrive with them). app_play_music does nothing if that track is already
 * playing, so calling this every tick is cheap. */
static void play_music_for_world(App *app)
{
    app_play_music(app, app_music_for_world(&app->world));
}

static void play_enter(App *app)
{
    play_music_for_world(app);
}

static void play_update(App *app, float dt)
{
    bool menu = input_pressed(&app->input, ACTION_MENU) || input_pressed(&app->input, ACTION_BACK);

    if (app->world.phase != PHASE_GAME_OVER) {
        app->screens.play.score_checked = false;   /* a new game (also FIRE's "play again" inside the World) */
    } else if (!app->screens.play.score_checked && (app->world.phase_time >= tune.game_over_score_delay || menu)) {
        /* M14 review: Esc/Back in that first second used to skip this check
         * and go straight to the title, losing a top-10 score. Now the
         * check comes first; a press that leads to name entry is used up. */
        /* (After GAME_OVER_SCORE_DELAY: "GAME OVER" shows first, and a FIRE still held from
         * the last fight can't type a letter. The World ignores FIRE on this
         * screen for 1.2 s, so a replay can't slip in before this.) */
        /* M13: the game has just ended. A score that makes its top-10
         * table asks for initials first (an overlay on the game-over
         * screen); the name entry then shows the table. */
        app->screens.play.score_checked = true;
        int rank = app_score_rank(app);
        if (rank >= 0) {
            NameEntryScreen *n = &app->screens.name_entry;
            SDL_memcpy(n->initials, app->scores.last_initials, sizeof n->initials);   /* last time's initials, ready to confirm */
            n->rank = rank;
            state_push(app, STATE_NAME_ENTRY);
            return;
        }
    }
    if (app->world.phase == PHASE_GAME_OVER) {
        app_record_progress(app);   /* cheap: only saves when something changed */
        if (menu) {
            app_ui_sound(app, SFX_MENU_SELECT);
            state_reset(app, STATE_TITLE);
            return;
        }
    } else if (menu) {
        state_push(app, STATE_PAUSE);
        return;
    }

#ifdef NEON_DEV_CHEATS
    update_dev_keys(app);
#endif

    /* Accessibility (M10 stage 5). The speed setting can change in the pause
     * menu's settings, so the World hears it every tick (to mark the run). */
    world_set_speed(&app->world, save_speed_percent(app->save.settings.game_speed));
    /* Auto-fire works on a COPY of the input, so the real Input (used by the
     * menus) never sees the fake presses. Copying the struct also copies its
     * gamepad pointers; that's fine, the copy only borrows them for this tick
     * and nothing ever closes a gamepad through it. */
    Input input = app->input;
    if (app->save.settings.autofire) {
        world_apply_autofire(&app->world, &input);
    }
    int ticks = 1;
#ifdef NEON_DEV_CHEATS
    ticks = dev_ticks(app);   /* the speed cheat: 0, 1, 2 or 4 World ticks this App tick */
#endif
    for (int t = 0; t < ticks; t++) {
        world_update(&app->world, &input, dt);
        app_dispatch_events(app);
    }
    play_music_for_world(app);
    /* Adaptive music: calm when things are quiet, full when the pressure
     * is on (world_music_intensity; the real mix is built in M12). */
    audio_set_music_intensity(&app->audio, world_music_intensity(&app->world));
    /* Lifetime stats (M10): time actually spent playing (cheated runs don't count). */
    if (app->world.phase == PHASE_PLAYING && !app->world.cheated) {
        stats_add_play_time(&app->stats, dt);
    }
}

static void play_draw(App *app, float alpha)
{
    world_draw(&app->world, &app->renderer, &app->art, app->ui_ticks, alpha);
#ifdef NEON_DEV_CHEATS
    draw_dev(app, &app->renderer);
#endif
}

const StateDef STATE_DEF_PLAY = {
    .name    = "play",
    .overlay = false,
    .enter   = play_enter,
    .update  = play_update,
    .draw    = play_draw,
};
