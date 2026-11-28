/* =============================================================================
 * core/bench.c: the benchmark mode (see bench.h)
 * ============================================================================= */

#include "core/bench.h"
#include "game/game_info.h"   /* the game's optional hooks (GAME_BENCH_...) are named there */

#include "core/app.h"
#include "core/config.h"
#include "states/state.h"

#define WARMUP_SECONDS   3.0    /* not measured: the scene settles, caches warm up */
#define MEASURE_SECONDS 12.0    /* unless NEON_BENCH_SECONDS says otherwise */
#define BIN_MS          0.02
#define BENCH_SEED      2027    /* every benchmark game is the same game */

#ifndef GAME_BENCH_SCENES
/* The scenes of a game that lists none: what every game has. */
#ifdef GAME_DEMO_MODE
#define BENCH_DEMO_MODE GAME_DEMO_MODE
#else
#define BENCH_DEMO_MODE MODE_ENDLESS
#endif
static const BenchScene DEFAULT_SCENES[] = {
    { .name = "title screen", .title = true },
    { .name = "the demo",                  .mode = BENCH_DEMO_MODE, .difficulty = DIFFICULTY_NORMAL, .wave = 1 },
    { .name = "the demo, glow off",        .mode = BENCH_DEMO_MODE, .difficulty = DIFFICULTY_NORMAL, .wave = 1, .no_bloom = true },
    { .name = "the demo, CRT on",          .mode = BENCH_DEMO_MODE, .difficulty = DIFFICULTY_NORMAL, .wave = 1, .crt = true },
    { .name = "the demo, vector graphics", .mode = BENCH_DEMO_MODE, .difficulty = DIFFICULTY_NORMAL, .wave = 1, .vectors = true },
    { .name = "the demo, RENDER 1080P",    .mode = BENCH_DEMO_MODE, .difficulty = DIFFICULTY_NORMAL, .wave = 1, .render_1080 = true },
};
#endif

const BenchScene *bench_scenes(int *count)
{
#ifdef GAME_BENCH_SCENES
    return GAME_BENCH_SCENES(count);
#else
    *count = (int)SDL_arraysize(DEFAULT_SCENES);
    return DEFAULT_SCENES;
#endif
}

bool bench_requested(void)
{
    const char *v = SDL_getenv("NEON_BENCH");   /* borrowed: owned by the environment */
    return v != NULL && v[0] != '\0' && v[0] != '0';
}

bool bench_in_window(void)
{
    return bench_requested() && SDL_getenv("NEON_BENCH_WINDOW") != NULL;
}

void bench_stats_add(BenchStats *s, const BenchFrame *f, Uint32 vertices, Uint32 runs)
{
    const int bin = SDL_clamp((int)(f->frame_ms / BIN_MS), 0, BENCH_BINS - 1);
    s->hist[bin]++;
    s->frames++;
    s->frame_sum  += f->frame_ms;
    s->frame_max   = SDL_max(s->frame_max, f->frame_ms);
    s->update_sum += f->update_ms;  s->update_max = SDL_max(s->update_max, f->update_ms);
    s->ticks      += (Uint64)f->ticks;
    s->draw_sum   += f->draw_ms;    s->draw_max   = SDL_max(s->draw_max, f->draw_ms);
    s->submit_sum += f->submit_ms;  s->submit_max = SDL_max(s->submit_max, f->submit_ms);
    s->max_vertices = SDL_max(s->max_vertices, vertices);
    s->max_runs     = SDL_max(s->max_runs, runs);
}

double bench_stats_percentile(const BenchStats *s, double pct)
{
    /* Walk the histogram from the fastest bin until 'pct' percent of the
     * frames have been passed: that bin's middle is the answer. */
    const Uint64 want = (Uint64)((double)s->frames * pct / 100.0);
    Uint64 seen = 0;
    for (int i = 0; i < BENCH_BINS; i++) {
        seen += s->hist[i];
        if (seen > want) return ((double)i + 0.5) * BIN_MS;
    }
    return (double)BENCH_BINS * BIN_MS;
}

/* Turns vsync off if the window can (IMMEDIATE: no waiting at all; MAILBOX:
 * no waiting, the newest image wins). Without either, vsync stays and the
 * numbers top out at the display's refresh rate. */
static void uncap_frame_rate(App *app)
{
    const SDL_GPUPresentMode modes[2] = { SDL_GPU_PRESENTMODE_IMMEDIATE, SDL_GPU_PRESENTMODE_MAILBOX };
    for (int i = 0; i < 2; i++) {
        if (SDL_WindowSupportsGPUPresentMode(app->gpu, app->window, modes[i]) &&
            SDL_SetGPUSwapchainParameters(app->gpu, app->window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, modes[i])) {
            SDL_Log("BENCH: vsync off (%s)", i == 0 ? "immediate" : "mailbox");
            return;
        }
    }
    SDL_Log("BENCH: can't turn vsync off; frame times are capped by the display");
}

static void setup_scene(App *app)
{
    int count = 0;
    const BenchScene *s = &bench_scenes(&count)[app->bench.scene];
    SDL_zero(app->bench.stats);
    app->bench.scene_time = 0.0;

    if (s->title) {
        app_apply_settings(app);   /* the picture options a scene before may have changed */
        state_reset(app, STATE_TITLE);
    } else {
        /* A demo (nothing counts), then the same World started again as the
         * scene's own fixed game with infinite lives, and skipped ahead. */
        app_start_demo(app);
        GameSetup setup = app->world.setup;   /* a copy: world_start wipes the World it is in */
        setup.mode = s->mode;
        setup.difficulty = s->difficulty;
        setup.seed = BENCH_SEED;
        setup.infinite_lives = true;
        world_start(&app->world, &setup);
        app_apply_settings(app);   /* after the start: it resets what the settings give the World */
        app_dispatch_events(app);
        for (int guard = 0; app->world.wave < s->wave && guard < 1000; guard++) world_cheat_skip_wave(&app->world);
        state_reset(app, STATE_DEMO);
    }
    /* The scene's picture options, over the saved settings. */
    if (s->no_bloom) app->renderer.postfx.bloom_enabled = false;
    if (s->crt)      app->renderer.postfx.crt_enabled   = true;
    if (s->vectors)  app->art.sprites_enabled           = false;
    app->renderer.cap_1080 = s->render_1080;
}

void bench_start(App *app)
{
    Bench *b = &app->bench;
    b->active = true;
    b->scene  = 0;
    b->measure_seconds = MEASURE_SECONDS;
    const char *seconds = SDL_getenv("NEON_BENCH_SECONDS");
    if (seconds != NULL && SDL_atof(seconds) > 0.0) b->measure_seconds = SDL_atof(seconds);
    /* The real thing: fullscreen at native resolution (NEON_BENCH_WINDOW=1
     * keeps the window as it is, to try the benchmark beside other work: the
     * numbers are then the window's). Never saved: a benchmark is
     * unattended (App.unattended), so app_save does nothing. */
    app->save.settings.fullscreen    = !bench_in_window();
    app->save.settings.render_native = true;
    app->save.settings.game_speed    = 0;   /* full speed */
    app_apply_settings(app);
    uncap_frame_rate(app);
    setup_scene(app);
}

static void report(const App *app, const BenchScene *scene)
{
    const BenchStats *s = &app->bench.stats;
    if (s->frames == 0) return;
    const double n = (double)s->frames, avg = s->frame_sum / n;
    SDL_Log("BENCH | %-30s | %6.0f fps | frame avg %.2f  p50 %.2f  p95 %.2f  p99 %.2f  max %.2f ms",
            scene->name, 1000.0 / avg, avg, bench_stats_percentile(s, 50), bench_stats_percentile(s, 95),
            bench_stats_percentile(s, 99), s->frame_max);
    SDL_Log("BENCH |   update %.3f ms per tick (worst frame %.2f) | draw avg %.3f max %.2f | submit avg %.3f max %.2f ms | %ux%u",
            s->ticks ? s->update_sum / (double)s->ticks : 0.0, s->update_max, s->draw_sum / n, s->draw_max,
            s->submit_sum / n, s->submit_max, app->renderer.postfx.width, app->renderer.postfx.height);
    SDL_Log("BENCH |   peaks: vertices %u / %d, draw runs %u / %d",
            s->max_vertices, RENDERER_MAX_VERTICES, s->max_runs, RENDERER_MAX_RUNS);
}

void bench_frame(App *app)
{
    Bench *b = &app->bench;
    if (!b->active) return;
    int count = 0;
    const BenchScene *scenes = bench_scenes(&count);
    const BenchFrame *f = &b->now;
    b->scene_time += f->frame_ms / 1000.0;
    app->screens.demo.time = 0.0f;   /* a demo normally ends after tune.demo_seconds; a benchmark decides itself */
#ifdef GAME_BENCH_FRAME
    if (!scenes[b->scene].title) GAME_BENCH_FRAME(&app->world, b->scene, f->frame_ms / 1000.0);
#endif
    if (b->scene_time > WARMUP_SECONDS) {
        bench_stats_add(&b->stats, f, app->renderer.vertex_count, app->renderer.run_count);
    }
    if (b->scene_time >= WARMUP_SECONDS + b->measure_seconds) {
        report(app, &scenes[b->scene]);
        b->scene++;
        if (b->scene >= count) {
            SDL_Log("BENCH: done");
            b->active = false;
            app_quit(app);
            return;
        }
        setup_scene(app);
    }
}
