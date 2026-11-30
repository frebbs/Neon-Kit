/* =============================================================================
 * tests/test_perf.c: the performance tools, with no window and no GPU
 *
 * The frame pacing's arithmetic (core/pacing.h: the plan, the deadline
 * schedule, the spin, the snap to whole ticks), the FRAME RATE, VSYNC and
 * PERFORMANCE settings through the save file (systems/save.h), the
 * performance overlay's summary (ui/perf_overlay.h), the GPU ledger
 * (render/gpu_ledger.h: counting, churn), the heap counter
 * (core/heapcount.h), the sort that never allocates (core/sort.h), the
 * staging buffer's sizes (render/gpu_staging.h) and the benchmark's memory
 * line and soak verdicts (core/bench.h). Moved out of test_helpers.c, which
 * had reached its size limit.
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "core/bench.h"
#include "core/hash.h"
#include "core/heapcount.h"
#include "core/pacing.h"
#include "core/sort.h"
#include "render/gpu_ledger.h"
#include "render/gpu_staging.h"
#include "systems/save.h"
#include "ui/perf_overlay.h"

/* The deadline schedule (core/pacing.h): early frames sleep to the next
 * deadline, which is always the last one plus the period (no drift); a
 * frame a little late keeps the schedule, one more than a period late starts
 * it again from now; no period, or the first frame, starts at once. */
static void test_pacing_schedule(void)
{
    const Uint64 ms = 1000000, period = 16666667;   /* 60 a second, in ns */
    PaceStep s = pacing_step(5 * ms, 0, period);     /* the first frame */
    CHECK(s.sleep_ns == 0 && s.deadline_ns == 5 * ms && !s.resynced);
    s = pacing_step(10 * ms, 5 * ms, period);        /* 5 ms of work: sleep the rest */
    CHECK(s.sleep_ns == 5 * ms + period - 10 * ms && s.deadline_ns == 5 * ms + period);
    /* A hundred frames of uneven work land exactly on the schedule. */
    Uint64 deadline = 1000 * ms;
    for (int i = 0; i < 100; i++) {
        const Uint64 now = deadline + (Uint64)(i % 7) * ms;   /* 0 .. 6 ms of work after the last start */
        s = pacing_step(now, deadline, period);
        CHECK(s.deadline_ns == deadline + period && now + s.sleep_ns == s.deadline_ns);
        deadline = s.deadline_ns;
    }
    CHECK(deadline == 1000 * ms + 100 * period);
    /* 3 ms late: no sleep, but the deadline stays on the schedule. */
    s = pacing_step(deadline + period + 3 * ms, deadline, period);
    CHECK(s.sleep_ns == 0 && s.deadline_ns == deadline + period && !s.resynced);
    /* Two periods late (a window drag): start again from now. */
    s = pacing_step(deadline + 3 * period, deadline, period);
    CHECK(s.sleep_ns == 0 && s.deadline_ns == deadline + 3 * period && s.resynced);
    s = pacing_step(deadline + ms, deadline, 0);     /* no timer */
    CHECK(s.sleep_ns == 0 && s.deadline_ns == deadline + ms);
    /* The spin before a deadline: twice the OS sleep's lateness and 50 us, within its limits. */
    CHECK(pacing_spin_margin(60000) == 170000 && pacing_spin_margin(0) == PACE_SPIN_MIN_NS);
    CHECK(pacing_spin_margin(10 * ms) == PACE_SPIN_MAX_NS);
    /* A real sleep of 2 ms lands on its deadline (never before it). */
    const Uint64 due = SDL_GetTicksNS() + 2 * ms;
    (void)pacing_sleep_until(due, pacing_spin_margin(PACE_LATE_START_NS));
    CHECK(SDL_GetTicksNS() >= due);
}

/* The plan: which present mode and which timer for each cap, display and
 * window state; the snap that keeps one tick a frame. */
static void test_pacing_plan(void)
{
    const Uint64 p60 = SDL_NS_PER_SECOND / 60;
    PaceInput in = { .cap = PACE_CAP_60, .vsync = true, .refresh_hz = 144.0f, .unfocused_hz = 30, .hidden_hz = 10,
                     .mailbox_ok = true, .immediate_ok = true };
    PacePlan p = pacing_plan(&in);   /* 60 on 144 Hz: MAILBOX and the timer */
    CHECK(p.present == SDL_GPU_PRESENTMODE_MAILBOX && p.period_ns == p60 && p.draw && p.target_hz == 60.0f && !p.backstop);
    in.mailbox_ok = false;           /* no MAILBOX: VSYNC and the timer */
    p = pacing_plan(&in);
    CHECK(p.present == SDL_GPU_PRESENTMODE_VSYNC && p.period_ns == p60);
    in.refresh_hz = 59.95f;          /* at the refresh: vsync alone */
    p = pacing_plan(&in);
    CHECK(p.present == SDL_GPU_PRESENTMODE_VSYNC && p.backstop && SDL_fabs(p.snap_seconds - 1.0 / 59.95) < 1e-6);
    CHECK(p.period_ns < SDL_NS_PER_SECOND * 100 / 5995 && p.period_ns > SDL_NS_PER_SECOND * 100 / 6300);   /* the backstop: a little faster */
    in.cap = PACE_CAP_DISPLAY;  in.refresh_hz = 144.0f;
    p = pacing_plan(&in);
    CHECK(p.present == SDL_GPU_PRESENTMODE_VSYNC && p.backstop && p.target_hz == 144.0f);
    in.refresh_hz = 0.0f;            /* the display does not say: 60 is assumed */
    CHECK(pacing_plan(&in).target_hz == 60.0f);
    in.refresh_hz = 144.0f;  in.mailbox_ok = true;  in.cap = PACE_CAP_UNLIMITED;
    p = pacing_plan(&in);            /* unlimited with vsync: MAILBOX, no timer, no snap */
    CHECK(p.present == SDL_GPU_PRESENTMODE_MAILBOX && p.period_ns == 0 && p.snap_seconds == 0.0);
    in.vsync = false;                /* vsync off: IMMEDIATE */
    CHECK(pacing_plan(&in).present == SDL_GPU_PRESENTMODE_IMMEDIATE);
    in.cap = PACE_CAP_240;  in.immediate_ok = false;
    p = pacing_plan(&in);            /* over the refresh, vsync off: MAILBOX and the timer */
    CHECK(p.present == SDL_GPU_PRESENTMODE_MAILBOX && p.period_ns == SDL_NS_PER_SECOND / 240);
    in.unfocused = true;             /* unfocused: the lower cap */
    CHECK(pacing_plan(&in).period_ns == SDL_NS_PER_SECOND / 30);
    in.hidden = true;                /* hidden: no drawing, ten wakes a second */
    p = pacing_plan(&in);
    CHECK(!p.draw && p.period_ns == SDL_NS_PER_SECOND / 10 && p.snap_seconds == 0.0 && !p.backstop);
    CHECK(pacing_cap_hz(PACE_CAP_144) == 144 && pacing_cap_hz(PACE_CAP_UNLIMITED) == 0 && pacing_cap_hz(99) == 0);
    CHECK(SDL_strcmp(pacing_cap_word(PACE_CAP_DEFAULT), "60") == 0 && SDL_strcmp(pacing_cap_word(-1), "?") == 0);

    /* The snap: near 1/60 is 1/60 exactly, near 1/30 two ticks; a 59.95 Hz
     * display counts as one tick; 144 is left alone unless near its own. */
    const double tick = 1.0 / 60.0;
    CHECK(pacing_snap(0.0168, 1.0 / 60.0, tick) == tick);
    CHECK(pacing_snap(0.0331, 1.0 / 30.0, tick) == 2.0 * tick);
    CHECK(pacing_snap(0.01668, 1.0 / 59.95, tick) == tick);
    CHECK(pacing_snap(0.0335, 1.0 / 60.0, tick) == 2.0 * tick);   /* a refresh missed: two */
    CHECK(pacing_snap(0.0069, 1.0 / 144.0, tick) == 1.0 / 144.0);
    CHECK(pacing_snap(0.0120, 1.0 / 144.0, tick) == 0.0120);      /* between: as measured */
    CHECK(pacing_snap(0.0083, 1.0 / 120.0, tick) == tick / 2.0);
    CHECK(pacing_snap(0.0123, 0.0, tick) == 0.0123);              /* no nominal length */
    /* A 30 cap gives exactly two ticks a frame, frame after frame. */
    double acc = 0.0;
    int ticks = 0;
    for (int f = 0; f < 300; f++) {
        acc += pacing_snap(f % 2 ? 0.0329 : 0.0338, 1.0 / 30.0, tick);
        int n = 0;
        while (acc >= tick) { acc -= tick; n++; }
        ticks += n;
        CHECK(n == 2);
    }
    CHECK(ticks == 600);
}

/* The FRAME RATE, VSYNC and PERFORMANCE settings: 60, on and off for a new
 * player; through the save text and back; out-of-range numbers clamped. */
static void test_pacing_settings(void)
{
    static SaveData a, b;   /* static: a SaveData holds every binding (a few KB) */
    save_defaults(&a);
    CHECK(a.settings.frame_cap == PACE_CAP_60 && a.settings.vsync && !a.settings.show_perf);
    a.settings.frame_cap = PACE_CAP_144;
    a.settings.vsync = false;
    a.settings.show_perf = true;
    static char text[SAVE_TEXT_MAX];
    CHECK(save_format(&a, text, sizeof text) > 0);
    CHECK(SDL_strstr(text, "frame_cap = 6\n") != NULL && SDL_strstr(text, "vsync = 0\n") != NULL);
    save_defaults(&b);
    save_parse(&b, text);
    CHECK(b.settings.frame_cap == PACE_CAP_144 && !b.settings.vsync && b.settings.show_perf);
    save_parse(&b, "frame_cap = 99\n");
    CHECK(b.settings.frame_cap == PACE_CAP_UNLIMITED);
    save_parse(&b, "frame_cap = -4\n");
    CHECK(b.settings.frame_cap == PACE_CAP_DISPLAY);
}

/* The overlay's summary: the frames of the last second, their average and
 * p99, from a ring that has wrapped. */
static void test_perf_summary(void)
{
    static PerfSample ring[PERF_HISTORY];
    int head = 0, count = 0;
    for (int i = 0; i < 1500; i++) {   /* more than the ring holds: it wraps */
        ring[head] = (PerfSample){ .frame_ms = (i % 100 == 0) ? 40.0f : 10.0f, .cpu_ms = 2.0f, .wait_ms = 1.0f, .pace_ms = 5.0f };
        head = (head + 1) % PERF_HISTORY;
        count = SDL_min(count + 1, (int)PERF_HISTORY);
    }
    const PerfSummary s = perf_overlay_summarise(ring, PERF_HISTORY, head, count, 1000.0);
    /* Newest first: 99 frames of 10 ms, then the 40 ms one (frame 1400)
     * passes the second: 100 frames, one slow, so the p99 (the second
     * slowest of 100) is 10 ms and the max 40. */
    CHECK(s.frames == 100 && s.max_ms == 40.0f && s.p99_ms == 10.0f);
    CHECK(SDL_fabsf(s.cpu_ms - 2.0f) < 1e-5f && SDL_fabsf(s.pace_ms - 5.0f) < 1e-5f);
    CHECK(SDL_fabsf(s.fps - (float)(100.0 * 1000.0 / 1030.0)) < 0.01f);
    /* 1024 frames, the 11 slowest at 30 ms: more than 1 %, so the p99 is 30. */
    for (int i = 0; i < PERF_HISTORY; i++) ring[i] = (PerfSample){ .frame_ms = i < 11 ? 30.0f : 1.0f };
    const PerfSummary t = perf_overlay_summarise(ring, PERF_HISTORY, 0, PERF_HISTORY, 2000.0);
    CHECK(t.frames == PERF_HISTORY && t.p99_ms == 30.0f && t.max_ms == 30.0f);
    /* The GPU's average counts only the frames it was timed on (below 0: not). */
    CHECK(t.gpu_ms == 0.0f);   /* designated initialisers left gpu_ms 0: timed, at 0 ms */
    for (int i = 0; i < PERF_HISTORY; i++) ring[i] = (PerfSample){ .frame_ms = 10.0f, .gpu_ms = (i % 2) ? 4.0f : -1.0f };
    CHECK(SDL_fabsf(perf_overlay_summarise(ring, PERF_HISTORY, 0, PERF_HISTORY, 1000.0).gpu_ms - 4.0f) < 1e-5f);
    for (int i = 0; i < PERF_HISTORY; i++) ring[i].gpu_ms = -1.0f;
    CHECK(perf_overlay_summarise(ring, PERF_HISTORY, 0, PERF_HISTORY, 1000.0).gpu_ms < 0.0f);
    const PerfSummary none = perf_overlay_summarise(ring, PERF_HISTORY, 0, 0, 1000.0);
    CHECK(none.frames == 0 && none.fps == 0.0f);
}

/* The GPU ledger (render/gpu_ledger.h), headless: made-up handles stand for
 * GPU objects. Counts and bytes by kind and tag, the hash table through many
 * makes and releases (in another order), a frame's churn, bad releases, and
 * the leak report naming what a game forgot. */
static void test_gpu_ledger(void)
{
    gpu_ledger_reset();
    static Uint8 fake[3000];   /* addresses only: the ledger never reads them */
    for (int i = 0; i < 3000; i++) {
        const GpuKind kind = i % 3 == 0 ? GPU_KIND_TEXTURE : GPU_KIND_BUFFER;
        CHECK(gpu_ledger_note_create(kind, i % 2 ? "test.odd" : "test.even", 100, &fake[i]));
    }
    GpuLedgerTotals t;
    gpu_ledger_totals(&t);
    CHECK(t.count == 3000 && t.bytes == 300000 && t.live[GPU_KIND_TEXTURE] == 1000 && t.live[GPU_KIND_BUFFER] == 2000);
    CHECK(t.frame_created == 0);   /* the frame is not closed yet */
    gpu_ledger_frame_end();
    gpu_ledger_totals(&t);
    CHECK(t.frame_created == 3000 && t.frame_created_bytes == 300000);
    CHECK(!gpu_ledger_note_create(GPU_KIND_BUFFER, "test.odd", 1, &fake[1]));   /* already alive */
    /* Released backwards, all but every hundredth; every lookup still finds its object. */
    for (int i = 2999; i >= 0; i--) {
        if (i % 100 == 0) continue;
        const GpuKind kind = i % 3 == 0 ? GPU_KIND_TEXTURE : GPU_KIND_BUFFER;
        CHECK(gpu_ledger_note_release(kind, &fake[i]));
    }
    gpu_ledger_frame_end();
    gpu_ledger_totals(&t);
    CHECK(t.count == 30 && t.bytes == 3000 && t.peak_bytes == 300000 && t.frame_created == 0 && t.frame_released == 2970);
    CHECK(!gpu_ledger_note_release(GPU_KIND_BUFFER, &fake[1]));      /* released already */
    CHECK(!gpu_ledger_note_release(GPU_KIND_BUFFER, &fake[0]));      /* a texture, not a buffer */
    gpu_ledger_totals(&t);
    CHECK(t.bad_releases == 3);   /* the make above and these two */
    CHECK(gpu_ledger_tag_count() == 2);
    GpuLedgerTag tag;
    REQUIRE(gpu_ledger_tag(0, &tag));
    CHECK(SDL_strcmp(tag.tag, "test.even") == 0 && tag.live == 30 && tag.created == 1500 && tag.peak_bytes == 150000);
    CHECK(!gpu_ledger_tag(2, &tag));
    CHECK(gpu_ledger_report_leaks() == 30 && gpu_ledger_leaked() == 30);
    for (int i = 0; i < 3000; i += 100) CHECK(gpu_ledger_note_release(i % 3 == 0 ? GPU_KIND_TEXTURE : GPU_KIND_BUFFER, &fake[i]));
    CHECK(gpu_ledger_report_leaks() == 0 && gpu_ledger_live_bytes() == 0 && gpu_ledger_live_count() == 0);
    char line[256];
    gpu_ledger_format(line, sizeof line);
    CHECK(SDL_strstr(line, "gpu memory: 0.0 MB in 0 buffers / 0 textures") != NULL && SDL_strstr(line, "peak 0.3 MB") != NULL);

    /* A texture's bytes: every level, every layer, times the samples. */
    const SDL_GPUTextureCreateInfo rgba = { .type = SDL_GPU_TEXTURETYPE_2D, .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
                                            .width = 8, .height = 4, .layer_count_or_depth = 1, .num_levels = 4 };
    CHECK(gpu_ledger_texture_bytes(&rgba) == (8 * 4 + 4 * 2 + 2 * 1 + 1 * 1) * 4);
    SDL_GPUTextureCreateInfo msaa = rgba;
    msaa.num_levels = 1;
    msaa.layer_count_or_depth = 3;
    msaa.type = SDL_GPU_TEXTURETYPE_2D_ARRAY;
    msaa.sample_count = SDL_GPU_SAMPLECOUNT_4;
    CHECK(gpu_ledger_texture_bytes(&msaa) == 8 * 4 * 4 * 3 * 4);
    gpu_ledger_reset();
}

/* CHURN: the same 64 objects made and released 200 times over (as a driver
 * hands back the same addresses), in a different order each round. Nothing
 * may grow: every round ends with nothing alive, the peak stays one round's
 * bytes, every release finds its object (the hash table's backward shift
 * leaves no dead slots behind), and each closed frame says 64 made. */
static void test_gpu_ledger_churn(void)
{
    gpu_ledger_reset();
    enum { OBJECTS = 64, ROUNDS = 200, BYTES = 1000 };
    static Uint8 fake[OBJECTS];
    bool clean = true, found = true, frames = true;
    for (int round = 0; round < ROUNDS; round++) {
        for (int i = 0; i < OBJECTS; i++) {
            const GpuKind kind = i % 4 == 0 ? GPU_KIND_TRANSFER : GPU_KIND_BUFFER;
            found = found && gpu_ledger_note_create(kind, "test.churn", BYTES, &fake[(i * 7 + round) % OBJECTS]);
        }
        for (int i = 0; i < OBJECTS; i++) {
            const int at = (i * 13 + round * 5) % OBJECTS;   /* another order: 13 and 64 share no factor */
            const int made = ((at - round) % OBJECTS + OBJECTS) * 55 % OBJECTS;   /* 55 = 7's inverse mod 64: the i that made it */
            found = found && gpu_ledger_note_release(made % 4 == 0 ? GPU_KIND_TRANSFER : GPU_KIND_BUFFER, &fake[at]);
        }
        gpu_ledger_frame_end();
        GpuLedgerTotals t;
        gpu_ledger_totals(&t);
        clean = clean && t.count == 0 && t.bytes == 0 && t.untracked == 0 && t.bad_releases == 0;
        frames = frames && t.frame_created == OBJECTS && t.frame_released == OBJECTS && t.frame_created_bytes == OBJECTS * BYTES;
    }
    CHECK(found && clean && frames);
    GpuLedgerTotals t;
    gpu_ledger_totals(&t);
    CHECK(t.created == OBJECTS * ROUNDS && t.released == OBJECTS * ROUNDS && t.peak_bytes == OBJECTS * BYTES);
    CHECK(gpu_ledger_tag_count() == 1 && gpu_ledger_report_leaks() == 0);
    /* A frame that makes nothing reads 0: what a steady game loop must show. */
    gpu_ledger_frame_end();
    gpu_ledger_totals(&t);
    CHECK(t.frame_created == 0 && t.frame_released == 0);
    gpu_ledger_reset();
}

/* The heap counter (core/heapcount.h): installed here as main installs it,
 * a frame's allocations counted, frees balance the blocks alive. */
static void test_heapcount(void)
{
    if (!heapcount_installed()) return;   /* SDL refused: nothing to check */
    heapcount_frame_end();
    const Sint64 live = heapcount_live();
    void *a = SDL_malloc(16), *b = SDL_calloc(4, 4), *c = SDL_realloc(NULL, 8);
    c = SDL_realloc(c, 32);   /* a reallocation: traffic, not a new block */
    heapcount_frame_end();
    CHECK(heapcount_last_frame() == 4);
    CHECK(heapcount_live() == live + 3);
    SDL_free(a);
    SDL_free(b);
    SDL_free(c);
    SDL_free(NULL);   /* not a block */
    heapcount_frame_end();
    CHECK(heapcount_last_frame() == 0 && heapcount_live() == live);
    CHECK(heapcount_rss_bytes() > 0);   /* Linux: /proc/self/statm */
}

static int by_value_then_index(const void *a, const void *b)
{
    const int *x = a, *y = b;   /* pairs: value, index */
    if (x[0] != y[0]) return x[0] < y[0] ? -1 : 1;
    return (x[1] > y[1]) - (x[1] < y[1]);
}

/* sort_array (core/sort.h): the order qsort's rule asks for, any size, no allocation. */
static void test_sort(void)
{
    static int pairs[500][2];
    for (int n = 0; n <= 500; n += 7) {
        for (int i = 0; i < n; i++) {
            pairs[i][0] = (int)(hash_mix_u32((Uint32)(i * 31 + n)) % 50u);
            pairs[i][1] = i;
        }
        heapcount_frame_end();
        sort_array(pairs, (size_t)n, sizeof pairs[0], by_value_then_index);
        heapcount_frame_end();
        CHECK(heapcount_last_frame() == 0);
        for (int i = 1; i < n; i++) CHECK(by_value_then_index(pairs[i - 1], pairs[i]) < 0);
    }
    /* Elements bigger than the swap buffer (64 bytes) move whole. */
    typedef struct Big { int key; char fill[100]; int check; } Big;
    static Big big[40];
    for (int i = 0; i < 40; i++) big[i] = (Big){ .key = (i * 17) % 40, .check = (i * 17) % 40 * 3 };
    sort_array(big, 40, sizeof big[0], by_value_then_index);   /* compares 'key' then the first fill bytes (0) */
    for (int i = 0; i < 40; i++) CHECK(big[i].key == i && big[i].check == i * 3);
}

/* The kept transfer buffer's size (render/gpu_staging.h). */
static void test_staging_size(void)
{
    CHECK(gpu_staging_size_for(0, 100) == GPU_STAGING_MIN);
    CHECK(gpu_staging_size_for(GPU_STAGING_MIN, 100) == GPU_STAGING_MIN);         /* fits: kept */
    CHECK(gpu_staging_size_for(GPU_STAGING_MIN, 100000) == 128 * 1024);          /* grows to a power of two */
    CHECK(gpu_staging_size_for(0, GPU_STAGING_KEEP_MAX) == GPU_STAGING_KEEP_MAX);
    CHECK(gpu_staging_size_for(GPU_STAGING_KEEP_MAX, GPU_STAGING_KEEP_MAX + 1) == 0);   /* too big: its own */
    GpuStaging none = { 0 };
    SDL_GPUTransferBuffer *tb = (SDL_GPUTransferBuffer *)&none;
    CHECK(gpu_staging_begin(&none, 64, &tb) == NULL && tb == NULL);   /* no device: nothing */
    gpu_staging_release(&none);
}

/* The benchmark's memory line, and the soak's verdict (core/bench.h). */
static void test_bench_memory(void)
{
    static BenchStats s;
    for (int i = 0; i < 10; i++) {
        const BenchFrame f = { .frame_ms = 2.0, .gpu_created = i == 4 ? 3u : 0u, .heap_allocs = i < 5 ? 1u : 0u };
        bench_stats_add(&s, &f, 0, 0);
    }
    CHECK(s.gpu_created_sum == 3 && s.gpu_created_max == 3 && s.gpu_churn_frames == 1 && s.heap_allocs_sum == 5);
    GpuLedgerTotals t = { 0 };
    t.bytes = 3u * 1024u * 1024u;
    t.live[GPU_KIND_BUFFER] = 2;
    t.live[GPU_KIND_TEXTURE] = 5;
    t.peak_bytes = 4u * 1024u * 1024u;
    char line[320];
    bench_format_memory(&s, &t, line, sizeof line);
    CHECK(SDL_strstr(line, "gpu memory: 3.0 MB in 2 buffers / 5 textures") != NULL && SDL_strstr(line, "peak 4.0 MB") != NULL);
    CHECK(SDL_strstr(line, "created a frame: avg 0.30 max 3 (1 frames)") != NULL && SDL_strstr(line, "heap allocations a frame: avg 0.50 max 1") != NULL);

    /* Five samples, flat: STABLE. */
    BenchSoakSample x[6];
    for (int i = 0; i < 6; i++) {
        x[i] = (BenchSoakSample){ .seconds = 30.0 * (i + 1), .gpu_bytes = 100u << 20, .gpu_objects = 50, .frames = 1000,
                                  .rss_bytes = 200u << 20, .heap_live = 4000 };
    }
    char why[512];
    CHECK(bench_soak_verdict(x, 6, why, sizeof why) == BENCH_SOAK_STABLE);
    CHECK(SDL_strstr(why, "gpu +0.00 MB, +0 objects") != NULL);
    CHECK(bench_soak_verdict(x, 1, why, sizeof why) == BENCH_SOAK_TOO_SHORT);
    /* A spike in the RSS that comes back down is not growth (the least of the last third counts). */
    x[4].rss_bytes = 400u << 20;
    CHECK(bench_soak_verdict(x, 6, why, sizeof why) == BENCH_SOAK_STABLE);
    /* GPU bytes that keep growing: GROWING, said in words. */
    for (int i = 0; i < 6; i++) x[i].gpu_bytes = (100u + 2u * (Uint64)i) << 20;
    CHECK(bench_soak_verdict(x, 6, why, sizeof why) == BENCH_SOAK_GROWING);
    CHECK(SDL_strstr(why, "gpu +10.00 MB") != NULL && SDL_strstr(why, "(GROWING)") != NULL);
    CHECK(SDL_strcmp(bench_soak_verdict_name(BENCH_SOAK_GROWING), "GROWING") == 0);
    /* Flat again, but GPU objects made in every steady frame: CHURNING. The first interval does not count. */
    for (int i = 0; i < 6; i++) x[i].gpu_bytes = 100u << 20;
    x[0].churn_frames = 1000;
    CHECK(bench_soak_verdict(x, 6, why, sizeof why) == BENCH_SOAK_STABLE);
    for (int i = 1; i < 6; i++) x[i].churn_frames = x[i].gpu_created = 1000;
    CHECK(bench_soak_verdict(x, 6, why, sizeof why) == BENCH_SOAK_CHURNING);
    CHECK(SDL_strstr(why, "made in 5000 of 5000 steady frames") != NULL);
    bench_soak_format(&x[1], line, sizeof line);
    CHECK(SDL_strstr(line, "1:00 | gpu 100.0 MB in 50 objects, 1000 made | rss 200.0 MB") != NULL);
}

int main(void)
{
    heapcount_install();   /* as main.c does: before the tests allocate */
    printf("test_perf\n");
    test_pacing_schedule();
    test_pacing_plan();
    test_pacing_settings();
    test_perf_summary();
    test_gpu_ledger();
    test_gpu_ledger_churn();
    test_heapcount();
    test_sort();
    test_staging_size();
    test_bench_memory();
    return test_finish();
}
