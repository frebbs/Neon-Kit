/* =============================================================================
 * tests/test_rewards.c: M8's rewards and M7's craft: capsules and the capsule
 * weapons, the five specials and their three slots, CHOOSE 1 OF 3, Elites,
 * and the three craft with their unlocks (game/world_rewards.c,
 * world_specials.c, world_upgrades.c, ship.c)
 * ============================================================================= */

#include "test_common.h"
#include "game/demo_bot.h"
#include "game/grove.h"
#include "game/tuning.h"
#include "game/world_internal.h"
#include "systems/save.h"

static World w;
static Input in;

/* Playing on 'wave' with no Coil on the field, the field empty and no
 * creature coming by itself, so each test places exactly what it needs. */
static void playing_on(Uint64 seed, int wave)
{
    tuning_reset(&tune);   /* (some tests change a chance to make a roll certain) */
    start_game(&w, seed, DIFFICULTY_NORMAL);
    SDL_memset(&in, 0, sizeof in);
    world_cheat_set_infinite_lives(&w, true);
    while (w.wave < wave) world_cheat_skip_wave(&w);
    for (int t = 0; t < 600 && (w.phase != PHASE_PLAYING || coil_segments_alive(&w.coils) == 0); t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
    w.coils.steps_per_second = 0.0f;
    w.spawn_next = w.spawn_count;   /* no more Coils of this wave */
    w.moth_timer = w.sower_timer = w.wisp_timer = w.weaver_timer = 1.0e6f;
    w.blight_timer = 1.0e6f;
    grid_clear(&w.grid);
}

static void run(int ticks)
{
    for (int t = 0; t < ticks; t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
}

static int seconds(float s)
{
    return (int)(s * (float)GAME_TICK_RATE) + 1;
}

/* One tick with USE freshly pressed. */
static void press_use(void)
{
    fake_input(&in, false, 0.0f);
    in.down[ACTION_USE] = in.pressed[ACTION_USE] = true;
    world_update(&w, &in, GAME_TICK_DT);
    in.down[ACTION_USE] = in.pressed[ACTION_USE] = false;
}

static int capsules_active(void)
{
    int n = 0;
    for (int i = 0; i < CAPSULE_MAX; i++) n += w.rewards.capsules[i].active;
    return n;
}

/* The one Coil left on the field after playing_on (its head's segment index). */
static int head_index(void)
{
    for (int k = 0; k < COIL_MAX; k++) {
        if (w.coils.coils[k].active) return w.coils.coils[k].first;
    }
    return -1;
}

/* Carries the head of the Coil left on the field to cell (col, row), where
 * it stays (the Coils are held still), so a test can put it next to
 * something. */
static void head_to(int col, int row)
{
    CoilSegment *h = &w.coils.segs[head_index()];
    h->col = h->prev_col = col;
    h->row = h->prev_row = row;
}

/* A shot creature drops a capsule by its kind's chance; an Elite always does. */
static void test_capsule_drops(void)
{
    playing_on(301, 3);
    tune.capsule_chance[CREATURE_SOWER] = 0.0f;
    CHECK(sower_spawn_now(&w));
    CHECK(creatures_shot(&w, w.critters.sowers[0].pos) && capsules_active() == 0);
    tune.capsule_chance[CREATURE_SOWER] = 1.0f;
    CHECK(sower_spawn_now(&w));
    Vec2 at = w.critters.sowers[0].pos;
    CHECK(creatures_shot(&w, at) && capsules_active() == 1 && saw_event(&w, EVT_CAPSULE_DROPPED, -1));
    CHECK(w.rewards.capsules[0].pos.y == at.y && w.rewards.capsules[0].kind < CAPSULE_KIND_COUNT);
    /* A special capsule already knows which special it holds. */
    CHECK(rewards_drop_capsule(&w, vec2(100.0f, 100.0f), CAPSULE_SPECIAL));
    CHECK(w.rewards.capsules[1].special > SPECIAL_NONE && w.rewards.capsules[1].special < SPECIAL_COUNT);
    /* The pool is fixed: when it is full, a drop is refused, not written past the end. */
    for (int i = 0; i < CAPSULE_MAX + 2; i++) rewards_drop_capsule(&w, vec2(200.0f, 100.0f), CAPSULE_RAPID);
    CHECK(capsules_active() == CAPSULE_MAX && !rewards_drop_capsule(&w, vec2(200.0f, 100.0f), CAPSULE_RAPID));
    tuning_reset(&tune);
}

/* A capsule sinks to the free row above the bottom, lies there for
 * capsule_ground_time and fades; the Pruner takes one by touch. */
static void test_capsule_falls(void)
{
    playing_on(302, 2);
    const float rest = (float)GAME_HEIGHT - GRID_CELL * 1.5f;
    grid_set(&w.grid, 5, 10, CELL_CRYSTAL);                       /* in its way: it sinks through */
    CHECK(rewards_drop_capsule(&w, vec2(grid_cell_center(5, 0).x, 100.0f), CAPSULE_RAPID));
    const Capsule *c = &w.rewards.capsules[0];
    run(30);
    CHECK(c->pos.y > 100.0f && c->pos.y < rest && c->ground_time == 0.0f);
    run(seconds((rest - 100.0f) / tune.capsule_fall_speed));
    CHECK(c->active && c->pos.y == rest && c->ground_time > 0.0f && w.rewards.weapon == WEAPON_NONE);
    run(seconds(tune.capsule_ground_time));
    CHECK(!c->active);                                             /* nobody came */
    /* One dropped above the Pruner is taken when it comes within reach. */
    int score = w.score;
    CHECK(rewards_drop_capsule(&w, vec2(w.pruner.pos.x, w.pruner.pos.y - 300.0f), CAPSULE_SPREAD));
    bool taken = false;
    for (int t = 0; t < seconds(300.0f / tune.capsule_fall_speed) && !taken; t++) {
        run(1);
        taken = saw_event(&w, EVT_CAPSULE_TAKEN, CAPSULE_SPREAD);
    }
    CHECK(taken && capsules_active() == 0 && w.rewards.weapon == WEAPON_SPREAD && w.rewards.weapon_level == 1);
    CHECK(w.score >= score + tune.score_capsule);
}

/* A weapon levels up with the same capsule (to 3), starts again at 1 with
 * another, runs out after weapon_time, and loses a level with a life. */
static void test_weapon_levels(void)
{
    playing_on(303, 2);
    rewards_take(&w, CAPSULE_RAPID, SPECIAL_NONE);
    CHECK(w.rewards.weapon == WEAPON_RAPID && w.rewards.weapon_level == 1 && w.rewards.weapon_time == tune.weapon_time);
    run(60);
    CHECK(w.rewards.weapon_time < tune.weapon_time);
    for (int i = 0; i < 4; i++) rewards_take(&w, CAPSULE_RAPID, SPECIAL_NONE);
    CHECK(w.rewards.weapon_level == WEAPON_LEVEL_MAX && w.rewards.weapon_time == tune.weapon_time);   /* never past 3; the clock refilled */
    rewards_take(&w, CAPSULE_LANCE, SPECIAL_NONE);
    CHECK(w.rewards.weapon == WEAPON_LANCE && w.rewards.weapon_level == 1);
    /* Losing a life costs tune.weapon_death_levels. */
    rewards_take(&w, CAPSULE_LANCE, SPECIAL_NONE);
    world_kill_pruner(&w);
    CHECK(w.rewards.weapon_level == SDL_max(2 - tune.weapon_death_levels, 0));
    /* It runs out (only while a wave is played). */
    playing_on(304, 2);
    rewards_take(&w, CAPSULE_SPREAD, SPECIAL_NONE);
    bool ended = false;
    for (int t = 0; t < seconds(tune.weapon_time) + 5 && !ended; t++) {
        run(1);
        ended = saw_event(&w, EVT_WEAPON_CHANGED, 0);
    }
    run(1);   /* (the Pruner's numbers are written at the START of a tick) */
    CHECK(ended && w.rewards.weapon == WEAPON_NONE && w.pruner.stats.fan == 1);
}

/* RAPID: more and faster shots. SPREAD: a fan whose side shots don't count
 * against the limit, nor as misses. LANCE+: fewer crystals, a wider beam. */
static void test_weapon_effects(void)
{
    playing_on(305, 2);
    run(1);
    const int base_shots = w.pruner.stats.shots;
    const float base_speed = w.pruner.stats.shot_speed;
    CHECK(base_shots == tune.pruner_shots && base_speed == tune.shot_speed && w.pruner.stats.fan == 1);
    for (int level = 0; level < WEAPON_LEVEL_MAX; level++) {
        rewards_take(&w, CAPSULE_RAPID, SPECIAL_NONE);
        run(1);
        CHECK(w.pruner.stats.shots == base_shots + tune.rapid_extra_shots[level]);
        CHECK(w.pruner.stats.shot_speed == base_speed * tune.rapid_shot_speed[level]);
    }
    /* SPREAD level 1: one press of FIRE sends the whole fan. */
    playing_on(306, 2);
    rewards_take(&w, CAPSULE_SPREAD, SPECIAL_NONE);
    fake_input(&in, true, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(pruner_shots_active(&w.pruner) == tune.spread_shots[0] && pruner_shots_straight(&w.pruner) == 1);
    int left = 0, right = 0;
    for (int i = 0; i < PRUNER_SHOT_MAX; i++) {
        const Shot *s = &w.pruner.shots[i];
        if (!s->active || !s->side) continue;
        left  += s->dir.x < 0.0f;
        right += s->dir.x > 0.0f;
        CHECK(s->dir.y < 0.0f && SDL_fabsf(vec2_length(s->dir) - 1.0f) < 0.001f);   /* up, and length 1 */
    }
    CHECK(left == right && left == (tune.spread_shots[0] - 1) / 2);
    /* On an empty field the straight shot is a miss; the side shots are not. */
    int misses = 0;
    for (int t = 0; t < 120; t++) {
        run(1);
        misses += saw_event(&w, EVT_SHOT_MISSED, -1);
    }
    CHECK(misses == 1 && pruner_shots_active(&w.pruner) == 0 && w.wave_misses == 1);
    /* LANCE+. */
    playing_on(307, 2);
    CHECK(world_lance_need(&w) == tune.lance_crystals && world_lance_half_width(&w) == tune.lance_half_width);
    for (int level = 0; level < WEAPON_LEVEL_MAX; level++) {
        rewards_take(&w, CAPSULE_LANCE, SPECIAL_NONE);
        CHECK(world_lance_need(&w) == SDL_max(1, (int)((float)tune.lance_crystals * tune.lance_plus_charge[level] + 0.5f)));
        CHECK(world_lance_half_width(&w) == tune.lance_half_width * tune.lance_plus_width[level]);
    }
    CHECK(world_lance_need(&w) < tune.lance_crystals);
}

/* Three slots; a special capsule with the rack full scores instead; USE
 * fires slot 1 and the others move up. */
static void test_special_slots(void)
{
    playing_on(308, 2);
    press_use();                                                   /* nothing to use: nothing happens */
    CHECK(!saw_event(&w, EVT_SPECIAL_USED, -1));
    rewards_take(&w, CAPSULE_SPECIAL, SPECIAL_STASIS);
    rewards_take(&w, CAPSULE_SPECIAL, SPECIAL_MINE);
    rewards_take(&w, CAPSULE_SPECIAL, SPECIAL_DRONE);
    CHECK(w.rewards.slots[0] == SPECIAL_STASIS && w.rewards.slots[1] == SPECIAL_MINE && w.rewards.slots[2] == SPECIAL_DRONE);
    int score = w.score;
    rewards_take(&w, CAPSULE_SPECIAL, SPECIAL_BURST);              /* a fourth */
    CHECK(w.rewards.slots[2] == SPECIAL_DRONE && !specials_gain(&w, SPECIAL_BURST));
    CHECK(w.score >= score + tune.score_capsule + tune.score_capsule_spare && saw_event(&w, EVT_SPECIAL_GAINED, SPECIAL_NONE));
    press_use();
    CHECK(saw_event(&w, EVT_SPECIAL_USED, SPECIAL_STASIS) && w.rewards.stasis > 0.0f);
    CHECK(w.rewards.slots[0] == SPECIAL_MINE && w.rewards.slots[1] == SPECIAL_DRONE && w.rewards.slots[2] == SPECIAL_NONE);
    press_use();
    CHECK(w.rewards.mines[0].active && w.rewards.mines[0].pos.x == w.pruner.pos.x && w.rewards.slots[0] == SPECIAL_DRONE);
    press_use();
    CHECK(w.rewards.drone_time > 0.0f && w.rewards.slots[0] == SPECIAL_NONE);
    CHECK(input_action_rebindable(ACTION_USE) && input_default_key(ACTION_USE, 0) == SDL_SCANCODE_E);
}

/* PRUNE WAVE clears the root zone, and only the root zone. */
static void test_prune_wave(void)
{
    playing_on(309, 2);
    const int root = grid_root_row();
    for (int col = 2; col < 20; col += 2) grid_set(&w.grid, col, root + 1, CELL_CRYSTAL);
    grid_set(&w.grid, 30, root, CELL_LUMEN);
    grid_set(&w.grid, 10, root - 3, CELL_CRYSTAL);                 /* above the root zone: stays */
    w.grid.blight[root + 1][2] = true;
    CHECK(grid_count_crystals(&w.grid, root, GRID_ROWS - 1) == 10);
    specials_gain(&w, SPECIAL_PRUNE);
    int score = w.score;
    press_use();
    CHECK(grid_count_crystals(&w.grid, root, GRID_ROWS - 1) == 0 && grid_has_crystal(&w.grid, 10, root - 3));
    CHECK(!w.grid.blight[root + 1][2] && w.score > score && w.rewards.prune_flash > 0.0f);
}

/* SEED MINE: a Coil head that touches it loses its first mine_segments
 * segments (no crystals left); a mine nobody touches withers. */
static void test_seed_mine(void)
{
    playing_on(310, 2);
    int head = head_index();
    int alive = coil_segments_alive(&w.coils);
    CHECK(head >= 0 && alive > tune.mine_segments);
    w.rewards.mines[0] = (SeedMine){ .active = true, .pos = coil_segment_pos(&w.coils, head, coil_of(&w.coils, head)->progress), .life = tune.mine_life };
    w.rewards.mines[1] = (SeedMine){ .active = true, .pos = vec2(1800.0f, 1000.0f), .life = tune.mine_life };   /* far from any head */
    run(1);
    CHECK(saw_event(&w, EVT_MINE_TRIPPED, tune.mine_segments) && !w.rewards.mines[0].active);
    CHECK(coil_segments_alive(&w.coils) == alive - tune.mine_segments);
    CHECK(grid_count_crystals(&w.grid, 0, GRID_ROWS - 1) == 0);    /* cleanly: nothing grows where they were */
    CHECK(w.rewards.mines[1].active);
    run(seconds(tune.mine_life) + 30);   /* (and the hit-stop of the heads that went) */
    CHECK(!w.rewards.mines[1].active);
}

/* STASIS: no Coil moves for stasis_time; then they go on. */
static void test_stasis(void)
{
    playing_on(311, 2);
    w.coils.steps_per_second = 6.0f;
    run(30);
    int head = head_index();
    Vec2 before = coil_segment_pos(&w.coils, head, coil_of(&w.coils, head)->progress);
    specials_gain(&w, SPECIAL_STASIS);
    press_use();
    run(seconds(tune.stasis_time) - 10);
    Vec2 held = coil_segment_pos(&w.coils, head, coil_of(&w.coils, head)->progress);
    CHECK(held.x == before.x && held.y == before.y && w.rewards.stasis > 0.0f);
    run(60);
    Vec2 after = coil_segment_pos(&w.coils, head, coil_of(&w.coils, head)->progress);
    CHECK(w.rewards.stasis == 0.0f && (after.x != before.x || after.y != before.y));
}

/* LUMEN BURST: segments and creatures near the Pruner go, crystals near it
 * are damaged; things out of reach are untouched. */
static void test_lumen_burst(void)
{
    playing_on(312, 3);
    int col, row;
    CHECK(grid_cell_at(w.pruner.pos, &col, &row));
    head_to(col, row - 3);                                         /* the Coil's head, three cells above the Pruner */
    grid_set(&w.grid, col + 3, row - 2, CELL_CRYSTAL);             /* near */
    const int far_col = 1;                                         /* (the Pruner starts in the middle) */
    grid_set(&w.grid, far_col, row - 2, CELL_CRYSTAL);             /* far */
    CHECK(sower_spawn_now(&w));
    w.critters.sowers[0].pos = vec2(w.pruner.pos.x + 60.0f, critter_band_bottom());   /* in reach (the root zone is lower than the burst is wide) */
    CHECK(critter_band_bottom() > w.pruner.pos.y - tune.burst_radius * 0.9f);
    int alive = coil_segments_alive(&w.coils);
    specials_gain(&w, SPECIAL_BURST);
    press_use();
    CHECK(saw_event(&w, EVT_SPECIAL_USED, SPECIAL_BURST) && coil_segments_alive(&w.coils) < alive);
    CHECK(sower_count(&w.critters) == 0);
    int full = grid_full_hp(CELL_CRYSTAL);
    CHECK(!grid_has_crystal(&w.grid, col + 3, row - 2) || w.grid.hp[row - 2][col + 3] == full - tune.burst_crystal_damage);
    CHECK(w.grid.hp[row - 2][far_col] == full && w.rewards.burst_flash > 0.0f);
}

/* GUARDIAN: the drone orbits the Pruner, destroys what it touches, and
 * its time runs out. */
static void test_drone(void)
{
    playing_on(313, 3);
    specials_gain(&w, SPECIAL_DRONE);
    press_use();
    /* A seed in the cell the drone passes straight to the Pruner's right. */
    int col, row;
    CHECK(grid_cell_at(vec2(w.pruner.pos.x + tune.drone_radius, w.pruner.pos.y), &col, &row));
    w.critters.seeds[0] = (Seed){ .active = true, .col = col, .row = row, .timer = 1.0e6f };
    bool on_orbit = true;
    for (int t = 0; t < seconds(2.0f * SDL_PI_F / tune.drone_spin); t++) {   /* once round */
        run(1);
        Vec2 d = vec2_sub(w.rewards.drone_pos, w.pruner.pos);
        on_orbit = on_orbit && SDL_fabsf(vec2_length(d) - tune.drone_radius) < 0.5f;
    }
    CHECK(on_orbit && !w.critters.seeds[0].active);
    /* It destroys a Coil segment it touches too. */
    int alive = coil_segments_alive(&w.coils);
    CHECK(grid_cell_at(vec2(w.pruner.pos.x, w.pruner.pos.y - tune.drone_radius), &col, &row));
    head_to(col, row);                                             /* the head, in the cell the orbit's top passes through */
    run(seconds(2.0f * SDL_PI_F / tune.drone_spin));
    CHECK(coil_segments_alive(&w.coils) < alive);
    run(seconds(tune.drone_time));
    CHECK(w.rewards.drone_time <= 0.0f);
}

/* A game on its first guardian wave with the Wyrm gone and the Harvest Run
 * ended: the tick after, the choice opens. */
static void to_upgrade_choice(Uint64 seed)
{
    tuning_reset(&tune);
    start_game(&w, seed, DIFFICULTY_NORMAL);
    SDL_memset(&in, 0, sizeof in);
    world_cheat_to_guardian(&w);
    world_cheat_clear_wave(&w);        /* the Wyrm, gone */
    run(3);
    world_cheat_clear_wave(&w);        /* in a Harvest Run: ends it */
    run(1);
}

/* After the Harvest Run: three different upgrades; left / right moves the
 * cursor, FIRE takes one (not in the first moments), then the next wave. */
static void test_upgrade_choice(void)
{
    to_upgrade_choice(320);
    const Rewards *rw = &w.rewards;
    CHECK(w.phase == PHASE_UPGRADE && rw->offer_count == UPGRADE_OFFER && saw_event(&w, EVT_UPGRADE_OFFERED, UPGRADE_OFFER));
    CHECK(rw->offer[0] != rw->offer[1] && rw->offer[1] != rw->offer[2] && rw->offer[0] != rw->offer[2]);
    for (int i = 0; i < UPGRADE_OFFER; i++) CHECK(rw->offer[i] < UPGRADE_COUNT);
    fake_input(&in, true, 0.0f);       /* too early: FIRE is still held from the run */
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_UPGRADE);
    int pick = rw->offer_pick;
    fake_input(&in, false, 1.0f);      /* right: one card on, however long it is held */
    world_update(&w, &in, GAME_TICK_DT);
    fake_input(&in, false, 1.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(rw->offer_pick == (pick + 1) % UPGRADE_OFFER);
    run(seconds(tune.upgrade_input_delay));
    CHECK(w.phase == PHASE_UPGRADE && w.wave == tune.wyrm_every);   /* it waits */
    UpgradeType chosen = (UpgradeType)rw->offer[rw->offer_pick];
    int lives = w.lives;
    fake_input(&in, true, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == tune.wyrm_every + 1 && rw->upgrades[chosen] == 1);
    CHECK(saw_event(&w, EVT_UPGRADE_CHOSEN, (int)chosen));
    CHECK(w.lives == lives + (chosen == UPGRADE_LIFE ? 1 : 0));
    /* Nobody chooses: after upgrade_choice_time the card under the cursor is taken. */
    to_upgrade_choice(321);
    chosen = (UpgradeType)rw->offer[rw->offer_pick];
    run(seconds(tune.upgrade_choice_time));
    CHECK(w.phase != PHASE_UPGRADE && w.wave == tune.wyrm_every + 1 && rw->upgrades[chosen] == 1);
    /* Everything at its highest level: nothing to offer, straight on. */
    to_upgrade_choice(322);
    CHECK(w.phase == PHASE_UPGRADE);
    for (int t = 0; t < UPGRADE_COUNT; t++) w.rewards.upgrades[t] = (Uint8)tune.upgrade_max[t];
    upgrades_after_guardian(&w);
    CHECK(w.phase == PHASE_WAVE_INTRO);
    /* The demo bot takes a card by itself (the same one every time). */
    to_upgrade_choice(323);
    for (int t = 0; t < 600 && w.phase == PHASE_UPGRADE; t++) {
        demo_bot_input(&w, &in, (Uint64)t);
        world_update(&w, &in, GAME_TICK_DT);
    }
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == tune.wyrm_every + 1);
}

/* What each upgrade changes, one level at a time. */
static void test_upgrade_effects(void)
{
    playing_on(324, 2);
    run(1);
    const PrunerStats base = w.pruner.stats;
    Uint8 *up = w.rewards.upgrades;
    up[UPGRADE_SHOT] = 1;
    up[UPGRADE_SHOT_SPEED] = 2;
    up[UPGRADE_SPEED] = 1;
    up[UPGRADE_DASH] = 1;
    run(1);
    CHECK(w.pruner.stats.shots == base.shots + (int)(tune.upgrade_step[UPGRADE_SHOT] + 0.5f));
    CHECK(w.pruner.stats.shot_speed == base.shot_speed * (1.0f + 2.0f * tune.upgrade_step[UPGRADE_SHOT_SPEED]));
    CHECK(w.pruner.stats.speed == base.speed * (1.0f + tune.upgrade_step[UPGRADE_SPEED]));
    CHECK(w.pruner.stats.dash_cooldown == base.dash_cooldown * (1.0f - tune.upgrade_step[UPGRADE_DASH]));
    CHECK(world_lance_need(&w) == tune.lance_crystals && world_combo_window(&w) == tune.combo_window);
    up[UPGRADE_LANCE] = 2;
    up[UPGRADE_COMBO] = 1;
    up[UPGRADE_LUMENS] = 2;
    up[UPGRADE_CAPSULES] = 1;
    CHECK(world_lance_need(&w) == (int)((float)tune.lance_crystals * (1.0f - 2.0f * tune.upgrade_step[UPGRADE_LANCE]) + 0.5f));
    CHECK(world_combo_window(&w) == tune.combo_window + tune.upgrade_step[UPGRADE_COMBO]);
    CHECK(world_lumen_score(&w) == (int)((float)tune.score_lumen * (1.0f + 2.0f * tune.upgrade_step[UPGRADE_LUMENS]) + 0.5f));
    CHECK(world_run_lumen_score(&w) > tune.harvest_run_score);
    CHECK(rewards_capsule_ground_time(&w) == tune.capsule_ground_time * (1.0f + tune.upgrade_step[UPGRADE_CAPSULES]));
    rewards_take(&w, CAPSULE_RAPID, SPECIAL_NONE);
    CHECK(w.rewards.weapon_time == tune.weapon_time * (1.0f + tune.upgrade_step[UPGRADE_CAPSULES]));
    /* An extra life is given at once, never past lives_max. */
    int lives = w.lives;
    upgrades_take(&w, UPGRADE_LIFE);
    CHECK(w.lives == SDL_min(lives + 1, tune.lives_max) && saw_event(&w, EVT_EXTRA_LIFE, -1));
    w.lives = tune.lives_max;
    upgrades_take(&w, UPGRADE_LIFE);
    CHECK(w.lives == tune.lives_max);
    /* A new game starts with none. */
    start_game(&w, 325, DIFFICULTY_NORMAL);
    for (int t = 0; t < UPGRADE_COUNT; t++) CHECK(w.rewards.upgrades[t] == 0);
}

/* Elites: none before elite_first_wave; one takes elite_hits shots, is
 * worth elite_score times the points and always drops a capsule. */
static void test_elites(void)
{
    playing_on(330, SDL_max(tune.elite_first_wave - 1, 1));
    tune.elite_chance = 1.0f;
    if (tune.elite_first_wave > 1) {
        CHECK(sower_spawn_now(&w) && !w.critters.sowers[0].elite);   /* too early, even at a chance of 1 */
        creatures_spawn_moth(&w);
        CHECK(!w.moths.moths[0].elite);
    }
    playing_on(331, tune.elite_first_wave);
    tune.elite_chance = 0.0f;
    CHECK(sower_spawn_now(&w) && !w.critters.sowers[0].elite);
    w.critters.sowers[0].alive = false;
    tune.elite_chance = 1.0f;
    tune.capsule_chance[CREATURE_SOWER] = 0.0f;                    /* an Elite drops one anyway */
    CHECK(sower_spawn_now(&w) && saw_event(&w, EVT_ELITE_ARRIVED, -1));
    Sower *o = &w.critters.sowers[0];
    CHECK(o->elite && o->hp == tune.elite_hits);
    for (int hit = 1; hit < tune.elite_hits; hit++) {
        CHECK(creatures_shot(&w, o->pos) && o->alive && o->hp == tune.elite_hits - hit);
    }
    CHECK(saw_event(&w, EVT_ELITE_HIT, 1));
    /* It is bigger: a shot that would miss an ordinary Sower reaches it. */
    Vec2 edge = vec2(o->pos.x + tune.sower_hit_radius * (1.0f + tune.elite_scale) * 0.5f, o->pos.y);
    CHECK(sower_at(&w.critters, edge, tune.sower_hit_radius) == 0);
    CHECK(creatures_shot(&w, edge) && !o->alive);                  /* its last hit */
    CHECK(saw_event(&w, EVT_SOWER_SHOT, (int)((float)tune.score_sower * tune.elite_score + 0.5f)));
    CHECK(saw_event(&w, EVT_ELITE_KILLED, -1) && capsules_active() == 1);
    /* The other three kinds can be Elites too (the dev cheat forces one). */
    playing_on(332, 1);
    w.rewards.force_elite = true;
    creatures_spawn_moth(&w);
    CHECK(w.moths.moths[0].elite && w.moths.moths[0].hp == tune.elite_hits && !w.rewards.force_elite);
    CHECK(creatures_shot(&w, w.moths.moths[0].pos) && w.moths.moths[0].alive);
    w.rewards.force_elite = true;
    CHECK(wisp_spawn_now(&w) && w.critters.wisps[0].elite);
    /* The lance destroys an Elite at once. */
    wisps_lance(&w, w.critters.wisps[0].pos.x, 10.0f, (float)GAME_HEIGHT);
    CHECK(wisp_count(&w.critters) == 0);
    tuning_reset(&tune);
}

/* The three craft: their numbers reach the Pruner; a craft opened only by
 * the cheat marks the run; the events that earn each; the save file. */
static void test_ships(void)
{
    tuning_reset(&tune);
    SDL_memset(&in, 0, sizeof in);
    for (int s = 0; s < SHIP_COUNT; s++) {
        GameSetup setup = { .mode = MODE_CLASSIC, .difficulty = DIFFICULTY_NORMAL, .seed = 340, .ship = (ShipType)s };
        world_start(&w, &setup);
        run(1);
        CHECK(w.ship == (ShipType)s && !w.cheated);
        CHECK(w.pruner.stats.speed == tune.pruner_speed * tune.ship_speed[s]);
        CHECK(w.pruner.stats.dash_cooldown == tune.dash_cooldown * tune.ship_dash_cooldown[s]);
        CHECK(w.pruner.stats.shot_speed == tune.shot_speed * tune.ship_shot_speed[s]);
        CHECK(w.pruner.stats.shots == tune.pruner_shots + tune.ship_extra_shots[s]);
        CHECK(world_pruner_hit_scale(&w) == tune.ship_hit_radius[s]);
        CHECK(ship_def((ShipType)s)->name[0] != '\0');
    }
    GameSetup cheat = { .mode = MODE_CLASSIC, .difficulty = DIFFICULTY_NORMAL, .seed = 341, .ship = SHIP_HEAVY, .cheat_ship = true };
    world_start(&w, &cheat);
    CHECK(w.cheated && !world_hiscore_counts(&w));
    GameSetup bad = { .mode = MODE_CLASSIC, .difficulty = DIFFICULTY_NORMAL, .seed = 342, .ship = (ShipType)99 };
    world_start(&w, &bad);
    CHECK(w.ship == SHIP_BALANCED);                               /* a nonsense craft: the balanced one */
    /* What earns them. */
    GameEvent run_started = { .type = EVT_HARVEST_RUN_STARTED, .wave = 5 };
    GameEvent wave = { .type = EVT_WAVE_STARTED, .wave = tune.ship_unlock_wave };
    CHECK(ship_unlocked_by(SHIP_FAST, &run_started) && !ship_unlocked_by(SHIP_HEAVY, &run_started));
    CHECK(ship_unlocked_by(SHIP_HEAVY, &wave) && !ship_unlocked_by(SHIP_FAST, &wave) && !ship_unlocked_by(SHIP_BALANCED, &wave));
    wave.wave = tune.ship_unlock_wave - 1;
    CHECK(!ship_unlocked_by(SHIP_HEAVY, &wave));
    run_started.cheated = true;
    CHECK(!ship_unlocked_by(SHIP_FAST, &run_started));             /* never from a cheated game or the demo */
    /* The choice and the unlocks survive the save file. */
    static SaveData a, b;
    static char text[4096];
    save_defaults(&a);
    CHECK(a.settings.ship == SHIP_BALANCED && !a.settings.ship_unlocked[SHIP_FAST] && !a.settings.ship_unlocked[SHIP_HEAVY]);
    a.settings.ship = SHIP_FAST;
    a.settings.ship_unlocked[SHIP_FAST] = true;
    CHECK(save_format(&a, text, sizeof text) > 0);
    save_defaults(&b);
    save_parse(&b, text);
    CHECK(b.settings.ship == SHIP_FAST && b.settings.ship_unlocked[SHIP_FAST] && !b.settings.ship_unlocked[SHIP_HEAVY]);
    save_parse(&b, "ship = 99\n");
    CHECK(b.settings.ship == SHIP_COUNT - 1);                      /* clamped */
}

/* The dev cheats for the rewards: each gift in turn, and an Elite. */
static void test_reward_cheats(void)
{
    playing_on(350, 2);
    w.cheated = false;
    world_cheat_capsule(&w);
    CHECK(w.cheated && capsules_active() == 1 && w.rewards.capsules[0].kind == CAPSULE_RAPID);
    for (int i = 1; i < CAPSULE_KIND_COUNT; i++) world_cheat_capsule(&w);
    CHECK(capsules_active() == CAPSULE_KIND_COUNT);
    world_cheat_capsule(&w);
    CHECK(w.rewards.slots[0] == SPECIAL_PRUNE);
    for (int i = 0; i < 7; i++) world_cheat_spawn_creature(&w);    /* moth .. Root Coil */
    w.moths.moths[0].alive = false;
    world_cheat_spawn_creature(&w);                                /* then an Elite moth */
    CHECK(w.moths.moths[0].alive && w.moths.moths[0].elite);
}

/* The second round of power-ups (2026-11-28): SURGES, SHIELD, ARC, PIERCE and the new drops. */
static void test_surges(void)
{
    playing_on(320, 2);
    const PrunerStats base = pruner_base_stats();
    surge_start(&w, SURGE_OVERDRIVE);
    CHECK(w.rewards.surge == SURGE_OVERDRIVE && w.rewards.surge_time >= tune.surge_time[0]);
    run(2);
    CHECK(w.pruner.stats.pierce == tune.overdrive_pierce && w.pruner.stats.shots > base.shots);
    CHECK(w.pruner.stats.fire_cooldown < base.fire_cooldown);
    const int before = w.score;
    world_add_score(&w, 100, 960.0f);
    CHECK(w.score - before >= (int)(100.0f * tune.overdrive_score * 0.5f));   /* it scores more (the difficulty also scales it) */
    run(seconds(tune.surge_time[0]) + 5);
    CHECK(w.rewards.surge == SURGE_NONE);   /* short: it ends by itself */
    /* A new surge replaces the old one. */
    surge_start(&w, SURGE_BEAM);
    surge_start(&w, SURGE_CHAIN);
    CHECK(w.rewards.surge == SURGE_CHAIN);
}

static void test_ghost_and_shield(void)
{
    playing_on(321, 2);
    int col, row;
    CHECK(grid_cell_at(w.pruner.pos, &col, &row));
    surge_start(&w, SURGE_GHOST);
    head_to(col, row);                    /* a Coil head right on the Pruner */
    run(10);
    CHECK(w.pruner.alive);                /* GHOST FORM: nothing can hurt it */
    w.rewards.surge = SURGE_NONE;
    w.pruner.invuln = 0.0f;
    shield_raise(&w);
    const int lives = w.lives;
    world_kill_pruner(&w);
    CHECK(w.pruner.alive && w.lives == lives && w.rewards.shield_time == 0.0f && w.pruner.invuln > 0.0f);
    CHECK(saw_event(&w, EVT_SHIELD_ABSORBED, -1));
    w.pruner.invuln = 0.0f;
    world_kill_pruner(&w);                /* the shield is spent: this one counts */
    CHECK(!w.pruner.alive);
}

static void test_arc_and_pierce(void)
{
    playing_on(322, 3);
    int col, row;
    CHECK(grid_cell_at(w.pruner.pos, &col, &row));
    head_to(col, row - 3);
    const int alive = coil_segments_alive(&w.coils);
    specials_gain(&w, SPECIAL_ARC);
    press_use();
    CHECK(saw_event(&w, EVT_SPECIAL_USED, SPECIAL_ARC));
    CHECK(coil_segments_alive(&w.coils) < alive && w.rewards.arc_count > 0 && w.rewards.arc_flash > 0.0f);
    rewards_take(&w, CAPSULE_PIERCE, 0);
    run(40);   /* (the hit-stop of the heads the ARC took holds the game still first) */
    CHECK(w.rewards.weapon == WEAPON_PIERCE && w.pruner.stats.pierce == tune.pierce_count[0]);
    rewards_take(&w, CAPSULE_PIERCE, 0);
    run(5);
    CHECK(w.rewards.weapon_level == 2 && w.pruner.stats.pierce == tune.pierce_count[1]);
}

static void test_more_drops(void)
{
    /* A destroyed head drops a capsule when its chance is certain... */
    playing_on(323, 2);
    tune.capsule_head_chance = 1.0f;
    CHECK(capsules_active() == 0);
    world_destroy_segment(&w, head_index(), true);
    CHECK(capsules_active() == 1 && w.rewards.drought == 0.0f);
    /* ...and with no base chance at all, a long dry spell makes it near certain. */
    playing_on(324, 2);
    tune.capsule_head_chance = 0.0f;
    tune.capsule_pity_rate = 1.0f;
    tune.capsule_pity_max = 1.0f;
    w.rewards.drought = 5.0f;
    world_destroy_segment(&w, head_index(), true);
    CHECK(capsules_active() == 1);
    /* A flawless wave pays a capsule; a wave that cost a life does not. */
    playing_on(325, 2);
    tune.capsule_clear_chance = 1.0f;
    w.wave_life_lost = false;
    world_cheat_clear_wave(&w);
    run(3);
    CHECK(w.phase == PHASE_WAVE_CLEAR && capsules_active() == 1);
    playing_on(326, 2);
    w.wave_life_lost = true;
    world_cheat_clear_wave(&w);
    run(3);
    CHECK(w.phase == PHASE_WAVE_CLEAR && capsules_active() == 0);
    /* Over many drops, all kinds show up, and the SURGE is the rare one. */
    playing_on(327, 2);
    int count[CAPSULE_KIND_COUNT] = { 0 };
    for (int i = 0; i < 4000; i++) count[rewards_roll_capsule(&w, false)]++;
    for (int k = 0; k < CAPSULE_KIND_COUNT; k++) CHECK(count[k] > 0);
    CHECK(count[CAPSULE_SURGE] < count[CAPSULE_SPECIAL] && count[CAPSULE_SURGE] < count[CAPSULE_RAPID]);
}

/* Balance guard: the demo bot, in four minutes of play, sees capsules drop often
 * (the player's complaint was "one or two in a whole game") and a surge or two. */
static void test_drop_frequency(void)
{
    int drops = 0, surges = 0, kinds[CAPSULE_KIND_COUNT] = { 0 };
    for (Uint64 seed = 1; seed <= 3; seed++) {
        tuning_reset(&tune);
        start_game(&w, seed, DIFFICULTY_NORMAL);
        SDL_memset(&in, 0, sizeof in);
        world_cheat_set_infinite_lives(&w, true);   /* so a death does not end the sample (it is not counted: the cheat only keeps the bot alive) */
        for (Uint64 tick = 0; tick < 60u * 120u; tick++) {
            demo_bot_input(&w, &in, tick);
            world_update(&w, &in, GAME_TICK_DT);
            for (int i = 0; i < w.events.count; i++) {
                const GameEvent *e = &w.events.items[i];
                if (e->type == EVT_CAPSULE_DROPPED) { drops++; kinds[e->value]++; }
                surges += e->type == EVT_SURGE_STARTED;
            }
        }
    }
    fprintf(stderr, "drops in 3 x 120 s: %d (weapons %d %d %d %d, specials %d, surges %d) surges taken %d\n", drops,
            kinds[0], kinds[1], kinds[2], kinds[3], kinds[CAPSULE_SPECIAL], kinds[CAPSULE_SURGE], surges);
    CHECK(drops >= 9);   /* at least three a two minutes */
}

/* The Mattock's unlock text says "TIDELIGHT REEF": the wave in tuning must be that grove's first. */
static void test_mattock_unlock_matches_text(void)
{
    CHECK(SDL_strstr(ship_def(SHIP_HEAVY)->unlock_text, grove_get(2)->name) != NULL);
    CHECK(grove_for_wave(tune.ship_unlock_wave) == 2 && (tune.ship_unlock_wave - 1) % tune.wyrm_every == 0);
}

/* M14 debt: a special still running when a wave ends does not carry into the next one. */
static void test_special_ends_with_wave(void)
{
    playing_on(52, 2);
    w.rewards.stasis = 9.0f;
    w.rewards.drone_time = 9.0f;
    world_cheat_skip_wave(&w);
    CHECK(w.rewards.stasis == 0.0f && w.rewards.drone_time == 0.0f);
}

int main(void)
{
    test_special_ends_with_wave();
    test_mattock_unlock_matches_text();
    test_surges();
    test_ghost_and_shield();
    test_arc_and_pierce();
    test_more_drops();
    test_drop_frequency();
    test_capsule_drops();
    test_capsule_falls();
    test_weapon_levels();
    test_weapon_effects();
    test_special_slots();
    test_prune_wave();
    test_seed_mine();
    test_stasis();
    test_lumen_burst();
    test_drone();
    test_upgrade_choice();
    test_upgrade_effects();
    test_elites();
    test_ships();
    test_reward_cheats();
    return test_finish();
}
