/* =============================================================================
 * game/tuning_list.h: the NAME, RANGE and MEANING of every gameplay number
 *
 * Part of the GAME MANIFEST (the lists a game supplies to the kit): the kit's
 * menus and HUD read their layout numbers from here too, so a game can tune
 * them. The VALUES live in data/tuning.cfg: that file
 * is the one place to change them, for every build. At build time
 * tools/bake_tuning.py reads it and writes <build>/generated/tuning_values.h,
 * which is compiled into the game, so a Release build plays exactly what
 * the file says (and players can't change it afterwards). Debug builds can
 * also re-read the file while playing: F7.
 * The kit reads it as core/tuning.h.
 *
 * Each line here is one number:
 *     TF(name, min, max, "what it means")   a float (a decimal number)
 *     TI(name, min, max, "what it means")   an int  (a whole number)
 *     TFA(name, count, min, max, "what it means", "names of the columns")
 *     TIA(...)                               the same, ONE VALUE PER TYPE:
 *         a row of 'count' numbers, e.g. one per difficulty. In the file:
 *         difficulty_lives = 5 3 3 2   (the columns are named in the comment)
 *         The code reads tune.difficulty_lives[DIFFICULTY_HARD].
 * The code reads it as tune.name. Distances are in game units (the screen
 * is 1920 x 1080), times in seconds, speeds in units per second.
 * min and max are guard rails against typos in the file (the build stops
 * with a message), not design limits.
 *
 * Adding a number: a line here AND a "name = value" line in data/tuning.cfg
 * (the build tells you if one is missing).
 *
 * HOW IT WORKS (an "X-macro"): this file has no #pragma once on purpose. It
 * is #included several times, each time with TF and TI defined differently:
 * tuning.h turns every line into a struct field, tuning.c into a row of the
 * name/range table. One list, several uses.
 * ============================================================================= */

#ifndef TSECTION
#define TSECTION(title)
#endif
#ifndef TFA
#define TFA(name, count, lo, hi, doc, cols)
#endif
#ifndef TIA
#define TIA(name, count, lo, hi, doc, cols)
#endif

TSECTION("Game flow and scoring")
TF(wave_intro_time, 0.0f, 7.2f,
   "seconds of WAVE n / GET READY before the wave starts")
TF(game_over_score_delay, 0.0f, 4.0f,
   "seconds into game over that the top-10 tables are checked (keep below game_over_input_delay)")
TF(combo_window, 0.0f, 10.0f,
   "seconds after shooting a pod in which the next one raises the combo")
TI(combo_max, 1, 99,
   "highest combo multiplier (pod and head points are multiplied by it)")
TI(wave_clear_bonus, 0, 100000,
   "points for clearing a wave, times the wave number")
TI(extra_life_every, 0, 10000000,
   "an extra life every this many points (0 = never)")
TI(lives_max, 1, 99,
   "most lives that can be held")
TF(wave_clear_time, 0.0f, 10.0f,
   "seconds of WAVE CLEARED before the next wave")
TF(game_over_input_delay, 0.0f, 10.0f,
   "seconds of GAME OVER before FIRE plays again")

TSECTION("The player and its shots")
TF(player_speed, 0.0f, 3600.0f,
   "the figure's walking speed, units per second")
TF(player_size, 8.0f, 400.0f,
   "the figure's collision square against crystals, units (under a cell, so it fits one-cell gaps)")
TF(player_edge_margin, 0.0f, 200.0f,
   "how close the figure's centre may get to the left, right and bottom edges, units (its drawn half-size, so it stays on screen)")
TF(player_hit_radius, 1.0f, 400.0f,
   "an enemy whose centre is this close to the figure destroys it, units")
TF(player_fire_cooldown, 0.0f, 2.0f,
   "least seconds between two shots")
TI(player_shots, 1, 8,
   "shots that may be in flight at once (each one back sooner = a close hit fires faster)")
TF(shot_speed, 100.0f, 8000.0f,
   "shot speed, units per second (a shot checks for hits every 16 units of its path, so any speed is safe)")
TF(player_dead_time, 0.0f, 6.0f,
   "seconds between the figure blowing up and the next one (or game over)")
TF(player_blink_period, 0.02f, 2.0f,
   "seconds per blink while invulnerable after a respawn")
TF(shot_length, 1.0f, 200.0f,
   "drawn length of a shot, units")
TF(shot_width, 0.5f, 30.0f,
   "drawn width of a shot, units")
TF(shot_brightness, 0.0f, 8.0f,
   "shot brightness (x the neon colour)")

TSECTION("The three craft (one column per craft)")
TFA(ship_speed, 3, 0.1f, 4.0f, "x the figure's speed, per craft", "pruner sickle mattock")
TFA(ship_shot_speed, 3, 0.1f, 4.0f, "x the shot's speed, per craft (below 1: each shot is in flight longer, so it fires less often)", "pruner sickle mattock")
TIA(ship_extra_shots, 3, 0, 8, "extra shots that may be in flight at once, per craft", "pruner sickle mattock")
TFA(ship_hit_radius, 3, 0.1f, 4.0f, "x how near an enemy or a moth must come to destroy the figure, per craft (its size)", "pruner sickle mattock")
TFA(ship_draw_scale, 3, 0.1f, 4.0f, "x the drawn size, per craft", "pruner sickle mattock")
TI(ship_unlock_wave, 1, 999, "the wave whose start unlocks the Mattock (11: Tidelight Reef)")

TSECTION("Difficulty levels")
TIA(difficulty_lives, 4, 0, 20,
    "lives at the start of a game", "easy normal hard insane")
TFA(difficulty_respawn_invuln, 4, 0.0f, 10.0f,
    "seconds of invulnerability after respawning", "easy normal hard insane")
TFA(difficulty_score_multiplier, 4, 0.0f, 8.0f,
    "harder levels score more (applied to all points)", "easy normal hard insane")
TIA(difficulty_pressure_head_start, 4, 0, 16,
    "harder levels start this many waves further along the wave curve", "easy normal hard insane")
TFA(difficulty_pressure_scale, 4, 0.0f, 4.0f,
    "x the wave curve (Easy climbs less high)", "easy normal hard insane")

TSECTION("Feel: screen shake and music")
TF(music_intensity_rise, 0.0f, 6.0f,
   "how fast the music intensity rises, per second")
TF(music_intensity_fall, 0.0f, 16.0f,
   "how fast the music intensity falls, per second")
TF(audio_pan_width, 0.0f, 1.0f,
   "how far sounds pan towards one ear, 0 = centre .. 1 = fully one side")
TF(trauma_decay, 0.0f, 10.0f,
   "how fast screen shake (trauma) fades, per second")
TF(trauma_death, 0.0f, 1.0f,
   "shake when the figure is destroyed")
TF(shake_max, 0.0f, 100.0f,
   "the furthest full shake moves the screen, units")
TFA(music_gain, 2, 0.0f, 4.0f,
    "x each music track's loudness, so they all sound as loud", "menu game")

TSECTION("HUD layout")
TF(hud_large_scale, 0.0f, 5.0f,
   "HUD text scale with the LARGE HUD setting")
TF(hud_strip_height, 0.0f, 200.0f,
   "height of the dark strip behind the top HUD line, units")
TF(hud_strip_alpha, 0.0f, 1.0f,
   "how dark the HUD strip is")
TF(hud_text_y, 0.0f, 200.0f,
   "top of the HUD text, units")
TF(hud_text_size, 4.0f, 100.0f,
   "HUD text size, units")
TF(hud_margin, 0.0f, 400.0f,
   "HUD text distance from the screen edges, units")
TF(hud_message_size, 4.0f, 200.0f,
   "size of WAVE n / GAME OVER, units")
TF(hud_hint_size, 4.0f, 100.0f,
   "size of the controls hint under wave 1's GET READY, units")

TSECTION("Backdrop and the vector look")
TF(grid_line_width, 0.0f, 6.0f,
   "width of the lattice lines, units")
TF(backdrop_mote_speed, 0.0f, 200.0f,
   "how fast the backdrop motes rise, units per second (x 0.4..1.4)")
TF(backdrop_mote_sway, 0.0f, 200.0f,
   "how far the motes sway sideways, units")
TF(backdrop_mote_size, 0.0f, 100.0f,
   "mote size, units (x 0.5..1.5)")
TF(backdrop_mote_alpha, 0.0f, 2.0f,
   "mote brightness")
TF(backdrop_mote_margin, 0.0f, 400.0f,
   "motes start and end this far outside the screen, units")
TF(backdrop_field_strength, 0.0f, 1.0f,
   "the backdrop behind the play field, x the menus' (1 = the same)")
TF(firefly_size, 0.0f, 100.0f,
   "a backdrop firefly's glow size, units")
TF(firefly_alpha, 0.0f, 3.0f,
   "a firefly's brightness at the peak of its blink")
TF(firefly_wander, 0.0f, 400.0f,
   "how far a firefly wanders from its home spot, units")
TF(firefly_wander_speed, 0.0f, 5.0f,
   "how fast fireflies wander (radians per second of their wander loops)")
TF(firefly_blink_rate, 0.0f, 5.0f,
   "firefly blinks per second, on average")
TF(spore_fall_speed, 0.0f, 300.0f,
   "how fast the streams of falling spores come down, units per second")
TF(spore_stream_width, 0.0f, 400.0f,
   "how wide a stream of falling spores is, units")
TF(spore_size, 0.0f, 100.0f,
   "a falling spore's size, units")
TF(spore_alpha, 0.0f, 2.0f,
   "a falling spore's brightness")
TF(vector_line_width, 0.5f, 20.0f,
   "line width of the vector shapes (GRAPHICS = VECTORS), units")

TSECTION("The land and gravity")
TF(gravity, 0.0f, 20000.0f,
   "how hard everything is pulled down, units per second squared")
TF(fall_speed_max, 0.0f, 10000.0f,
   "the fastest anything falls, units per second")
TF(ground_base, 0.0f, 1000.0f,
   "how high the flat land is above the bottom of the screen, units")
TF(ground_max_climb, 0.0f, 20.0f,
   "the steepest slope that is walked up: rise per unit of run (1 = 45 degrees); steeper is a wall")
TF(ground_snap, 0.0f, 100.0f,
   "walking downhill, feet stay on the land if it is at most this far below them, units")
TF(player_jump_speed, 0.0f, 10000.0f,
   "the figure's upward speed when a jump starts, units per second (height = speed squared / twice the gravity)")
TF(player_stride, 0.0f, 1.0f,
   "how fast the figure's legs swing: radians of a step for each unit walked")

TSECTION("Enemies and waves")
TI(enemy_count_base, 1, 48,
   "enemies in wave 1")
TI(enemy_count_per_wave, 0, 16,
   "more enemies each wave after the first")
TI(enemy_count_max, 1, 48,
   "the most enemies a wave brings (the pool holds 48)")
TF(enemy_spawn_gap, 0.0f, 10.0f,
   "seconds between two enemies arriving")
TF(enemy_speed_gain, 0.0f, 10.0f,
   "x how much faster enemies are when the wave pressure is at its top (1 = twice as fast)")
TF(enemy_hit_radius, 1.0f, 400.0f,
   "how near a shot's path must pass an enemy's middle to destroy it, units")
TF(walker_speed, 0.0f, 2000.0f,
   "how fast a walker walks in wave 1 on Normal, units per second")
TF(walker_jump_speed, 0.0f, 10000.0f,
   "a walker's upward speed when it jumps a wall, units per second")
TF(walker_size, 1.0f, 400.0f,
   "height of a walker, units")
TI(flyer_first_wave, 1, 999,
   "the first wave that brings flyers")
TF(flyer_share, 0.0f, 1.0f,
   "the chance that an enemy of such a wave is a flyer, 0..1")
TF(flyer_speed, 0.0f, 2000.0f,
   "how fast a flyer flies in wave 1 on Normal, units per second")
TF(flyer_bob, 0.0f, 1000.0f,
   "how fast a flyer bobs up and down at the most, units per second")
TF(flyer_bob_speed, 0.0f, 30.0f,
   "speed of that bob, radians per second")
TF(flyer_size, 1.0f, 400.0f,
   "height of a flyer, units")
TI(score_walker, 0, 100000,
   "points for a walker (times the combo)")
TI(score_flyer, 0, 100000,
   "points for a flyer (times the combo)")
TF(trauma_enemy, 0.0f, 1.0f,
   "screen shake added by a destroyed enemy, 0..1")

TSECTION("Pickups and timed weapons")
TF(pickup_chance, 0.0f, 1.0f,
   "the chance that a shot enemy leaves a pickup, 0..1")
TF(pickup_life, 0.0f, 120.0f,
   "seconds a pickup lies there before it fades (it blinks in its last two)")
TF(pickup_pop, 0.0f, 5000.0f,
   "how fast a pickup pops up out of the enemy, units per second")
TF(pickup_radius, 1.0f, 400.0f,
   "how near the figure must come to take a pickup, units")
TF(pickup_size, 1.0f, 400.0f,
   "width of a pickup, units")
TI(score_pickup, 0, 100000,
   "points for a + pickup")
TF(weapon_time, 0.0f, 120.0f,
   "seconds a SPREAD or RAPID weapon lasts")
TF(spread_angle, 0.0f, 1.6f,
   "SPREAD: how far its side shots leave the gun's direction, radians (0.26 = 15 degrees)")
TF(rapid_cooldown, 0.05f, 1.0f,
   "RAPID: x the time between shots")
TI(rapid_extra_shots, 0, 24,
   "RAPID: more aimed shots in flight at once")

TSECTION("The world: generated land and the camera")
TF(player_start_x, 0.0f, 100000.0f,
   "where in the world the figure starts, units from its left end (the first 640 are always flat)")
TF(land_spacing, 4.0f, 200.0f,
   "the distance between two points of the land, units (a chunk is 32 of them)")
TF(land_hill_height, 0.0f, 600.0f,
   "the tallest hill, units (gentle sides: walked over)")
TF(land_plateau_height, 0.0f, 600.0f,
   "the tallest plateau, units (steep sides: keep it under the jump height)")
TF(land_gap_width, 0.0f, 2000.0f,
   "the widest pool of water, units (keep it under the jump length)")
TF(land_water_depth, 0.0f, 2000.0f,
   "how deep the pools are, units")
TF(land_flat_weight, 0.0f, 100.0f,
   "how often a chunk of land is flat (a weight: 2 comes twice as often as 1)")
TF(land_hill_weight, 0.0f, 100.0f,
   "how often a chunk has a hill")
TF(land_plateau_weight, 0.0f, 100.0f,
   "how often a chunk has a plateau")
TF(land_pool_weight, 0.0f, 100.0f,
   "how often a chunk has a pool of water")
TF(land_bridge_chance, 0.0f, 1.0f,
   "the share of pools that have a bridge, 0..1")
TF(camera_rate, 0.0f, 60.0f,
   "how tightly the camera follows the figure: the share of the distance left that it covers each second")
TF(camera_lead, 0.0f, 960.0f,
   "how far ahead of the figure the camera looks, the way the gun points, units")
TF(enemy_spawn_margin, 0.0f, 2000.0f,
   "how far outside the view an enemy arrives, units")
TF(mouse_aim_hold, 0.0f, 60.0f,
   "seconds the mouse keeps aiming the gun after it last moved or clicked")

TSECTION("Objects, the view and where the HUD sits")
TF(camera_zoom, 0.25f, 2.0f,
   "how big the world is drawn: 1 = life size; 0.75 shows a third more of it each way (more room, smaller figures)")
TF(crate_chance, 0.0f, 1.0f,
   "the share of flat chunks of land with a crate on them, 0..1")
TF(crate_size, 8.0f, 400.0f,
   "width and height of a crate, units (keep it under the jump height)")
TF(crate_pickup_chance, 0.0f, 1.0f,
   "the chance that a broken crate holds a pickup, 0..1")
TI(score_crate, 0, 100000,
   "points for breaking a crate")
TF(platform_chance, 0.0f, 1.0f,
   "the share of flat chunks (and of pools without a bridge) with a floating platform, 0..1")
TF(platform_height, 0.0f, 800.0f,
   "how far above the flat land a platform floats, units (to its middle; keep it under the jump height)")
TF(platform_width, 8.0f, 1000.0f,
   "width of a platform, units")
TF(platform_thickness, 2.0f, 200.0f,
   "thickness of a platform, units")
TF(tree_size, 1.0f, 200.0f,
   "one unit of the tree shape in game units (a tree is about 5 units tall)")
TI(hud_score_anchor, 0, 8,
   "where the score sits: 0 top-left, 1 top-centre, 2 top-right, 3 middle-left, 4 centre, 5 middle-right, 6 bottom-left, 7 bottom-centre, 8 bottom-right")
TI(hud_hiscore_anchor, 0, 8,
   "where the hi-score sits (the same nine places)")
TI(hud_wave_anchor, 0, 8,
   "where the wave and the lives sit (the same nine places)")

TSECTION("Menus layout")
TF(title_row_height, 40.0f, 120.0f,
   "row height of the title menu, px")
TF(title_glow_in_time, 0.1f, 5.0f,
   "seconds the logo takes to glow up at start-up")
TF(title_pulse_speed, 0.1f, 10.0f,
   "speed of the logo glow pulse, radians per second")
TF(title_logo_y, 0.0f, 1080.0f,
   "top of the logo text, px")
TF(title_logo_size, 20.0f, 300.0f,
   "text size of the logo, px")
TF(title_logo_line_y, 0.0f, 1080.0f,
   "y of the line under the logo, px")
TF(title_logo_line_width, 0.5f, 20.0f,
   "thickness of the line under the logo, px")
TF(title_sweep_period, 1.0f, 60.0f,
   "seconds between light sweeps across the logo")
TF(title_sweep_y, 0.0f, 1080.0f,
   "y of the light sweep across the logo, px")
TF(title_sweep_width, 10.0f, 600.0f,
   "width of the light sweep sprite, px")
TF(title_sweep_height, 10.0f, 1000.0f,
   "height of the light sweep sprite, px")
TF(title_sweep_angle, -1.5f, 1.5f,
   "tilt of the light sweep, radians")
TF(title_subtitle_y, 0.0f, 1080.0f,
   "y of the HOLD THE LINE subtitle, px")
TF(title_menu_y, 0.0f, 1080.0f,
   "top of the title menu, px")
TF(title_menu_width, 100.0f, 1900.0f,
   "width of the title menu, px")
TF(title_hiscore_y, 0.0f, 1080.0f,
   "y of the hi score line on the title, px")
TF(title_hint_y, 0.0f, 1080.0f,
   "y of the key hint line on the title, px")
TF(title_hint_size, 8.0f, 80.0f,
   "text size of the key hint line on the title, px")
TF(launch_row_height, 40.0f, 150.0f,
   "row height of the launch menu, px")
TF(launch_heading_y, 0.0f, 1080.0f,
   "y of the LAUNCH heading, px")
TF(launch_heading_size, 20.0f, 200.0f,
   "text size of the LAUNCH heading, px")
TF(launch_heading_line_y, 0.0f, 1080.0f,
   "y of the line under the LAUNCH heading, px")
TF(launch_menu_y, 0.0f, 1080.0f,
   "top of the launch menu, px")
TF(launch_menu_width, 100.0f, 1900.0f,
   "width of the launch menu, px")
TF(launch_hiscore_y, 0.0f, 1080.0f,
   "y of the hi score line on the launch screen, px")
TF(launch_hiscore_size, 8.0f, 120.0f,
   "text size of the hi score line on the launch screen, px")
TF(launch_mode_about_y, 0.0f, 1080.0f,
   "y of the line describing the chosen mode, px")
TF(launch_hint_y, 0.0f, 1080.0f,
   "y of the key hint line on the launch screen, px")
TF(settings_row_height, 30.0f, 120.0f,
   "row height of the settings menu, px")
TF(settings_heading_y, 0.0f, 1080.0f,
   "y of the SETTINGS heading, px")
TF(settings_heading_size, 20.0f, 200.0f,
   "text size of the SETTINGS heading, px")
TF(settings_menu_y, 0.0f, 1080.0f,
   "top of the settings menu, px")
TF(settings_menu_width, 100.0f, 1900.0f,
   "width of the settings menu, px")
TF(settings_hint_y, 0.0f, 1080.0f,
   "y of the key hint line on the settings screen, px")
TF(settings_hint_size, 8.0f, 80.0f,
   "text size of the key hint line on the settings screen, px")
TF(access_heading_y, 0.0f, 1080.0f,
   "y of the ACCESSIBILITY heading, px")
TF(access_heading_size, 20.0f, 200.0f,
   "text size of the ACCESSIBILITY heading, px")
TF(access_menu_y, 0.0f, 1080.0f,
   "top of the accessibility menu, px")
TF(access_menu_width, 100.0f, 1900.0f,
   "width of the accessibility menu, px")
TF(access_info_y, 0.0f, 1080.0f,
   "y of the line explaining the chosen option, px")
TF(access_info_size, 8.0f, 80.0f,
   "text size of the line explaining the chosen option, px")
TF(access_hint_y, 0.0f, 1080.0f,
   "y of the key hint line on the accessibility screen, px")
TF(access_hint_size, 8.0f, 80.0f,
   "text size of the key hint line on the accessibility screen, px")
TF(controls_heading_y, 0.0f, 1080.0f,
   "y of the CONTROLS heading, px")
TF(controls_heading_size, 20.0f, 200.0f,
   "text size of the CONTROLS heading, px")
TF(controls_menu_y, 0.0f, 1080.0f,
   "top of the controls menu, px")
TF(controls_menu_width, 100.0f, 1900.0f,
   "width of the controls menu, px")
TF(controls_hint_y, 0.0f, 1080.0f,
   "y of the key hint line on the controls screen, px")
TF(controls_hint_size, 8.0f, 80.0f,
   "text size of the key hint line on the controls screen, px")
TF(controls_note_y, 0.0f, 1080.0f,
   "y of the always-working menu keys note, px")
TF(controls_note_size, 8.0f, 80.0f,
   "text size of the always-working menu keys note, px")
TF(achievements_heading_y, 0.0f, 1080.0f,
   "y of the STATS and ACHIEVEMENTS headings, px")
TF(achievements_sub_y, 0.0f, 1080.0f,
   "y of the line under the STATS and ACHIEVEMENTS headings, px")
TF(achievements_stats_left_x, 0.0f, 1920.0f,
   "x of the left stats column, px")
TF(achievements_stats_right_x, 0.0f, 1920.0f,
   "x of the right stats column, px")
TF(achievements_stats_col_width, 100.0f, 1900.0f,
   "width of a stats column, px")
TF(achievements_stats_top, 0.0f, 1080.0f,
   "y of the first stats row, px")
TF(achievements_stats_step, 10.0f, 200.0f,
   "distance between stats rows, px")
TF(achievements_stats_size, 8.0f, 80.0f,
   "text size of the stats rows, px")
TF(achievements_arrow_width, 0.5f, 10.0f,
   "line thickness of the scroll arrows, px")
TF(achievements_select_pad, 0.0f, 200.0f,
   "how far the selection box reaches past a row on each side, px")
TF(achievements_select_pulse_speed, 0.1f, 30.0f,
   "speed of the selection box pulse, radians per second")
TF(achievements_icon_dx, 0.0f, 300.0f,
   "distance from the row text left back to the icon centre, px")
TF(achievements_name_size, 8.0f, 100.0f,
   "text size of an achievement name, px")
TF(achievements_desc_dy, 0.0f, 150.0f,
   "distance from a row top down to the description, px")
TF(achievements_desc_size, 8.0f, 80.0f,
   "text size of an achievement description, px")
TF(achievements_bar_dy, 0.0f, 150.0f,
   "distance from a row top down to the progress bar, px")
TF(achievements_bar_height, 2.0f, 60.0f,
   "height of the progress bar, px")
TF(achievements_empty_y, 0.0f, 1080.0f,
   "y of the no achievements loaded message, px")
TF(achievements_arrow_up_gap, 0.0f, 200.0f,
   "distance from the list top up to the more-above arrow, px")
TF(achievements_arrow_down_gap, 0.0f, 200.0f,
   "distance from the list bottom down to the more-below arrow, px")
TF(hiscores_heading_y, 0.0f, 1080.0f,
   "y of the HIGH SCORES heading, px")
TF(hiscores_heading_size, 20.0f, 200.0f,
   "text size of the HIGH SCORES heading, px")
TF(hiscores_heading_line_y, 0.0f, 1080.0f,
   "y of the line under the HIGH SCORES heading, px")
TF(hiscores_table_name_y, 0.0f, 1080.0f,
   "y of the mode and difficulty line, px")
TF(hiscores_table_name_size, 8.0f, 120.0f,
   "text size of the mode and difficulty line, px")
TF(hiscores_date_y, 0.0f, 1080.0f,
   "y of the daily date line, px")
TF(hiscores_rank_x, 0.0f, 1920.0f,
   "x of the rank column (right edge), px")
TF(hiscores_name_x, 0.0f, 1920.0f,
   "x of the name column, px")
TF(hiscores_score_x, 0.0f, 1920.0f,
   "x of the score column (right edge), px")
TF(hiscores_wave_x, 0.0f, 1920.0f,
   "x of the wave column (right edge), px")
TF(hiscores_head_y, 0.0f, 1080.0f,
   "y of the column headings, px")
TF(hiscores_row_y, 0.0f, 1080.0f,
   "y of the first score row, px")
TF(hiscores_row_step, 10.0f, 200.0f,
   "distance between score rows, px")
TF(hiscores_row_size, 8.0f, 100.0f,
   "text size of the score rows, px")
TF(hiscores_highlight_pulse_speed, 0.1f, 30.0f,
   "speed of the new entry band pulse, radians per second")
TF(hiscores_highlight_x, 0.0f, 1920.0f,
   "x of the centre of the new entry band, px")
TF(hiscores_highlight_width, 100.0f, 1920.0f,
   "width of the new entry band, px")
TF(hiscores_highlight_gap, 0.0f, 50.0f,
   "how much shorter the new entry band is than a row, px")
TF(hiscores_hint_y, 0.0f, 1080.0f,
   "y of the key hint line on the high scores screen, px")
TF(name_entry_pulse_speed, 0.1f, 30.0f,
   "speed of the glow pulse on the name entry screen, radians per second")
TF(name_entry_heading_y, 0.0f, 1080.0f,
   "y of the NEW HIGH SCORE heading, px")
TF(name_entry_heading_size, 20.0f, 200.0f,
   "text size of the NEW HIGH SCORE heading, px")
TF(name_entry_rank_y, 0.0f, 1080.0f,
   "y of the rank line, px")
TF(name_entry_rank_size, 8.0f, 100.0f,
   "text size of the rank line, px")
TF(name_entry_score_y, 0.0f, 1080.0f,
   "y of the score and wave line, px")
TF(name_entry_score_size, 8.0f, 120.0f,
   "text size of the score and wave line, px")
TF(name_entry_prompt_y, 0.0f, 1080.0f,
   "y of the ENTER YOUR INITIALS line, px")
TF(name_entry_prompt_size, 8.0f, 80.0f,
   "text size of the ENTER YOUR INITIALS line, px")
TF(name_entry_letter_size, 20.0f, 300.0f,
   "text size of the initials, px")
TF(name_entry_letter_gap, 20.0f, 400.0f,
   "distance between initials, px")
TF(name_entry_letters_y, 0.0f, 1080.0f,
   "top of the initials, px")
TF(name_entry_underline_gap, 0.0f, 100.0f,
   "gap from the initials down to their underline, px")
TF(name_entry_letters_shift, -400.0f, 400.0f,
   "how far the initials row sits left of centre to make room for OK, px")
TF(name_entry_underline_half, 5.0f, 200.0f,
   "half the width of a letter underline, px")
TF(name_entry_ok_shift, -400.0f, 400.0f,
   "how far OK sits left of its letter slot, px")
TF(name_entry_ok_size, 8.0f, 200.0f,
   "text size of OK, px")
TF(name_entry_ok_underline_half, 5.0f, 200.0f,
   "half the width of the underline under OK, px")
TF(name_entry_hint_y, 0.0f, 1080.0f,
   "y of the key hint line on the name entry screen, px")
TF(name_entry_hint_size, 8.0f, 80.0f,
   "text size of the key hint line on the name entry screen, px")
TF(pause_panel_top, 0.0f, 1080.0f,
   "top of the pause panel, px")
TF(pause_panel_bottom, 0.0f, 1080.0f,
   "bottom of the pause panel, px")
TF(pause_panel_half_width, 50.0f, 960.0f,
   "half the width of the pause panel, px")
TF(pause_heading_y, 0.0f, 1080.0f,
   "y of the PAUSED heading, px")
TF(pause_heading_size, 20.0f, 200.0f,
   "text size of the PAUSED heading, px")
TF(pause_menu_y, 0.0f, 1080.0f,
   "top of the pause menu, px")
TF(menu_bar_block, 0.0f, 66.0f,
   "menu volume bar: block width (units)")
TF(menu_bar_gap, 0.0f, 24.0f,
   "menu volume bar: gap between blocks (units)")
TF(menu_chevron_pulse_base, 0.0f, 30.0f,
   "menu chevrons: base distance added beyond the gap (units)")
TF(menu_chevron_pulse_amp, 0.0f, 18.0f,
   "menu chevrons: how far they pulse in and out (units)")
TF(menu_chevron_pulse_speed, 0.0f, 18.0f,
   "menu chevrons: pulse speed (radians per second)")
TF(menu_chevron_gap, 0.0f, 90.0f,
   "menu chevrons: gap from the item text (units)")
TF(toast_hidden_margin, 0.0f, 30.0f,
   "achievement toast: extra distance above the screen when hidden (units)")
TF(toast_flash_time, 0.0f, 1.8f,
   "achievement toast: seconds the arrival flash fades over")
TF(toast_pulse_speed, 0.0f, 15.0f,
   "achievement toast: frame pulse speed (radians per second)")
TF(toast_frame_width, 0.0f, 9.0f,
   "achievement toast: frame line width (units)")
TF(toast_header_y, 0.0f, 54.0f,
   "achievement toast: header top, below the panel top (units)")
TF(toast_header_size, 0.0f, 66.0f,
   "achievement toast: header text size (units)")
TF(toast_name_y, 0.0f, 168.0f,
   "achievement toast: name top, below the panel top (units)")
TF(toast_name_size, 0.0f, 138.0f,
   "achievement toast: name text size (units)")
TF(toast_slide_time, 0.0f, 1.4000000000000001f,
   "seconds the achievement popup slides in (and out)")
TF(toast_hold_time, 0.0f, 13.0f,
   "seconds the achievement popup stays fully visible")
TF(toast_width, 0.0f, 3100.0f,
   "achievement popup width")
TF(toast_height, 0.0f, 500.0f,
   "achievement popup height")
TF(toast_top, 0.0f, 72.0f,
   "achievement popup top edge when fully in")
TF(screen_fade_time, 0.0f, 1.4000000000000001f,
   "seconds a new screen takes to fade in from black")
TF(menu_repeat_delay, 0.0f, 1.4000000000000001f,
   "hold a direction this long before menus repeat")
TF(menu_repeat_interval, 0.0f, 1.09f,
   "then the menu moves this often, seconds")
TF(menu_stick_threshold, 0.0f, 2.0f,
   "how far a stick must be pushed to move in a menu (0..1)")
TF(menu_row_height, 0.0f, 300.0f,
   "default menu row height")
TF(menu_text_size, 0.0f, 140.0f,
   "menu item text size")
TF(input_stick_deadzone, 0.0f, 1.2f,
   "stick dead zone (0..1): smaller moves are ignored")
TF(achievements_list_top, 0.0f, 1000.0f,
   "achievements list: top of the list")
TF(achievements_row_height, 0.0f, 370.0f,
   "achievements list: row height")
TF(achievements_row_width, 0.0f, 5200.0f,
   "achievements list: row width")
TF(achievements_bar_width, 0.0f, 1100.0f,
   "achievements list: progress bar width")
TF(name_entry_repeat_delay, 0.0f, 1.4000000000000001f,
   "name entry: hold UP/DOWN this long before letters run")
TF(name_entry_repeat_step, 0.0f, 1.08f,
   "name entry: then one letter every this many seconds")
TF(menu_bar_on_brightness, 0.0f, 4.0f,
   "brightness of a lit block in a menu value bar (multiplier)")
TF(toast_flash_reduced, 0.0f, 1.0f,
   "arrival flash strength kept when reduce flashing is on (multiplier)")
TF(toast_pulse_base, 0.0f, 2.0f,
   "brightness the toast frame pulses around (multiplier)")
TF(toast_pulse_amp, 0.0f, 1.0f,
   "how far the toast frame pulses up and down (multiplier)")
TF(toast_flash_strength, 0.0f, 3.0f,
   "extra toast frame brightness at the arrival flash peak (multiplier)")
TF(title_pulse_base, 0.0f, 3.0f,
   "brightness the title logo pulses around (multiplier)")
TF(title_pulse_amp, 0.0f, 1.0f,
   "how far the title logo pulses up and down (multiplier)")
TF(title_logo_line_dim, 0.1f, 5.0f,
   "the line under the logo is this many times dimmer than the logo (divisor)")
TF(title_subtitle_size, 0.0f, 84.0f,
   "text size of the HOLD THE LINE subtitle (units)")
TF(title_hiscore_size, 0.0f, 84.0f,
   "text size of the best score line on the title (units)")
TF(launch_heading_brightness, 0.0f, 4.0f,
   "brightness of the LAUNCH heading (multiplier)")
TF(launch_heading_line_width, 0.0f, 9.0f,
   "line width of the line under the LAUNCH heading (units)")
TF(launch_mode_about_size, 0.0f, 66.0f,
   "text size of the game mode description (units)")
TF(launch_hint_size, 0.0f, 66.0f,
   "text size of the key hint line on the launch screen (units)")
TF(achievements_heading_size, 0.0f, 210.0f,
   "text size of the ACHIEVEMENTS and STATS headings (units)")
TF(achievements_sub_size, 0.0f, 84.0f,
   "text size of the line under the achievements and stats headings (units)")
TF(achievements_hint_y, 0.0f, 1080.0f,
   "y of the key hint line on the achievements and stats pages (units)")
TF(achievements_arrow_half_width, 0.0f, 54.0f,
   "half width of the more rows scroll arrow (units)")
TF(achievements_arrow_height, 0.0f, 48.0f,
   "height of the more rows scroll arrow (units)")
TF(achievements_select_inset, 0.0f, 12.0f,
   "how much shorter than half a row the selection box half height is (units)")
TF(achievements_select_pulse_base, 0.0f, 2.0f,
   "brightness the selection box pulses around (multiplier)")
TF(achievements_select_pulse_amp, 0.0f, 1.0f,
   "how far the selection box pulses up and down (multiplier)")
TF(achievements_select_dy, 0.0f, 18.0f,
   "how far the selection box sits above the row middle (units)")
TF(achievements_select_width, 0.0f, 6.0f,
   "line width of the selection box (units)")
TF(achievements_icon_bright_on, 0.0f, 4.0f,
   "brightness of an unlocked achievement icon (multiplier)")
TF(achievements_icon_bright_off, 0.0f, 1.0f,
   "brightness of a locked achievement icon (multiplier)")
TF(achievements_icon_dy, 0.0f, 24.0f,
   "how far the achievement icon sits above the row middle (units)")
TF(achievements_icon_size, 0.0f, 192.0f,
   "width and height of an achievement icon (units)")
TF(achievements_name_dy, 0.0f, 12.0f,
   "y of the achievement name below the row top (units)")
TF(achievements_progress_dy, 0.0f, 12.0f,
   "y of the progress count text below the row top (units)")
TF(achievements_progress_size, 0.0f, 66.0f,
   "text size of the progress count text (units)")
TF(achievements_status_dy, 0.0f, 60.0f,
   "y of the UNLOCKED or LOCKED text below the row top (units)")
TF(achievements_status_size, 0.0f, 84.0f,
   "text size of the UNLOCKED or LOCKED text (units)")
TF(achievements_bar_brightness, 0.0f, 4.0f,
   "brightness of the filled part of a progress bar (multiplier)")
TF(achievements_empty_size, 0.0f, 102.0f,
   "text size of the no achievements loaded line (units)")
TF(hiscores_heading_brightness, 0.0f, 4.0f,
   "brightness of the HIGH SCORES heading (multiplier)")
TF(hiscores_heading_line_width, 0.0f, 9.0f,
   "line width of the line under the HIGH SCORES heading (units)")
TF(hiscores_date_size, 0.0f, 72.0f,
   "text size of the TODAY date line (units)")
TF(hiscores_head_size, 0.0f, 66.0f,
   "text size of the NAME SCORE WAVE SHIP column heads (units)")
TF(hiscores_highlight_bright_base, 0.0f, 4.0f,
   "brightness the new score row text pulses around (multiplier)")
TF(hiscores_highlight_bright_amp, 0.0f, 2.0f,
   "how far the new score row text brightness pulses (multiplier)")
TF(hiscores_hint_size, 0.0f, 66.0f,
   "text size of the key hint line on the high scores screen (units)")
TF(name_entry_pulse_base, 0.0f, 3.0f,
   "brightness the name entry highlights pulse around (multiplier)")
TF(name_entry_pulse_amp, 0.0f, 1.0f,
   "how far the name entry highlights pulse up and down (multiplier)")
TF(name_entry_heading_brightness, 0.0f, 4.0f,
   "brightness of the NEW HIGH SCORE heading (multiplier)")
TF(name_entry_letter_brightness, 0.0f, 4.0f,
   "brightness of the letter under the cursor (multiplier)")
TF(name_entry_letter_dim_alpha, 0.0f, 1.0f,
   "alpha of the letters not under the cursor (0..1)")
TF(name_entry_underline_width_sel, 0.0f, 12.0f,
   "line width of the underline under the cursor letter (units)")
TF(name_entry_underline_width, 0.0f, 6.0f,
   "line width of the underline under the other letters (units)")
TF(name_entry_arrow_alpha, 0.0f, 1.0f,
   "alpha of the up and down arrows around the cursor letter (0..1)")
TF(name_entry_ok_brightness, 0.0f, 4.0f,
   "brightness of OK when the cursor is on it (multiplier)")
TF(name_entry_ok_dim_alpha, 0.0f, 1.0f,
   "alpha of OK when the cursor is not on it (0..1)")
TF(name_entry_ok_underline_width, 0.0f, 12.0f,
   "line width of the underline under OK (units)")
TF(pause_panel_fill_alpha, 0.0f, 1.0f,
   "alpha of the pause panel fill (0..1)")
TF(menu_chevron_size, 0.0f, 64.0f,
   "size of the chevrons beside the selected menu row")
TF(menu_chevron_width, 0.0f, 12.0f,
   "line width of the menu chevrons")
TF(name_entry_arrow_half, 0.0f, 88.0f,
   "name entry: half width of the up/down arrows")
TF(name_entry_arrow_gap, 0.0f, 72.0f,
   "name entry: gap between a letter and its arrows")
TF(name_entry_arrow_tip, 0.0f, 152.0f,
   "name entry: distance from a letter to its arrow tips")
TF(name_entry_arrow_width, 0.0f, 12.0f,
   "name entry: arrow line width")
TF(title_sweep_margin, 0.0f, 400.0f,
   "title: the logo light sweep starts and ends this far outside the logo")
TF(achievements_hint_size, 0.0f, 88.0f,
   "achievements screen: hint text size")
TF(demo_label_y, 0.0f, 400.0f,
   "the middle of the DEMO line, units from the top (the empty row between the HUD and the enemies' entry row)")
TF(demo_gap, 0.0f, 300.0f,
   "gap between DEMO and PRESS ANY KEY, units")
TF(demo_hint_size, 8.0f, 80.0f,
   "text size of the PRESS ANY KEY hint, units")
TF(demo_label_size, 8.0f, 100.0f,
   "text size of the DEMO label, units")
TF(demo_game_over, 0.0f, 12.0f,
   "seconds of GAME OVER shown before the demo leaves")
TF(demo_seconds, 0.0f, 600.0f,
   "longest a demo runs before going back to the title")
TF(title_idle_seconds, 0.0f, 600.0f,
   "seconds idle on the title before the demo starts")
TF(controls_row_height, 30.0f, 120.0f, "row height of the controls menu, px")
TF(launch_ship_x, 0.0f, 1920.0f, "x of the craft preview on the launch screen, px")
TF(launch_ship_y, 0.0f, 1080.0f, "y of the craft preview on the launch screen, px")
TF(launch_ship_size, 10.0f, 600.0f, "height of the craft in the launch screen's preview, px")
TF(launch_ship_text_size, 8.0f, 80.0f, "text size of the lines under the craft preview, px")
TF(launch_locked_alpha, 0.0f, 1.0f, "how bright a locked craft is drawn in the preview")
TF(hiscores_ship_x, 0.0f, 1920.0f, "high-score table: left edge of the CRAFT column (units)")
TF(howto_heading_y, 0.0f, 1080.0f, "HOW TO PLAY: y of the heading")
TF(howto_heading_size, 8.0f, 200.0f, "HOW TO PLAY: heading size")
TF(howto_title_size, 8.0f, 120.0f, "HOW TO PLAY: the page title line's size")
TF(howto_left, 0.0f, 1920.0f, "HOW TO PLAY: left edge of the text")
TF(howto_top, 0.0f, 1080.0f, "HOW TO PLAY: y of the first line")
TF(howto_step, 10.0f, 200.0f, "HOW TO PLAY: distance between rows (the middle of one to the next)")
TF(howto_row_height, 10.0f, 200.0f, "HOW TO PLAY: height of a row's panel")
TF(howto_name_size, 8.0f, 100.0f, "HOW TO PLAY: size of a row's name")
TF(howto_icon_size, 10.0f, 200.0f, "HOW TO PLAY: size of a row's sprite")
TF(howto_size, 8.0f, 100.0f, "HOW TO PLAY: size of a row's line of text")
TF(howto_hint_y, 0.0f, 1080.0f, "HOW TO PLAY: y of the bottom hint")
