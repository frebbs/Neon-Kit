/* =============================================================================
 * core/app.c: creates the window and GPU device, runs the main loop, and
 * cleans everything up again.
 *
 * THE MAIN LOOP uses a "fixed timestep":
 *
 *   every rendered frame:
 *     1. measure how much real time passed and add it to an "accumulator"
 *     2. while the accumulator holds at least one tick (1/60 s):
 *          sample input, update the game by exactly one tick, subtract it
 *     3. draw, interpolating by however much of a tick is left over
 *
 * The game logic therefore always sees the same step size, whatever the
 * frame rate. It behaves identically on a 60 Hz and a 144 Hz monitor, and
 * replays with the same seed and inputs play out exactly the same.
 * ============================================================================= */

#include "core/app.h"

#include <stdio.h>   /* snprintf */
#include <string.h>  /* memset   */
#include "core/config.h"
#include "audio/sound_events.h"
#include "systems/kvfile.h"
#include "core/paths.h"
#include "core/words.h"       /* GAME_WINDOW_NAME; the game's word for a craft */
#include "core/startup.h"     /* why a start failed, said plainly; the --check run */
#include "core/heapcount.h"   /* allocations a frame (the benchmark reads them) */
#include "render/gpu_ledger.h" /* GPU objects a frame, and the leak check at shutdown */

/* 'static' on a function means it's PRIVATE to this .c file. Other files
 * can't call it, and the name can't clash with a function elsewhere. Make
 * every helper static unless it's meant to be part of the module's API. */
static void app_handle_events(App *app);
static void app_update(App *app, float dt);
static void app_render(App *app, float alpha);
static void app_update_fps(App *app, Uint64 now_ns);
static void ships_listener(void *ctx, const GameEvent *e);   /* earns the craft (below, with app_ship_unlocked) */

/* Which monitor to open on. Normally 0 ("let the desktop decide", which on
 * KDE means the monitor under the mouse). Setting the environment variable
 * NEON_DISPLAY picks one instead, either by number (1 = the first monitor
 * SDL lists) or by part of its name (on Wayland that's the monitor's model
 * and serial number, e.g. "ABC1234567"). Useful for test runs that
 * shouldn't pop up on the screen you're working on. All monitors are logged
 * so you can see the names and numbers. */
static SDL_DisplayID pick_display(void)
{
    int count = 0;
    /* SDL_GetDisplays returns a NEW array that WE own: free it with SDL_free. */
    SDL_DisplayID *displays = SDL_GetDisplays(&count);
    if (displays == NULL) {
        return 0;
    }
    const char *want = SDL_getenv("NEON_DISPLAY");   /* borrowed: owned by the environment */
    SDL_DisplayID chosen = 0;
    for (int i = 0; i < count; i++) {
        const char *name = SDL_GetDisplayName(displays[i]);
        SDL_Rect bounds = {0};
        SDL_GetDisplayBounds(displays[i], &bounds);
        SDL_Log("Display %d: %s (%dx%d at %d,%d)", i + 1, name ? name : "?", bounds.w, bounds.h, bounds.x, bounds.y);
        if (want != NULL && chosen == 0) {
            bool by_number = SDL_atoi(want) == i + 1;
            bool by_name   = name != NULL && SDL_strstr(name, want) != NULL;
            if (by_number || by_name) {
                chosen = displays[i];
            }
        }
    }
    SDL_free(displays);
    if (want != NULL) {
        SDL_Log(chosen ? "NEON_DISPLAY=%s: using it" : "NEON_DISPLAY=%s: no such display, ignored", want);
    }
    return chosen;
}

/* Opens the window (on the chosen monitor) and the GPU device, and joins
 * them. False (logged) if any step fails; the caller then shuts down,
 * which is safe on whatever was created so far. */
static bool open_window_and_gpu(App *app, const char *title)
{
    /* Open a window at half the logical size, so it fits on any desktop.
     * HIGH_PIXEL_DENSITY asks for full-resolution pixels on HiDPI screens.
     * The window is created from a property set (SDL's "named arguments") so
     * it can be placed on a chosen monitor: see pick_display(). */
    app->display = pick_display();
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetStringProperty(props, SDL_PROP_WINDOW_CREATE_TITLE_STRING, title);
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, GAME_WIDTH / 2);
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, GAME_HEIGHT / 2);
    SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_RESIZABLE_BOOLEAN, true);
    SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_HIGH_PIXEL_DENSITY_BOOLEAN, true);
    /* A snapshot run plays by itself: its window must not take the keyboard
     * from whatever the person at the computer is doing. */
    SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_FOCUSABLE_BOOLEAN, !snap_requested() && !bench_in_window() && !startup_check_requested());
    if (app->display != 0) {
        SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_X_NUMBER, SDL_WINDOWPOS_CENTERED_DISPLAY(app->display));
        SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_Y_NUMBER, SDL_WINDOWPOS_CENTERED_DISPLAY(app->display));
    }
    app->window = SDL_CreateWindowWithProperties(props);
    SDL_DestroyProperties(props);   /* the window copied what it needed */
    if (app->window == NULL) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        startup_fail(STARTUP_WINDOW, SDL_GetError());
        return false;
    }

    /* Create the GPU device. We say we'll provide shaders as SPIR-V (the
     * format Vulkan uses). Passing 'true' turns on the GPU debug layer, which
     * reports GPU misuse. We only want that in Debug builds; CMake defines
     * NDEBUG for Release builds. */
#ifdef NDEBUG
    const bool gpu_debug = false;
#else
    const bool gpu_debug = true;
#endif
    app->gpu = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, gpu_debug, NULL);
    if (app->gpu == NULL) {
        SDL_Log("SDL_CreateGPUDevice failed: %s", SDL_GetError());
        startup_fail(STARTUP_NO_GPU, SDL_GetError());
        return false;
    }
    SDL_Log("GPU driver: %s", SDL_GetGPUDeviceDriver(app->gpu));

    /* Connect the window to the GPU device, so we can draw into the window. */
    if (!SDL_ClaimWindowForGPUDevice(app->gpu, app->window)) {
        SDL_Log("SDL_ClaimWindowForGPUDevice failed: %s", SDL_GetError());
        startup_fail(STARTUP_SWAPCHAIN, SDL_GetError());
        return false;
    }
    return true;
}

/* The player's files: settings (save.cfg), achievements and stats, and the
 * top-10 tables. Every one is optional: a missing or damaged file just
 * means defaults. */
static void load_progress(App *app)
{
    /* Settings and hi-scores. A missing or damaged file just means defaults. */
    if (save_default_path(app->save_path, sizeof app->save_path)) {
        save_read_file(&app->save, app->save_path);
    } else {
        app->save_path[0] = '\0';
        save_defaults(&app->save);
    }

    /* Achievements: definitions from data/ next to the executable (like the
     * assets), progress from the pref folder. Both are optional: without
     * the data file there are simply no achievements. */
    {
        char defs_path[1024];
        if (asset_path(defs_path, sizeof defs_path, "data/achievements.txt")) {
            achievements_load_defs(&app->achievements, defs_path);
        }
        stats_init(&app->stats);
        if (kv_pref_path("stats.cfg", app->stats_path, sizeof app->stats_path)) {
            stats_read_file(&app->stats, app->stats_path);   /* missing on the first run: all zero */
        } else {
            app->stats_path[0] = '\0';
        }
        if (kv_pref_path("achievements.cfg", app->achievements_path, sizeof app->achievements_path)) {
            achievements_read_progress(&app->achievements, app->achievements_path);
        } else {
            app->achievements_path[0] = '\0';
        }
    }
    toast_init(&app->toast);

    /* The top-10 tables (scores.cfg). */
    if (kv_pref_path("scores.cfg", app->scores_path, sizeof app->scores_path)) {
        scores_read_file(&app->scores, app->scores_path);   /* missing on the first run: empty tables */
    } else {
        app->scores_path[0] = '\0';
        scores_clear(&app->scores);
    }
    scores_set_today(&app->scores, app_today());
}

/* Sound is optional: without a device the game just stays silent. */
static void load_audio(App *app)
{
    if (audio_init(&app->audio)) {
        /* The menu's loop now; every other track is decoded by a worker
         * thread when the game is about to need it (audio/music_stream.h).
         * Any that fails to load is skipped (the track before plays on). */
        music_stream_start(&app->music_stream, &app->audio);

        /* Sound effects use the retro synth (set 0, the default). Sample
         * layers made with Stable Audio Open (DESIGN.md 3) would be a sound
         * set: WAVs in assets/sfx/<dir>/, audio_load_sfx_set(&app->audio, 1,
         * "<dir>") here, then audio_set_sfx_set(&app->audio, 1). */
    }
}

bool app_init(App *app, const char *title)
{
    /* Start from a known state. 'memset' writes zero into every byte of the
     * struct: pointers become NULL, bools become false, numbers become 0.
     *
     * 'sizeof *app' is the size of the thing 'app' POINTS TO (the App
     * struct), not the size of the pointer itself. This is a classic place to
     * slip up: 'sizeof app' would be just 8 (the size of a pointer). */
    memset(app, 0, sizeof *app);
    const Uint64 init_start = SDL_GetTicksNS();   /* for the "started in" log line */

    /* Bring up only the SDL subsystems we need. SDL functions return true on
     * success and false on failure, with details in SDL_GetError(). */
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_AUDIO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        startup_fail_sdl_init(SDL_GetError());
        return false;
    }
    /* '&app->renderer' is the ADDRESS of the renderer that lives inside app.
     * renderer_init fills it in place. On any failure, app_shutdown is safe:
     * it checks each pointer for NULL. */
    if (!open_window_and_gpu(app, title) || !renderer_init(&app->renderer, app->gpu, app->window)) {
        startup_fail(STARTUP_RENDERER, SDL_GetError());   /* (ignored when a step above recorded its own reason) */
        app_shutdown(app);
        return false;
    }

    /* A snapshot run plays by itself (a scene, the bot). A gamepad lying on
     * the desk, or keys meant for another window, must not steer it into the
     * menus, and nothing it does may end up in the player's files. */
    app->unattended = snap_requested() || bench_requested() || startup_check_requested();   /* (a benchmark and a --check too) */
    app_started_up(app->unattended);   /* the game's GAME_STARTED_UP, before its files are read */
    load_progress(app);

    /* Who hears about game events. The 'ctx' pointers are the addresses of
     * structs INSIDE app, so they stay valid until app_shutdown. Order
     * matters a little: sounds first, then achievements. */
    event_bus_init(&app->bus);
    event_bus_subscribe(&app->bus, sound_events_listener, &app->audio);
    event_bus_subscribe(&app->bus, achievements_listener, &app->achievements);
    event_bus_subscribe(&app->bus, stats_listener, &app->stats);
    event_bus_subscribe(&app->bus, ships_listener, app);

    /* Images are optional too: any that fail to load are drawn as vectors. */
    art_load(&app->art, app->gpu);
    load_audio(app);

    input_init(&app->input);
    pacer_init(&app->pacer, !app->unattended);   /* a benchmark or snapshot run keeps its own pace */
    perf_overlay_init(&app->perf);
    if (app->perf.gpu_timed && !app->unattended) renderer_timing_start(&app->renderer, true);   /* NEON_PERF_GPU */
    /* A world exists from the start (so nothing ever reads an
     * uninitialised one); app_start_game makes a fresh one per game. */
    GameSetup setup = {
        .mode       = MODE_CLASSIC,
        .difficulty = (Difficulty)app->save.settings.difficulty,
        .seed       = SDL_GetTicksNS(),
    };
    world_start(&app->world, &setup);

    app_apply_settings(app);
    app->running = true;
    SDL_Log("Started in %.0f ms", (double)(SDL_GetTicksNS() - init_start) / 1e6);
    state_reset(app, STATE_TITLE);   /* the game opens on the title screen */
#ifdef NEON_DEV_SCENES
    app_dev_scene(app);   /* NEON_SCENE and friends: straight into a game, a wave, a mode (core/app_dev.c) */
#endif
    if (bench_requested()) bench_start(app);   /* NEON_BENCH=1: measure, report, quit (core/bench.c) */
    return true;
}

void app_run(App *app)
{
    /* Time is measured in nanoseconds as a 64-bit unsigned integer. That
     * holds about 584 years, so it won't overflow mid-game. */
    const double tick_seconds = 1.0 / (double)GAME_TICK_RATE;
    Uint64 previous_ns = SDL_GetTicksNS();
    Uint64 last_frame_ns = previous_ns;   /* (the benchmark's own: 'frame_seconds' below is capped and scaled) */
    double accumulator = 0.0;
    app->fps_timer_ns  = previous_ns;

    while (app->running) {
        /* The player's frame-rate cap: sleeps until this frame's deadline (core/pacing.h). */
        pacer_begin_frame(&app->pacer, app->gpu, app->window, app->save.settings.frame_cap, app->save.settings.vsync);
        Uint64 now_ns = SDL_GetTicksNS();
        double frame_seconds = (double)(now_ns - previous_ns) / 1e9;
        previous_ns = now_ns;
        /* A frame within a few % of its nominal length counts as exactly that: one tick a frame at 60. */
        frame_seconds = pacing_snap(frame_seconds, app->pacer.plan.snap_seconds, tick_seconds);

        /* If the game stalls (e.g. the window was dragged), don't try to
         * catch up on hundreds of ticks at once: that can stall even longer,
         * a feedback loop known as the "spiral of death". Cap it. */
        if (frame_seconds > 0.25) {
            frame_seconds = 0.25;
        }
        /* Game speed (accessibility, M10): during play, real time is fed in
         * slower (85% or 70%), so fewer ticks run per second. Every tick is
         * still the same fixed GAME_TICK_DT, so the rules behave exactly as
         * at full speed; there are just fewer of them each second. Menus and
         * the pause screen always run at full speed. */
        if (state_top(&app->states) == STATE_PLAY) {
            frame_seconds *= (double)save_speed_percent(app->save.settings.game_speed) / 100.0;
        }
        /* A recording (NEON_SNAP_REC, core/snap.c) fixes the clock: every frame is
         * exactly 1/30 s of game time, however long saving it took. */
        if (snap_fixed_step(&app->snap) > 0.0f) frame_seconds = (double)snap_fixed_step(&app->snap);
        accumulator += frame_seconds;

        app_handle_events(app);

        const Uint64 update_start = SDL_GetTicksNS();
        app->bench.now.ticks = 0;
        while (accumulator >= tick_seconds && app->running) {
            if (!app->unattended) {
                input_update(&app->input);   /* sample input once PER TICK */
                /* The mouse: where it is in the window, turned into game units. */
                float mx = 0.0f, my = 0.0f;
                const SDL_MouseButtonFlags held = SDL_GetMouseState(&mx, &my);
                const Vec2 at = renderer_window_to_game(&app->renderer, mx, my);
                input_set_mouse(&app->input, at.x, at.y, (held & SDL_BUTTON_LMASK) != 0, (held & SDL_BUTTON_RMASK) != 0, (held & SDL_BUTTON_MMASK) != 0);
            }
            app_update(app, GAME_TICK_DT);
            accumulator -= tick_seconds;
            app->bench.now.ticks++;
        }
        app->bench.now.update_ms = (double)(SDL_GetTicksNS() - update_start) / 1e6;
        /* How far we are into the next tick, from 0.0 to just under 1.0. */
        float alpha = (float)(accumulator / tick_seconds);
        app_render(app, alpha);
        app_update_fps(app, now_ns);
        /* Benchmark mode (NEON_BENCH): what this whole frame cost, from the
         * last frame's start to this one's. Does nothing otherwise. */
        app->bench.now.frame_ms = (double)(now_ns - last_frame_ns) / 1e6;
        last_frame_ns = now_ns;
        gpu_ledger_frame_end();   /* this frame's GPU objects made and allocations: read by the bench and an overlay */
        heapcount_frame_end();
        bench_frame(app);
        const BenchFrame *f = &app->bench.now;
        const double wait = app->renderer.timing.wait_ms;
        const double gpu = app->renderer.timing.gpu_ms;   /* -1 unless timed (NEON_PERF_GPU, NEON_BENCH_GPU) */
        perf_overlay_record(&app->perf, f->frame_ms, f->update_ms + f->draw_ms + f->submit_ms - wait - SDL_max(gpu, 0.0),
                            wait, app->pacer.wait_ms, gpu);
        if (startup_check_frame()) app->running = false;   /* a --check run has drawn its frames */

    }
}

void app_shutdown(App *app)
{
    /* Release things in the REVERSE order of creation. Every 'create'
     * needs a matching 'destroy'. Forgetting one is a leak, and ASan will
     * tell you about it when the program exits. */
    /* Keep settings and any new hi-score. (A failed init has no save path
     * yet, so nothing is written then.) */
    if (app->running || app->states.count > 0) {
        app_record_progress(app);
        app_save(app);
    }
    snap_stop(&app->snap);           /* a recording cut short still closes its file */
    input_shutdown(&app->input);
    music_stream_stop(&app->music_stream);   /* the music loader's thread first: it hands tracks to the mixer */
    audio_shutdown(&app->audio);   /* stops the audio thread before SDL_Quit */

    if (app->gpu != NULL) {
        /* Make sure the GPU has finished all submitted work before we
         * release resources it might still be using. */
        SDL_WaitForGPUIdle(app->gpu);
#ifdef GAME_GPU_SHUTDOWN
        /* The game's own GPU objects (a pass of its own: pipelines, buffers,
         * render targets), released while the device still exists. */
        GAME_GPU_SHUTDOWN(app->gpu);
#endif
        art_release(&app->art, app->gpu);   /* loaded after the renderer, released before it */
        renderer_shutdown(&app->renderer);
        if (app->window != NULL) {
            SDL_ReleaseWindowFromGPUDevice(app->gpu, app->window);
        }
        /* Every GPU object the game and the engine made should be released
         * by now: anything alive is a leak, logged by tag (main.c decides
         * whether it fails the run: render/gpu_ledger.h). */
        (void)gpu_ledger_report_leaks();
        SDL_DestroyGPUDevice(app->gpu);
        app->gpu = NULL;   /* clear the pointer so it can't be used again by mistake */
    }
    if (app->window != NULL) {
        SDL_DestroyWindow(app->window);
        app->window = NULL;
    }
    SDL_Quit();
}

/* ---------------------------------------------------------------------------
 * Private helpers
 * --------------------------------------------------------------------------- */

static void app_handle_events(App *app)
{
    /* SDL collects OS events (key presses, window close...) in a queue.
     * SDL_PollEvent copies the next one into 'event' and returns true, or
     * returns false when the queue is empty.
     *
     * We pass '&event' (the ADDRESS of our local variable) so SDL can write
     * into it. This is how C functions "return" more than one value. */
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {   /* window closed, or Ctrl+C in a terminal */
            /* Logged so an unexpected exit can be told apart from the
             * game's own (app_quit): SDL also sends this event for SIGINT
             * and SIGTERM, e.g. from a 'timeout' wrapper (game review §4). */
            SDL_Log("Quit requested from outside (window closed or a signal)");
            app->running = false;
        }
        /* Switching to another window mid-game pauses it (not a snapshot
         * run's or a benchmark's window, which never takes the focus). */
        if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST && app_pauses_on_focus_loss(app->unattended, state_top(&app->states))) {
            state_push(app, STATE_PAUSE);
        }
        if (event.type == SDL_EVENT_WINDOW_DISPLAY_CHANGED || event.type == SDL_EVENT_DISPLAY_CURRENT_MODE_CHANGED) {
            pacer_display_changed(&app->pacer);   /* another refresh rate, maybe */
        }
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_F12 && !event.key.repeat && !app->unattended) {
            app->save.settings.show_perf = !app->save.settings.show_perf;   /* the performance overlay, in every build */
            app_apply_settings(app);
        }
        if (!app->unattended) input_handle_event(&app->input, &event);
    }
}

bool app_pauses_on_focus_loss(bool unattended, StateId top)
{
    return !unattended && top == STATE_PLAY;
}

/* MOUSE-LOOK (a game that defines GAME_MOUSE_LOOK in game/game_info.h): the
 * pointer is captured while the game is played, so moving the mouse turns
 * and aims (Input.mouse_dx / mouse_dy) instead of moving a pointer about the
 * screen; in every menu, the pause screen and the demo it is free. Asked of
 * SDL only when it changes. */
static void app_mouse_look(App *app)
{
#ifdef GAME_MOUSE_LOOK
    const bool want = !app->unattended && state_top(&app->states) == STATE_PLAY;
    if (want != app->mouse_captured && app->window != NULL) {
        SDL_SetWindowRelativeMouseMode(app->window, want);
        app->mouse_captured = want;
    }
#else
    (void)app;
#endif
}

static void app_update(App *app, float dt)
{
    app_mouse_look(app);
    app->ui_time += dt;
    app->ui_ticks++;
    state_update(app, dt);   /* the top screen: title, play, pause or settings */

    /* The toast runs on top of every screen. The jingle plays when a
     * toast appears (not when it was queued), so sound and picture match. */
    if (toast_update(&app->toast, dt)) {
        app_ui_sound(app, SFX_ACHIEVEMENT);
    }
}

/* Draws one frame: the screens from the bottom of the stack up, then the
 * toast above everything. */
static void app_render(App *app, float alpha)
{
    /* The art's size follows the scene's: 4K sprites and streamed images
     * when it is drawn bigger than 1080p (RENDER = NATIVE on a big screen). */
    bool hires = app->renderer.scene_width > (Uint32)GAME_WIDTH;
#ifndef NDEBUG
    if (SDL_getenv("NEON_HIRES") != NULL) hires = true;   /* dev: load the 4K art on any screen (to check it) */
#endif
    art_set_sprites_hires(&app->art, app->gpu, hires);
#if defined(GAME_ART_WANTED_ON) || defined(GAME_ART_WANTED)
    {
        /* The streamed images the game wants now or soon (optional: the
         * hook is named in game/game_info.h). GAME_ART_WANTED_ON is handed
         * what is on screen (states/state.h: a game shown, or waiting under
         * SETTINGS, the menus' backdrop...); the older GAME_ART_WANTED only
         * 'in_menus': the title's picture is on screen. Any image left out of
         * the list is let go. */
        ArtId want[40];
        const ScreenView view = state_view(&app->states);
#ifdef GAME_ART_WANTED_ON
        const int wanted = GAME_ART_WANTED_ON(&app->world, &view, want, (int)SDL_arraysize(want));
#else
        const int wanted = GAME_ART_WANTED(&app->world, view.title_loop_shown, want, (int)SDL_arraysize(want));
#endif
        art_stream(&app->art, app->gpu, want, wanted, hires);
    }
#endif
    /* The music tracks needed now or soon, most urgent first (the loader thread decodes them). */
    MusicId tracks[5];
    music_stream_update(&app->music_stream, &app->audio, tracks, app_music_wanted(&app->world, tracks));
    /* Timed in two parts for the benchmark (core/bench.h): 'draw' is building
     * the vertex batch, 'submit' is renderer_end_frame (upload, waiting for a
     * swapchain image, recording the GPU passes). */
    const Uint64 draw_start = SDL_GetTicksNS();
    if (!app->pacer.plan.draw) {   /* minimised or covered: nobody would see it (core/pacing.h) */
        app->bench.now.draw_ms = app->bench.now.submit_ms = 0.0;
        app->renderer.timing.wait_ms = 0.0;
        return;
    }
    if (!renderer_begin_frame(&app->renderer)) {
        return;
    }
    state_draw(app, alpha);
    toast_draw(&app->toast, &app->renderer, app->ui_time);   /* above every screen */
    if (app->perf.shown) perf_overlay_draw(&app->perf, &app->renderer, &app->pacer, &app->world);   /* above that: F12 */
    const Uint64 submit_start = SDL_GetTicksNS();
    renderer_end_frame(&app->renderer);
    app->bench.now.draw_ms   = (double)(submit_start - draw_start) / 1e6;
    app->bench.now.submit_ms = (double)(SDL_GetTicksNS() - submit_start) / 1e6;
    if (!snap_frame(&app->snap, &app->renderer)) app->running = false;   /* every frame saved */
}

/* ---------------------------------------------------------------------------
 * Services for the states
 * --------------------------------------------------------------------------- */

void app_apply_settings(App *app)
{
    const Settings *s = &app->save.settings;

    /* Key bindings (M10): the rebindable actions take the saved keys. */
    for (int a = 0; a < ACTION_COUNT; a++) {
        if (!input_action_rebindable((Action)a)) continue;
        for (int b = 0; b < INPUT_KEYS_PER_ACTION; b++) {
            app->input.keys[a][b] = (SDL_Scancode)s->keys[a][b];
            app->input.pads[a][b] = s->pads[a][b];
        }
        input_bind_mouse(&app->input, (Action)a, s->mice[a]);
    }

    /* The game's own settings (game/settings.def), handed to the game. */
#ifdef GAME_APPLY_SETTINGS
    GAME_APPLY_SETTINGS(&app->world, s->game);
#endif

    app->art.sprites_enabled               = s->sprites;
    app->art.background_enabled            = s->background;
    app->renderer.postfx.bloom_enabled     = s->bloom;
    app->renderer.postfx.crt_enabled       = s->crt;
    app->renderer.cap_1080                 = !s->render_native;
    app->perf.shown                        = s->show_perf || app->perf.forced;
    app->world.shake_strength = (float)s->shake / (float)SAVE_SHAKE_STEPS;
    app->renderer.style = (RenderStyle){
        .reduce_flashing = s->reduce_flashing,
        .colour_aid      = s->colour_aid,
        .hud_large       = s->hud_large,
    };

    /* Volume steps -> mixer gains. The maximum master gain (0.75) and music
     * gain (0.6) keep the defaults (8 and 5) at the levels tuned in M3/M4. */
    float master = (float)s->master_volume / (float)SAVE_VOLUME_STEPS * 0.75f;
    float music  = (float)s->music_volume  / (float)SAVE_VOLUME_STEPS * 0.6f;
    audio_set_volumes(&app->audio, master, music);

    /* Only touch the window when the setting actually changed. */
    if (s->fullscreen != app->fullscreen_applied) {
        if (s->fullscreen && app->display != 0) {
            /* Make sure fullscreen happens on the chosen monitor: move the
             * window there first (a no-op if it's already there). */
            SDL_SetWindowPosition(app->window, SDL_WINDOWPOS_CENTERED_DISPLAY(app->display),
                                  SDL_WINDOWPOS_CENTERED_DISPLAY(app->display));
        }
        if (SDL_SetWindowFullscreen(app->window, s->fullscreen)) {
            app->fullscreen_applied = s->fullscreen;
        } else {
            SDL_Log("SDL_SetWindowFullscreen failed: %s", SDL_GetError());
        }
    }
}

void app_save(App *app)
{
    if (app->save_path[0] != '\0' && !app->unattended) {
        save_write_file(&app->save, app->save_path);
    }
}

bool app_ship_earned(const App *app, ShipType ship)
{
    if (ship == SHIP_BALANCED) return true;   /* the first is always open */
    if (ship < SHIP_BALANCED || ship >= SHIP_COUNT) return false;   /* (two tests, so a game with one craft is no "always true" comparison) */
#ifdef GAME_SHIP_ACHIEVEMENT
    /* A game whose craft are opened by ACHIEVEMENTS (optional hook: it names
     * the achievement for a craft, or NULL): earned once that one is unlocked. */
    if (achievements_is_unlocked(&app->achievements, GAME_SHIP_ACHIEVEMENT((int)ship))) return true;
#endif
    return app->save.settings.ship_unlocked[ship];
}

bool app_ship_unlocked(const App *app, ShipType ship)
{
    return app_ship_earned(app, ship) || (app->dev_unlock_all && ship >= 0 && ship < SHIP_COUNT);
}

/* A listener on the event bus (subscribed in app_init with the App itself
 * as its ctx): when an event earns a craft that isn't open yet, remember
 * it in the save file and say so with a toast. The game rules never know. */
static void ships_listener(void *ctx, const GameEvent *e)
{
    App *app = ctx;
    for (int s = SHIP_BALANCED + 1; s < SHIP_COUNT; s++) {
        if (app->save.settings.ship_unlocked[s] || !ship_unlocked_by((ShipType)s, e)) continue;
        app->save.settings.ship_unlocked[s] = true;
        char text[TOAST_TEXT_LEN];
        SDL_snprintf(text, sizeof text, "NEW " GAME_WORD_CRAFT ": %s", ship_def((ShipType)s)->name);
        toast_push(&app->toast, text);
        SDL_Log("Craft unlocked: %s", ship_def((ShipType)s)->name);
        app_save(app);   /* at once: rare, and a crash mustn't lose it */
    }
}

void app_start_game(App *app)
{
    Difficulty d    = (Difficulty)app->save.settings.difficulty;
    GameMode   mode = (GameMode)app->save.settings.mode;
    if (!game_mode_offered(mode)) mode = MODE_CLASSIC;   /* a mode this game does not list (core/game_mode.h) */
    ShipType   ship = (ShipType)app->save.settings.ship;
    if (!app_ship_unlocked(app, ship)) ship = SHIP_BALANCED;   /* the launch screen never starts a locked craft; belt and braces */
    GameSetup setup = {
        .mode       = mode,
        .difficulty = d,
        .ship       = ship,
        .cheat_ship = !app_ship_earned(app, ship),   /* flown only thanks to the F8 cheat: the game counts as cheated */
        /* A new seed every game, from the clock (Daily: from the date). A
         * fixed seed would replay the same game (the tests rely on that). */
        .seed       = (mode == MODE_DAILY) ? game_mode_daily_seed(app_today())
                                           : SDL_GetTicksNS() ^ (Uint64)SDL_GetPerformanceCounter(),
        /* With the F9 dev cheat on, the World is created already cheated, so
         * the "game started" events dispatched below are marked cheated too. */
        .infinite_lives = false,   /* (the immortal dev cheat is applied by the play screen every tick) */
        .speed_percent  = save_speed_percent(app->save.settings.game_speed),
    };
    if (mode == MODE_DAILY) scores_set_today(&app->scores, app_today());   /* a new day: a fresh Daily table */
    world_start(&app->world, &setup);
#ifdef GAME_READ_STATS
    /* The game's hook (game/game_info.h): what the player has done in every
     * game before, read-only, for rules that depend on it (a campaign's open
     * missions). Not for the demo, which plays the same for everyone. */
    GAME_READ_STATS(&app->world, &app->stats);
#endif
    app->world.hi_score = scores_best(&app->scores, app->world.mode, d);
    app_apply_settings(app);   /* world_init reset shake_strength */
    app_dispatch_events(app);  /* world_init emitted "game started" and "wave 1" */
}

void app_start_demo(App *app)
{
    /* A few fixed seeds, taken in turn, so each demo plays out differently
     * (but the same every time it comes round: handy when tuning the bot). */
    static const Uint64 DEMO_SEEDS[] = { 2027, 41, 777, 1984, 31337 };
    enum { DEMO_SEED_COUNT = sizeof DEMO_SEEDS / sizeof DEMO_SEEDS[0] };
    DemoScreen *d = &app->screens.demo;
    GameSetup setup = {
#ifdef GAME_DEMO_MODE
        .mode       = GAME_DEMO_MODE, /* the game's choice (game/game_info.h) */
#else
        .mode       = MODE_ENDLESS,   /* (Classic plays the same waves every game: its seed changes nothing) */
#endif
        .difficulty = DIFFICULTY_NORMAL,
        .seed       = DEMO_SEEDS[d->count % DEMO_SEED_COUNT],
        .demo       = true,
    };
    d->count++;
    d->time = 0.0f;
    /* A zeroed Input: nothing held. Its gamepad pointers are all NULL, so
     * it owns nothing and never needs input_shutdown. */
    SDL_memset(&d->input, 0, sizeof d->input);
    world_start(&app->world, &setup);
    app->world.hi_score = scores_best(&app->scores, app->world.mode, app->world.difficulty);   /* shown, never raised */
    app_apply_settings(app);   /* shake strength (world_start reset it) */
    app_dispatch_events(app);  /* marked as cheated: only the sounds react */
}

static void save_achievements(App *app)
{
    if (app->achievements_path[0] != '\0' && !app->unattended) {
        achievements_write_progress(&app->achievements, app->achievements_path);
    }
}

int app_score_rank(const App *app)
{
    /* A run that used a dev cheat at ANY point never makes the tables, even
     * with points scored before the cheat was switched on: the whole run is
     * void. The same goes for a run slowed by the game speed setting (M10)
     * and the demo (world_hiscore_counts covers all three). */
    const World *w = &app->world;
    if (!world_hiscore_counts(w)) return -1;
    return scores_rank(&app->scores, w->mode, w->difficulty, w->score);
}

int app_submit_score(App *app, const char *initials)
{
    const World *w = &app->world;
    if (!world_hiscore_counts(w)) return -1;
    ScoreEntry e = { .score = w->score, .wave = w->wave, .ship = (int)w->ship };
#ifdef GAME_SCORE_MARK
    e.mark = SDL_clamp(GAME_SCORE_MARK(w), 0, 99);   /* the game's mark for the run (game/game_info.h), as the file keeps it */
#endif
    /* snprintf copies at most sizeof - 1 chars and always ends with '\0'. */
    SDL_snprintf(e.initials, sizeof e.initials, "%s", initials);
    /* A Daily that crossed midnight is filed under the day it ENDED on: the
     * table is for one date at a time, and the old date's would be wiped at the next look. */
    if (w->mode == MODE_DAILY) scores_set_today(&app->scores, app_today());
    int rank = scores_insert(&app->scores, w->mode, w->difficulty, &e);
    SDL_snprintf(app->scores.last_initials, sizeof app->scores.last_initials, "%s", e.initials);
    scores_clean_initials(app->scores.last_initials);
    app->scores.dirty = true;
    app_record_progress(app);   /* writes scores.cfg now: a crash later can't lose it */
    return rank;
}

void app_record_progress(App *app)
{
    /* M14 review: a failed write (read-only folder, full disk) leaves the
     * data dirty, and the game-over screen calls this every tick: retry at
     * most every few seconds instead of 60 times a second. */
    const Uint64 now = SDL_GetTicksNS();
    if (now < app->progress_retry_ns || app->unattended) return;
    if (app->scores.dirty && app->scores_path[0] != '\0') {
        scores_write_file(&app->scores, app->scores_path);
    }
    if (app->achievements.dirty) {
        save_achievements(app);
    }
    if (app->stats.dirty && app->stats_path[0] != '\0') {
        stats_write_file(&app->stats, app->stats_path);
    }
    bool still_dirty = (app->scores.dirty && app->scores_path[0] != '\0') || (app->achievements.dirty && app->achievements_path[0] != '\0') ||
                       (app->stats.dirty && app->stats_path[0] != '\0');
    if (still_dirty) app->progress_retry_ns = now + 5000000000ull;   /* 5 s */
}

void app_dispatch_events(App *app)
{
    event_bus_dispatch(&app->bus, &app->world.events);

    /* Anything unlock? Toast each one, and save right away: an unlock is
     * rare, and the player shouldn't lose it if the game crashes. */
    bool unlocked = false;
    int i;
    while ((i = achievements_pop_unlocked(&app->achievements)) >= 0) {
        SDL_Log("Achievement unlocked: %s", app->achievements.defs[i].name);
        toast_push(&app->toast, app->achievements.defs[i].name);
        unlocked = true;
    }
    if (unlocked) {
        save_achievements(app);
    }
}

void app_ui_sound(App *app, SfxId id)
{
    audio_play(&app->audio, id, 1.0f, 0.0f);
}

void app_play_music(App *app, MusicId id)
{
    if (app->audio.music_current != (int)id) {
        audio_play_music(&app->audio, (int)id);
    }
    /* The menus always play their track in full; in a game, states/play.c
     * sets the intensity from the World every tick. */
    if (id == MUSIC_MENU) {
        audio_set_music_intensity(&app->audio, 1.0f);
    }
}

void app_quit(App *app)
{
    SDL_Log("Quitting (the game's own exit)");
    app->running = false;
}

/* Once a second, put the measured frame rate in the window title. */
static void app_update_fps(App *app, Uint64 now_ns)
{
    app->fps_frames++;
    Uint64 elapsed = now_ns - app->fps_timer_ns;
    if (elapsed >= SDL_NS_PER_SECOND) {
        char title[64];
        double fps = (double)app->fps_frames * 1e9 / (double)elapsed;
        snprintf(title, sizeof title, GAME_WINDOW_NAME "  |  %.0f fps", fps);
        SDL_SetWindowTitle(app->window, title);
        app->fps_frames   = 0;
        app->fps_timer_ns = now_ns;
    }
}
