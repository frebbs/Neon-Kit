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
   "the hero's walking speed, units per second")
TF(player_size, 8.0f, 80.0f,
   "the hero's collision square against crystals, units (under a cell, so it fits one-cell gaps)")
TF(player_hit_radius, 1.0f, 400.0f,
   "an enemy whose centre is this close to the hero destroys it, units")
TF(player_fire_cooldown, 0.0f, 2.0f,
   "least seconds between two shots")
TI(player_shots, 1, 8,
   "shots that may be in flight at once (each one back sooner = a close hit fires faster)")
TF(shot_speed, 100.0f, 8000.0f,
   "shot speed, units per second (a shot checks for hits every 16 units of its path, so any speed is safe)")
TF(player_dead_time, 0.0f, 6.0f,
   "seconds between the hero blowing up and the next one (or game over)")
TF(player_blink_period, 0.02f, 2.0f,
   "seconds per blink while invulnerable after a respawn")
TF(shot_length, 1.0f, 200.0f,
   "drawn length of a shot, units")
TF(shot_width, 0.5f, 30.0f,
   "drawn width of a shot, units")
TF(shot_brightness, 0.0f, 8.0f,
   "shot brightness (x the neon colour)")

TSECTION("The three craft (one column per craft)")
TFA(ship_speed, 3, 0.1f, 4.0f, "x the hero's speed, per craft", "pruner sickle mattock")
TFA(ship_shot_speed, 3, 0.1f, 4.0f, "x the shot's speed, per craft (below 1: each shot is in flight longer, so it fires less often)", "pruner sickle mattock")
TIA(ship_extra_shots, 3, 0, 8, "extra shots that may be in flight at once, per craft", "pruner sickle mattock")
TFA(ship_hit_radius, 3, 0.1f, 4.0f, "x how near an enemy or a moth must come to destroy the hero, per craft (its size)", "pruner sickle mattock")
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
   "shake when the hero is destroyed")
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

TSECTION("The room and its crawlers")
TF(room_cell, 20.0f, 200.0f,
   "the side of one cell of the room, units (32 x 17 cells of 60 fill the screen under the HUD strip)")
TI(enemy_count_base, 1, 40,
   "crawlers in room 1")
TI(enemy_count_per_wave, 0, 16,
   "more crawlers each room after the first")
TI(enemy_count_max, 1, 40,
   "the most crawlers a room holds (the pool holds 40)")
TF(enemy_start_distance, 0.0f, 2000.0f,
   "no crawler starts nearer the hero than this, units")
TF(enemy_speed, 0.0f, 2000.0f,
   "how fast a crawler moves in room 1 on Normal, units per second")
TF(enemy_speed_gain, 0.0f, 10.0f,
   "x how much faster crawlers are when the wave pressure is at its top (1 = twice as fast)")
TF(enemy_wander_time, 0.0f, 10.0f,
   "seconds a crawler goes another way after a wall stops it")
TF(enemy_size, 1.0f, 200.0f,
   "size of a crawler across, units (also its square against the walls)")
TF(enemy_hit_radius, 1.0f, 400.0f,
   "how near a shot's path must pass a crawler's middle to destroy it, units")
TI(score_enemy, 0, 100000,
   "points for a crawler (times the combo)")
TF(trauma_enemy, 0.0f, 1.0f,
   "screen shake added by a destroyed crawler, 0..1")

TSECTION("Generated maps, the camera and the mouse")
TI(map_cols, 16, 128,
   "a generated map: cells across (32 fill the screen)")
TI(map_rows, 12, 72,
   "a generated map: cells down (18 fill the screen)")
TI(map_rooms_base, 1, 24,
   "rooms in a generated map, before one is added for each wave")
TI(map_room_min, 3, 30,
   "a room's smallest side, cells")
TI(map_room_max, 3, 30,
   "a room's biggest side, cells")
TI(map_corridor, 1, 3,
   "how wide the corridors are, cells")
TF(camera_rate, 0.0f, 60.0f,
   "how tightly the camera follows the hero: the share of the distance left that it covers each second")
TF(mouse_aim_hold, 0.0f, 60.0f,
   "seconds the mouse keeps turning the hero after it last moved or clicked")
TI(score_chest, 0, 100000,
   "points for opening a chest")

TSECTION("Things to pick up and use")
TF(speech_time, 0.2f, 20.0f,
   "seconds a line the hero says stays up")
TI(score_gold_chest, 0, 100000,
   "points for opening the locked chest with its key")
TI(inventory_anchor, 0, 8,
   "where the row of carried things sits: 0 top-left .. 8 bottom-right (ui/hud.h)")
TF(inventory_slot, 20.0f, 200.0f,
   "a carried thing's slot: its side, game units")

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
