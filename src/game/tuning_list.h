/* =============================================================================
 * game/tuning_list.h: the NAME, RANGE and MEANING of every gameplay number
 *
 * The game's "config manager". The VALUES live in data/tuning.cfg: that file
 * is the one place to change them, for every build. At build time
 * tools/bake_tuning.py reads it and writes <build>/generated/tuning_values.h,
 * which is compiled into the game, so a Release build plays exactly what
 * the file says (and players can't change it afterwards). Debug builds can
 * also re-read the file while playing: F7.
 *
 * Each line here is one number:
 *     TF(name, min, max, "what it means")   a float (a decimal number)
 *     TI(name, min, max, "what it means")   an int  (a whole number)
 *     TFA(name, count, min, max, "what it means", "names of the columns")
 *     TIA(...)                               the same, ONE VALUE PER TYPE (M16):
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
TSECTION("Player, weapons and shots")
TF(player_speed, 0.0f, 3600.0f,
   "the ship's top speed, units per second")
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
TSECTION("Feel: shake, hit-stop, music, space")
TF(music_intensity_rise, 0.0f, 6.0f,
   "how fast the music intensity rises, per second")
TF(music_intensity_fall, 0.0f, 16.0f,
   "how fast the music intensity falls, per second")
TF(audio_pan_width, 0.0f, 1.0f,
   "how far sounds pan towards one ear, 0 = centre .. 1 = fully one side")
TSECTION("Menus layout")
TF(title_row_height, 40.0f, 120.0f,
   "row height of the title menu, px")
TF(title_glow_in_time, 0.1f, 5.0f,
   "seconds the logo takes to glow up at start-up")
TF(title_pulse_speed, 0.1f, 10.0f,
   "speed of the logo glow pulse, radians per second")
TF(title_logo_y, 0.0f, 1080.0f,
   "top of the NEON BULWARK logo text, px")
TF(title_logo_size, 20.0f, 300.0f,
   "text size of the NEON BULWARK logo, px")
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
TSECTION("HUD layout")
TF(hud_large_scale, 0.0f, 5.0f,
   "HUD text scale with the LARGE HUD setting")
TSECTION("Neon Thicket: the field, backdrop and HUD (M0)")
TI(root_zone_rows, 1, 26,
   "rows at the bottom of the field the Pruner can move in (the root zone)")
TF(grid_line_alpha, 0.0f, 1.0f,
   "how visible the faint cell lattice is (0 = hidden)")
TF(grid_line_width, 0.0f, 6.0f,
   "width of the lattice lines, units")
TF(root_zone_fill_alpha, 0.0f, 1.0f,
   "the soft wash over the root zone")
TF(root_line_width, 0.0f, 12.0f,
   "width of the glowing root zone boundary line")
TF(root_line_glow_base, 0.0f, 4.0f,
   "brightness of the root line (x the neon colour)")
TF(root_line_glow_amp, 0.0f, 2.0f,
   "how much the root line breathes")
TF(root_line_glow_speed, 0.0f, 10.0f,
   "how fast the root line breathes (radians per second)")
TF(root_vine_amp, 0.0f, 40.0f,
   "how far the root line's vine waves above and below the line, in px")
TF(root_alarm_bright, 0.0f, 5.0f,
   "how much brighter the vine gets while a Coil is in the root zone (1 = twice as bright)")
TF(root_alarm_sway, 0.0f, 10.0f,
   "how much faster the vine sways while a Coil is in the root zone (1 = twice as fast)")
TF(root_alarm_rate, 0.0f, 20.0f,
   "how fast the vine's alarm glow comes and goes (per second)")
TF(entry_warning_time, 0.0f, 5.0f,
   "seconds before a Coil enters that its entry cell starts to pulse")
TF(entry_warning_size, 0.0f, 200.0f,
   "size of the pulsing entry warning, in px")
TF(head_halo_scale, 0.0f, 5.0f,
   "size of the glow under a Coil's head, times the head's size")
TF(head_halo_alpha, 0.0f, 1.0f,
   "strength of the glow under a Coil's head")
TF(head_eye_size, 0.0f, 40.0f,
   "size of the bright spark on the leading edge of a Coil's head, in px")
TF(lumen_dimmed_bright, 0.0f, 1.0f,
   "brightness of a lumen a Coil touched this wave (it won't be harvested)")
TF(lance_meter_height, 1.0f, 20.0f,
   "thickness of the lance's charge bar under the Pruner, in px")
TF(lance_meter_track_alpha, 0.0f, 1.0f,
   "how visible the empty part of the lance's charge bar is")
TF(combo_ring_pad, 0.0f, 100.0f,
   "space between the combo multiplier's text and the ring round it that drains with its time, in px")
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
TSECTION("Living groves, step 1: the forest breathes (2026-11-28)")
TF(grove_flow_clock, 0.0f, 40.0f,
   "how fast the backdrop's mist curls: the flow shader's clock, x real time (Neon Bulwark's nebula: 4)")
TF(grove_flow_drift, 0.0f, 0.05f,
   "how far the backdrop's mist drifts and curls, in texture units (0.008 = ~15 units)")
TF(grove_flow_breathe, 0.0f, 0.5f,
   "how much the backdrop's glow patches brighten and dim (0.07 = +-7 %)")
TF(grove_drift, 0.0f, 100.0f,
   "how far the whole backdrop sways on its slow loop, units")
TF(grove_oversize, 1.0f, 1.3f,
   "the backdrop is drawn this much bigger than the screen, so its swaying edges never show")
TF(palette_fade_time, 0.05f, 10.0f,
   "seconds the field's colours take to crossfade into the new wave's palette (from the wave intro's start)")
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
TF(root_rise_speed, 0.0f, 300.0f,
   "how fast the sparks rising from the root zone climb, units per second")
TF(root_rise_height, 0.0f, 1080.0f,
   "how high a root-zone spark climbs before it fades out, units")
TF(root_rise_alpha, 0.0f, 2.0f,
   "a root-zone spark's brightness at its start")
TSECTION("Living groves, step 2: depth layers (2026-11-28)")
TF(grove_fade_time, 0.05f, 10.0f,
   "seconds a new grove's layers take to fade in over the last grove's (from its first wave's intro)")
TF(grove_parallax_far, 0.0f, 200.0f,
   "how far the backdrop shifts against the Pruner's movement, units (the Pruner at an edge: the full amount)")
TF(grove_parallax_mid, 0.0f, 300.0f,
   "how far the giant trees shift against the Pruner's movement, units")
TF(grove_parallax_near, 0.0f, 400.0f,
   "how far the hanging tendrils shift against the Pruner's movement, units")
TF(grove_mid_brightness, 0.0f, 2.0f,
   "the giant trees' brightness")
TF(grove_near_brightness, 0.0f, 2.0f,
   "the hanging tendrils' brightness")
TF(grove_tree_height, 0.2f, 2.0f,
   "a giant tree's height, x the screen's height (the small far pair: x 0.62)")
TF(grove_tree_inset, -400.0f, 800.0f,
   "how far a giant tree's centre stands in from the screen's edge, units")
TF(grove_tendril_length, 50.0f, 1080.0f,
   "the longest hanging tendril's length, units")
TF(grove_tendril_sway, 0.0f, 0.5f,
   "how far the tendrils swing, radians")
TF(grove_tendril_sway_speed, 0.0f, 5.0f,
   "how fast the tendrils swing, radians per second")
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
TSECTION("Neon Thicket: the Pruner and its shots")
TF(pruner_speed, 0.0f, 3000.0f,
   "the Pruner's top speed, units per second")
TF(pruner_size, 8.0f, 80.0f,
   "the Pruner's collision square against crystals, units (under a cell, so it fits one-cell gaps)")
TF(pruner_edge_margin, 0.0f, 200.0f,
   "how close the Pruner's centre may get to the left, right and bottom edges, units (its drawn half-size, so it stays on screen)")
TF(pruner_hit_radius, 1.0f, 80.0f,
   "a Coil segment whose centre is this close to the Pruner destroys it, units")
TF(pruner_fire_cooldown, 0.0f, 2.0f,
   "least seconds between two shots")
TI(pruner_shots, 1, 8,
   "shots that may be in flight at once (each one back sooner = a close hit fires faster)")
TF(shot_speed, 100.0f, 8000.0f,
   "shot speed, units per second (a shot checks for hits every 16 units of its path, so any speed is safe)")
TF(pruner_dead_time, 0.0f, 6.0f,
   "seconds between the Pruner blowing up and the next one (or game over)")
TF(pruner_tilt_rate, 0.0f, 60.0f,
   "how quickly the Pruner leans into a turn, per second")
TF(pruner_tilt_angle, 0.0f, 1.5f,
   "how far it leans at full sideways speed, radians")
TF(pruner_draw_scale, 0.2f, 6.0f,
   "the Pruner's drawn height, x its collision size")
TF(pruner_blink_period, 0.02f, 2.0f,
   "seconds per blink while invulnerable after a respawn")
TF(shot_length, 1.0f, 200.0f,
   "drawn length of a shot, units")
TF(shot_width, 0.5f, 30.0f,
   "drawn width of a shot, units")
TF(shot_brightness, 0.0f, 8.0f,
   "shot brightness (x the neon colour)")
TSECTION("Neon Thicket: Coils")
TF(coil_speed, 0.5f, 59.0f,
   "Coil speed on wave 1 (Normal), cells per second")
TF(coil_speed_gain, 0.0f, 4.0f,
   "how much faster Coils get along the wave curve (0.9 = +90% at full pressure)")
TFA(difficulty_coil_speed, 4, 0.1f, 4.0f,
    "x Coil speed", "easy normal hard insane")
TI(coil_length_base, 1, 60,
   "segments of wave 1's Coil")
TI(coil_length_per_wave, 0, 10,
   "segments added to the first Coil each wave")
TI(coil_length_max, 1, 120,
   "longest first Coil")
TI(coil_waves_per_extra, 1, 50,
   "one more (half-length) Coil every this many waves")
TI(coil_count_max, 1, 8,
   "most Coils a wave brings")
TI(moth_first_wave, 1, 99,
   "the first wave Lantern Moths come in")
TF(moth_gap_min, 0.5f, 120.0f,
   "least seconds of play between two moths")
TF(moth_gap_max, 0.5f, 120.0f,
   "most seconds of play between two moths")
TI(moth_max_alive, 0, 8,
   "moths on the field at once, at most")
TF(moth_descent, 1.0f, 1000.0f,
   "how fast a moth sinks towards the root zone, px per second")
TF(moth_loop_radius, 0.0f, 300.0f,
   "size of the loops a moth flies, px")
TF(moth_loop_speed, 0.0f, 30.0f,
   "how fast a moth goes round its loop, radians per second")
TF(moth_drift, 0.0f, 2000.0f,
   "how fast a moth drifts after the Pruner once low, px per second")
TF(moth_hunt_time, 0.0f, 120.0f,
   "seconds a moth hunts in the root zone before it leaves")
TF(moth_leave_speed, 1.0f, 3000.0f,
   "how fast a moth flies off at the end, px per second")
TF(moth_hit_radius, 1.0f, 200.0f,
   "how close a shot must pass a moth to hit it, px")
TF(moth_touch_radius, 1.0f, 200.0f,
   "how close a moth must come to the Pruner to cost a life, px")
TI(score_moth, 0, 100000,
   "points for shooting a moth")
TI(score_moth_lumen, 0, 100000,
   "extra points for every lumen the moth had eaten")
TI(harvest_run_moths, 0, 8,
   "harmless moths among the lumens in a Harvest Run")
TF(moth_draw_scale, 0.1f, 6.0f,
   "a moth's drawn size (its longer side), in cells")
TF(moth_flap_speed, 0.0f, 60.0f,
   "how fast a moth's wings beat (drawing only), radians per second")
TI(wyrm_every, 1, 50,
   "every this many waves is a guardian wave: the Lattice Wyrm (5 = after four waves)")
TI(wyrm_length, 4, 64,
   "segments of the Lattice Wyrm (they alternate armour plates and cores)")
TI(wyrm_head_armour, 1, 50,
   "hits the Wyrm's head takes (the last one breaks it)")
TI(wyrm_split_head_armour, 1, 50,
   "hits the head that grows on each piece cut off the Wyrm takes")
TFA(wyrm_speed, 3, 0.1f, 5.0f,
   "the Wyrm's speed, times a Coil's, in each phase", "walking moulting frenzied")
TF(wyrm_moult_at, 0.0f, 1.0f,
   "share of its cores left when it starts to moult (and speeds up)")
TF(wyrm_frenzy_at, 0.0f, 1.0f,
   "share of its cores left when it goes frenzied")
TF(wyrm_moult_chance, 0.0f, 1.0f,
   "chance that each armour plate sheds a crystal beside it when it moults")
TI(score_wyrm_core, 0, 100000,
   "points for breaking one of the Wyrm's cores (times the combo)")
TI(score_wyrm_defeat, 0, 1000000,
   "points for destroying the whole Wyrm")
TF(wyrm_draw_scale, 0.1f, 4.0f,
   "a Wyrm plate's drawn size, in cells")
TF(wyrm_core_draw_scale, 0.1f, 4.0f,
   "a Wyrm core's drawn size, in cells (its art has a wide glow)")
TF(wyrm_head_draw_scale, 0.1f, 4.0f,
   "a Wyrm head's drawn size (its longer side), in cells")
TF(harvest_run_time, 1.0f, 120.0f,
   "seconds the Harvest Run lasts")
TF(harvest_run_density, 0.0f, 1.0f,
   "chance of a lumen in each cell above the root zone for the Harvest Run")
TI(harvest_run_score, 0, 100000,
   "points for each lumen shot in the Harvest Run")
TF(hud_boss_bar_width, 10.0f, 1900.0f,
   "width of the guardian's health bar, px")
TF(hud_boss_bar_y, 0.0f, 1080.0f,
   "height of the guardian's health bar on the screen, px")
TI(coil_entry_row, 1, 20,
   "the row Coils enter on (0 is the top; the HUD covers rows 0 and 1); the field starts with no crystals on or above it")
TF(pruner_cell_margin, 0.0f, 20.0f,
   "px around the Pruner's collision square where no crystal may grow (a shot segment's crystal, a sprout)")
TF(dash_duration, 0.0f, 1.0f,
   "seconds a slip dash lasts (the Pruner can't be hit while it dashes)")
TF(dash_speed, 0.0f, 10000.0f,
   "the Pruner's speed while it dashes, in px per second")
TF(dash_cooldown, 0.0f, 10.0f,
   "seconds from the start of one dash until the next is allowed")
TI(lance_crystals, 1, 200,
   "crystals to break to charge the lance (then a fresh FIRE press releases it)")
TF(lance_half_width, 1.0f, 200.0f,
   "half the width of the lance's beam, in px")
TI(lance_crystal_damage, 1, 10,
   "hit points the lance takes off every crystal in its column")
TF(lance_flash_time, 0.0f, 2.0f,
   "seconds the lance's beam stays on screen as it fades")
TF(trauma_lance, 0.0f, 1.0f,
   "screen shake added when the lance fires")
TF(dash_trail_life, 0.0f, 2.0f,
   "seconds the dash's after-image sparks last")
TF(coil_spawn_gap, 0.0f, 60.0f,
   "seconds between the Coils of a wave entering")
TF(coil_hit_radius, 1.0f, 80.0f,
   "a shot this close to a segment centre hits it, units")
TI(rootline_max, 0, 288,
   "the Rootline stops sprouting when the root zone holds this many crystals")
TF(coil_draw_scale, 0.2f, 4.0f,
   "drawn size of a segment, x the cell")
TF(coil_head_scale, 0.2f, 4.0f,
   "drawn size of a head, x a segment")
TF(coil_pulse_amp, 0.0f, 1.0f,
   "how much the light pulse running down a Coil brightens it")
TF(coil_pulse_speed, 0.0f, 40.0f,
   "speed of that pulse, radians per second")
TF(coil_spin_speed, -20.0f, 20.0f,
   "how fast body segments turn, radians per second")
TSECTION("Neon Thicket: crystals and the field")
TI(crystal_hp, 1, 20,
   "hits a fresh crystal takes")
TF(crystal_regrow_seconds, 0.0f, 1000.0f,
   "a damaged crystal left alone this long regrows one hit point (the living thicket; 0 = never)")
TF(field_density, 0.0f, 0.6f,
   "chance that a cell above the root zone starts with a crystal")
TF(field_density_root, 0.0f, 0.6f,
   "the same inside the root zone")
TF(bloom_radius, 0.0f, 400.0f,
   "a bloom's burst destroys Coil segments this close to its centre, units (62 = the eight cells around it)")
TI(crystal_flash_ticks, 0, 60,
   "ticks a crystal flashes after a hit")
TF(crystal_flash_bright, 0.0f, 8.0f,
   "brightness of that flash")
TF(crystal_draw_scale, 0.2f, 3.0f,
   "drawn size of a fresh crystal, x the cell")
TF(crystal_dim_min, 0.0f, 1.0f,
   "brightness of a crystal on its last hit point (x a fresh one)")
TF(crystal_small_min, 0.1f, 1.0f,
   "size of a crystal on its last hit point (x a fresh one)")
TF(crystal_halo_scale, 0.0f, 4.0f,
   "size of the glow under lumen and bloom crystals, x the crystal")
TF(lumen_pulse_speed, 0.0f, 30.0f,
   "how fast lumen crystals pulse, radians per second")
TF(bloom_pulse_speed, 0.0f, 30.0f,
   "how fast bloom crystals throb, radians per second")
TF(vector_line_width, 0.5f, 20.0f,
   "line width of the vector shapes (GRAPHICS = VECTORS), units")
TF(background_brightness, 0.0f, 2.0f,
   "the grove backdrop's brightness behind the field")
TSECTION("Neon Thicket: scoring, lives and feel")
TI(score_head, 0, 100000,
   "points for a Coil head")
TI(score_segment, 0, 100000,
   "points for a body segment")
TI(score_crystal, 0, 100000,
   "points for destroying a crystal")
TI(score_lumen, 0, 100000,
   "points for each lumen crystal harvested when a wave is cleared")
TF(combo_window, 0.0f, 10.0f,
   "seconds after shooting a segment in which the next one raises the combo")
TI(combo_max, 1, 99,
   "highest combo multiplier (segment and head points are multiplied by it)")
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
TF(demo_label_y, 0.0f, 400.0f,
   "the middle of the DEMO line, units from the top (the empty row between the HUD and the Coils' entry row)")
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
TF(trauma_decay, 0.0f, 10.0f,
   "how fast screen shake (trauma) fades, per second")
TF(trauma_segment, 0.0f, 1.0f,
   "shake from shooting a body segment")
TF(trauma_head, 0.0f, 1.0f,
   "shake from shooting a head")
TF(trauma_bloom, 0.0f, 1.0f,
   "shake from a bloom bursting")
TF(trauma_death, 0.0f, 1.0f,
   "shake when the Pruner is destroyed")
TI(hitstop_head, 0, 30,
   "ticks the game freezes when a Coil head is shot (3 = 1/20 s; 0 = none)")
TF(shake_max, 0.0f, 100.0f,
   "the furthest full shake moves the screen, units")

TSECTION("The Sower, the Blight Wisp and the Weaver (M7, 2026-11-28)")
TI(sower_first_wave, 1, 999, "the first wave a Sower may come in")
TF(sower_gap_min, 0.5f, 300.0f, "seconds of play between Sowers, at least")
TF(sower_gap_max, 0.5f, 300.0f, "seconds of play between Sowers, at most")
TI(sower_max_alive, 0, 4, "Sowers on the field at once, at most")
TF(sower_speed, 0.0f, 1000.0f, "a Sower's drifting speed, units per second")
TF(sower_life, 0.5f, 120.0f, "seconds a Sower drifts before it leaves")
TF(sower_drop_gap, 0.1f, 30.0f, "seconds between a Sower's seeds")
TF(sower_hit_radius, 1.0f, 200.0f, "how close a shot must pass to hit a Sower, units")
TF(sower_size, 1.0f, 400.0f, "a Sower's drawn size, units")
TF(seed_sprout_time, 0.1f, 30.0f, "seconds before a seed sprouts into a crystal")
TF(seed_size, 1.0f, 200.0f, "a seed's drawn size when it is about to sprout, units")
TI(score_sower, 0, 100000, "points for shooting a Sower")
TI(score_seed, 0, 100000, "points for shooting a seed before it sprouts")
TI(wisp_first_wave, 1, 999, "the first wave a Blight Wisp may come in (Ember Hollow's first)")
TF(wisp_gap_min, 0.5f, 300.0f, "seconds of play between Wisps, at least")
TF(wisp_gap_max, 0.5f, 300.0f, "seconds of play between Wisps, at most")
TI(wisp_max_alive, 0, 4, "Wisps on the field at once, at most")
TF(wisp_speed, 0.0f, 1000.0f, "a Wisp's speed across the field, units per second")
TF(wisp_amplitude, 0.0f, 400.0f, "how far a Wisp's sine path swings up and down, units")
TF(wisp_wave_speed, 0.0f, 20.0f, "how fast a Wisp's sine path swings, radians per second")
TF(wisp_infect_chance, 0.0f, 1.0f, "the chance a Wisp infects a crystal it passes over")
TF(wisp_hit_radius, 1.0f, 200.0f, "how close a shot must pass to hit a Wisp, units")
TF(wisp_size, 1.0f, 400.0f, "a Wisp's drawn size, units")
TI(score_wisp, 0, 100000, "points for shooting a Wisp")
TF(blight_spread_time, 0.1f, 60.0f, "seconds between blight spreading: each time one blighted crystal infects a neighbour")
TI(blight_max, 0, 1296, "blighted crystals at once, at most (the blight stops spreading there)")
TI(score_cleanse, 0, 100000, "points for each blighted crystal a shot cleanses")
TF(frenzy_time, 0.0f, 60.0f, "seconds a Coil stays frenzied after its head touches blight")
TF(frenzy_speed, 1.0f, 5.0f, "a frenzied Coil's speed, x its own")
TI(weaver_first_wave, 1, 999, "the first wave a Weaver may come in (Tidelight Reef's first)")
TF(weaver_every_min, 0.5f, 300.0f, "seconds of play between Weavers, at least")
TF(weaver_every_max, 0.5f, 300.0f, "seconds of play between Weavers, at most")
TI(weaver_max_alive, 0, 4, "Weavers on the field at once, at most")
TI(weaver_max_threads, 0, 8, "threads on the field at once, at most (no Weaver comes while there are this many)")
TF(weaver_speed, 0.0f, 2000.0f, "a Weaver's flying speed, units per second")
TF(weaver_spin_time, 0.1f, 30.0f, "seconds a Weaver spins at its gap before the thread is made (it can be shot then)")
TI(weaver_span_min, 1, 40, "the shortest gap a Weaver spins across, empty cells between its anchors")
TI(weaver_span_max, 1, 40, "the longest gap a Weaver spins across, empty cells between its anchors")
TF(weaver_hit_radius, 1.0f, 200.0f, "how close a shot must pass to hit a Weaver, units")
TF(weaver_size, 1.0f, 400.0f, "a Weaver's drawn size, units")
TI(score_weaver, 0, 100000, "points for shooting a Weaver")
TI(score_thread_cut, 0, 100000, "points for cutting a thread (breaking an anchor crystal)")

TSECTION("The rest of the living thicket and the Coil types (M6 / M7, 2026-11-28)")
TI(thorn_hp, 1, 50, "hits a thorn crystal takes (it never regrows, and nothing grows on its square until the next grove)")
TI(mirror_hp, 1, 20, "hits a mirror crystal takes from bloom bursts and the lance (a shot reflects off it instead)")
TFA(grove_lumen_chance, 5, 0.0f, 1.0f, "share of the starting crystals that are lumen (harvested for points when a wave is cleared)", "glasswood ember_hollow tidelight_reef circuit_orchard duskheart")
TFA(grove_bloom_chance, 5, 0.0f, 1.0f, "share of a grove's crystals that are blooms (they burst when destroyed)", "glasswood ember_hollow tidelight_reef circuit_orchard duskheart")
TFA(grove_mirror_chance, 5, 0.0f, 1.0f, "share of a grove's crystals (above the root zone) that are mirrors", "glasswood ember_hollow tidelight_reef circuit_orchard duskheart")
TFA(grove_thorn_chance, 5, 0.0f, 1.0f, "share of a grove's crystals (above the root zone) that are thorns", "glasswood ember_hollow tidelight_reef circuit_orchard duskheart")
TI(transmute_flash_ticks, 0, 255, "ticks a crystal flashes when a new grove changes its kind")
TFA(coil_armoured_chance, 5, 0.0f, 1.0f, "chance that a Coil of a wave is an Armoured Coil (the three chances of a grove add up to 1 at most)", "glasswood ember_hollow tidelight_reef circuit_orchard duskheart")
TFA(coil_phase_chance, 5, 0.0f, 1.0f, "chance that a Coil of a wave is a Phase Coil", "glasswood ember_hollow tidelight_reef circuit_orchard duskheart")
TFA(coil_root_chance, 5, 0.0f, 1.0f, "chance that a Coil of a wave is a Root Coil", "glasswood ember_hollow tidelight_reef circuit_orchard duskheart")
TI(armoured_plate_hits, 1, 20, "hits the plate on an Armoured Coil's head takes before the head itself can be shot")
TI(armoured_split_plate_hits, 0, 20, "hits the plate takes on the new head that grows when an Armoured Coil is cut in the middle (0 = none)")
TF(phase_wave_speed, 0.0f, 60.0f, "how fast a Phase Coil's ghost wave runs down it, segments per second")
TI(phase_wave_period, 2, 64, "segments from the start of one ghost band of a Phase Coil to the next")
TI(phase_wave_width, 1, 63, "segments in one ghost band (shots pass through them)")
TF(phase_ghost_alpha, 0.0f, 1.0f, "how solid a ghost segment is drawn (1 = like the others)")
TF(root_coil_speed, 0.1f, 4.0f, "a Root Coil's speed, times a Coil's (it frenzies itself on the blight it leaves)")
TF(mirror_glint_speed, 0.0f, 30.0f, "how fast the glint runs across a mirror crystal (drawing only), radians per second")

TSECTION("Rewards and craft: capsules, weapons, specials, upgrades, Elites, the three craft (M7 / M8, 2026-11-28)")
TFA(capsule_chance, 4, 0.0f, 1.0f, "chance that a creature drops a capsule when it is shot (an Elite and a guardian always drop one)", "moth sower wisp weaver")
TF(capsule_special_chance, 0.0f, 1.0f, "share of the capsules that hold a special (the rest: one of the three weapons)")
TF(capsule_fall_speed, 10.0f, 2000.0f, "how fast a capsule sinks towards the root zone, units per second")
TF(capsule_ground_time, 0.5f, 120.0f, "seconds a capsule lies in the root zone before it fades")
TF(capsule_blink_time, 0.0f, 30.0f, "seconds before it fades that a lying capsule blinks")
TF(capsule_pickup_radius, 1.0f, 400.0f, "how close the Pruner must come to take a capsule, units")
TF(capsule_size, 1.0f, 400.0f, "a capsule's drawn size, units")
TI(score_capsule, 0, 100000, "points for picking up a capsule")
TI(score_capsule_spare, 0, 100000, "extra points for a special capsule picked up when all three slots are full")
TF(weapon_time, 1.0f, 300.0f, "seconds a capsule weapon lasts (the same capsule again refills it and adds a level)")
TI(weapon_death_levels, 0, 3, "levels the capsule weapon loses when a life is lost (3 = it is gone)")
TIA(rapid_extra_shots, 3, 0, 8, "RAPID: extra shots that may be in flight at once", "level_1 level_2 level_3")
TFA(rapid_shot_speed, 3, 0.1f, 4.0f, "RAPID: x the shot's speed", "level_1 level_2 level_3")
TIA(spread_shots, 3, 1, 7, "SPREAD: shots in one fan (an odd number: one straight, the rest in pairs to its sides)", "level_1 level_2 level_3")
TFA(spread_angle, 3, 0.0f, 60.0f, "SPREAD: degrees between neighbouring shots of the fan", "level_1 level_2 level_3")
TIA(spread_extra_shots, 3, 0, 8, "SPREAD: extra straight shots that may be in flight at once", "level_1 level_2 level_3")
TFA(lance_plus_charge, 3, 0.05f, 1.0f, "LANCE+: x the crystals the lance needs to charge", "level_1 level_2 level_3")
TFA(lance_plus_width, 3, 1.0f, 10.0f, "LANCE+: x the width of the lance's beam", "level_1 level_2 level_3")
TF(prune_flash_time, 0.0f, 5.0f, "seconds the Prune Wave's sweep of light is drawn")
TI(mine_segments, 1, 64, "segments a Coil loses from its head when the head touches a Seed Mine")
TF(mine_radius, 1.0f, 400.0f, "how close a Coil head must come to trip a Seed Mine, units")
TF(mine_life, 1.0f, 600.0f, "seconds a Seed Mine lies before it withers")
TF(mine_size, 1.0f, 400.0f, "a Seed Mine's drawn size, units")
TF(stasis_time, 0.1f, 60.0f, "seconds STASIS holds the Coils still")
TF(burst_radius, 10.0f, 2000.0f, "how far from the Pruner a Lumen Burst reaches, units")
TI(burst_crystal_damage, 0, 20, "hits a Lumen Burst takes off every crystal in its reach")
TF(burst_flash_time, 0.0f, 5.0f, "seconds a Lumen Burst's flash is drawn")
TF(drone_time, 1.0f, 300.0f, "seconds the Guardian drone flies")
TF(drone_radius, 10.0f, 600.0f, "how far from the Pruner the drone orbits, units")
TF(drone_spin, 0.0f, 60.0f, "how fast the drone orbits, radians per second")
TF(drone_hit_radius, 1.0f, 400.0f, "how close the drone must pass to a segment to destroy it, units")
TF(drone_hit_gap, 0.0f, 10.0f, "seconds between two hits of the drone")
TF(drone_size, 1.0f, 400.0f, "the drone's drawn size, units")
TFA(upgrade_step, 9, 0.0f, 10.0f, "what ONE level of each upgrade adds: shots in flight; share of shot speed; share of Pruner speed; share off the dash cooldown; share off the lance's crystals; seconds of combo window; lives; share of capsule time; share of lumen points", "shot shot_speed speed dash lance combo life capsules lumens")
TIA(upgrade_max, 9, 0, 9, "how many levels of each upgrade a run can take", "shot shot_speed speed dash lance combo life capsules lumens")
TF(upgrade_input_delay, 0.0f, 10.0f, "seconds into CHOOSE 1 OF 3 before FIRE takes a card (FIRE is still held from the Harvest Run)")
TF(upgrade_choice_time, 0.0f, 600.0f, "seconds after which the card under the cursor is taken anyway (0 = wait for ever)")
TF(upgrade_card_y, 0.0f, 1080.0f, "the middle of the upgrade cards, px")
TF(upgrade_card_width, 50.0f, 900.0f, "width of one upgrade card, px")
TF(upgrade_card_height, 50.0f, 900.0f, "height of one upgrade card, px")
TF(upgrade_card_gap, 0.0f, 400.0f, "gap between two upgrade cards, px")
TI(elite_first_wave, 1, 999, "the first wave in which a creature may come as an Elite")
TF(elite_chance, 0.0f, 1.0f, "chance that a creature arriving (from elite_first_wave) is an Elite")
TI(elite_hits, 1, 50, "shots an Elite takes (the lance still destroys it at once)")
TF(elite_scale, 1.0f, 5.0f, "x an Elite's drawn size and the radius a shot hits it at")
TF(elite_score, 1.0f, 100.0f, "x the points an Elite is worth")
TFA(ship_speed, 3, 0.1f, 4.0f, "x the Pruner's speed, per craft", "pruner sickle mattock")
TFA(ship_dash_cooldown, 3, 0.1f, 4.0f, "x the dash cooldown, per craft (below 1: it dashes more often)", "pruner sickle mattock")
TFA(ship_shot_speed, 3, 0.1f, 4.0f, "x the shot's speed, per craft (below 1: each shot is in flight longer, so it fires less often)", "pruner sickle mattock")
TIA(ship_extra_shots, 3, 0, 8, "extra shots that may be in flight at once, per craft", "pruner sickle mattock")
TFA(ship_hit_radius, 3, 0.1f, 4.0f, "x how near a Coil or a moth must come to destroy the Pruner, per craft (its size)", "pruner sickle mattock")
TFA(ship_draw_scale, 3, 0.1f, 4.0f, "x the drawn size, per craft", "pruner sickle mattock")
TI(ship_unlock_wave, 1, 999, "the wave whose start unlocks the Mattock (11: Tidelight Reef)")
TF(hud_weapon_x, 0.0f, 1920.0f, "x of the capsule weapon in the top strip, px")
TF(hud_slots_x, 0.0f, 1920.0f, "x of the first special slot in the top strip, px")
TF(hud_icon_size, 4.0f, 200.0f, "size of the weapon and special icons in the top strip, px")
TI(demo_capsule_rows, 0, 27, "the demo bot goes for a lying capsule while the lowest Coil is at least this many rows above the root zone")
TF(controls_row_height, 30.0f, 120.0f, "row height of the controls menu, px")
TF(launch_ship_x, 0.0f, 1920.0f, "x of the craft preview on the launch screen, px")
TF(launch_ship_y, 0.0f, 1080.0f, "y of the craft preview on the launch screen, px")
TF(launch_ship_size, 10.0f, 600.0f, "height of the craft in the launch screen's preview, px")
TF(launch_ship_text_size, 8.0f, 80.0f, "text size of the lines under the craft preview, px")
TF(launch_locked_alpha, 0.0f, 1.0f, "how bright a locked craft is drawn in the preview")
TSECTION("Grove guardians (M8): what they share, the Bloom Matriarch, the Abyss Lantern, Tanglewood, the Blight Heart; and the music gains")
TIA(boss_hp, 4, 1, 500, "hits on its weak point a guardian takes", "matriarch lantern tanglewood heart")
TFA(boss_phase_at, 2, 0.0f, 1.0f, "share of its health left at which a guardian enters its second and its third phase", "second third")
TI(boss_lance_damage, 0, 100, "hits of health the lance takes off a guardian (open or closed)")
TI(boss_score_hit, 0, 100000, "points for each hit on a guardian's weak point")
TIA(boss_score_defeat, 4, 0, 1000000, "points for beating a guardian", "matriarch lantern tanglewood heart")
TFA(boss_coil_gap, 3, 1.0f, 120.0f, "seconds between the Coils a guardian calls", "phase_1 phase_2 phase_3")
TIA(boss_coil_length, 3, 1, 32, "segments of a Coil a guardian calls", "phase_1 phase_2 phase_3")
TI(boss_coil_cap, 0, 256, "a guardian calls no Coil while this many segments are still on the field")
TF(boss_first_coil, 0.0f, 4.0f, "x boss_coil_gap: how long before a guardian's first Coil")
TF(boss_flash_time, 0.0f, 2.0f, "seconds a guardian flashes when hurt")
TF(boss_intro_fade, 0.05f, 10.0f, "seconds a guardian takes to fade in on its intro card")
TF(matriarch_y, 0.0f, 1080.0f, "y of the Bloom Matriarch's middle, px")
TF(matriarch_sway, 0.0f, 900.0f, "how far the Matriarch sways to each side, px")
TF(matriarch_sway_speed, 0.0f, 10.0f, "how fast the Matriarch sways (radians a second)")
TF(matriarch_shield_radius, 10.0f, 600.0f, "reach of the Matriarch's closed petals: shots this near glance off, px")
TF(matriarch_core_radius, 5.0f, 600.0f, "size of the Matriarch's heart: where a shot counts while the petals are open, px")
TFA(matriarch_open_time, 3, 0.2f, 60.0f, "seconds the Matriarch's petals stay open", "phase_1 phase_2 phase_3")
TFA(matriarch_closed_time, 3, 0.2f, 60.0f, "seconds the Matriarch's petals stay closed", "phase_1 phase_2 phase_3")
TIA(matriarch_volley, 3, 0, 16, "seeds the Matriarch throws each time its petals close", "phase_1 phase_2 phase_3")
TF(matriarch_seed_speed, 10.0f, 4000.0f, "speed of the Matriarch's seeds, px a second")
TF(matriarch_seed_radius, 2.0f, 200.0f, "how near a shot must come to a flying seed, px")
TF(matriarch_draw_size, 10.0f, 1000.0f, "drawn width of the Matriarch's flower, px")
TF(lantern_y, 0.0f, 1080.0f, "y of the Abyss Lantern's body, px")
TF(lantern_drift, 0.0f, 960.0f, "how far the Lantern drifts to each side of the middle, px")
TF(lantern_drift_speed, 0.0f, 10.0f, "how fast the Lantern drifts (radians a second)")
TF(lantern_bob, 0.0f, 400.0f, "how far the Lantern bobs up and down, px")
TF(lantern_lure_drop, 0.0f, 800.0f, "how far under its body the Lantern's lure hangs, px")
TF(lantern_lure_swing, 0.0f, 600.0f, "how far the lure swings to each side, px")
TF(lantern_lure_radius, 5.0f, 400.0f, "size of the lure: where a shot counts, px")
TF(lantern_lit_time, 0.5f, 120.0f, "seconds the lure stays lit if it isn't hit enough to hide first")
TIA(lantern_hide_hits, 3, 1, 100, "hits on the lit lure after which the Lantern hides", "phase_1 phase_2 phase_3")
TFA(lantern_hide_time, 3, 0.2f, 60.0f, "seconds the Lantern stays hidden (lure out, nothing can hurt it)", "phase_1 phase_2 phase_3")
TFA(lantern_dark, 3, 0.0f, 1.0f, "how dark the field is while the Lantern lives (1 = black away from any light)", "phase_1 phase_2 phase_3")
TF(lantern_dark_hidden, 0.0f, 1.0f, "how much darker still while the Lantern hides")
TF(lantern_dark_rate, 0.01f, 20.0f, "how fast the dark comes and goes (per second)")
TI(lantern_pull_rows, 1, 20, "rows of crystals the Lantern pulls sideways each time it hides")
TIA(lantern_pull_cells, 3, 0, 24, "cells those rows slide", "phase_1 phase_2 phase_3")
TF(lantern_pull_warn, 0.1f, 20.0f, "seconds the rows are lit as a warning before they slide")
TF(lantern_light_lure, 10.0f, 2000.0f, "radius of the light round the lit lure, px")
TF(lantern_light_pruner, 10.0f, 2000.0f, "radius of the light round the Pruner in the dark, px")
TF(lantern_light_small, 10.0f, 2000.0f, "radius of the light round a shot, a lumen, a Coil head or a capsule in the dark, px (a Coil's body: 0.7 of it)")
TF(lantern_draw_size, 10.0f, 1000.0f, "drawn height of the Lantern's body, px")
TF(tangle_y, 0.0f, 1080.0f, "y of Tanglewood's core before any vine is cut, px")
TF(tangle_core_radius, 5.0f, 600.0f, "size of Tanglewood's core: where a shot counts (or glances off), px")
TIA(tangle_vines, 3, 0, 6, "vines Tanglewood may have growing at once", "phase_1 phase_2 phase_3")
TFA(tangle_vine_gap, 3, 0.2f, 120.0f, "seconds between new vines", "phase_1 phase_2 phase_3")
TFA(tangle_grow_time, 3, 0.05f, 20.0f, "seconds a vine takes to grow one cell", "phase_1 phase_2 phase_3")
TIA(tangle_root_hits, 3, 1, 50, "shots a vine's root takes before it is cut", "phase_1 phase_2 phase_3")
TF(tangle_root_radius, 5.0f, 200.0f, "how near a shot must come to a vine's root, px")
TF(tangle_open_time, 0.2f, 60.0f, "seconds Tanglewood's core can be hurt after a vine is cut")
TI(tangle_sink_max, 0, 16, "rows the core sinks at most (one for each vine cut)")
TF(tangle_sink_rate, 0.1f, 60.0f, "how fast the core eases down to its row (per second)")
TI(tangle_thorns, 0, 12, "thorn crystals a vine leaves across the top of the root zone when it gets there")
TF(tangle_wither_chance, 0.0f, 1.0f, "chance that each cell of a cut vine turns into a crystal")
TF(tangle_weaver_chance, 0.0f, 1.0f, "chance that a new vine brings a Weaver (from Tanglewood's second phase)")
TI(score_vine, 0, 100000, "points for cutting a vine at its root")
TF(tangle_draw_size, 10.0f, 1000.0f, "drawn width of Tanglewood's core, px")
TF(heart_y, 0.0f, 1080.0f, "y of the Blight Heart, px")
TF(heart_radius, 5.0f, 600.0f, "size of the Blight Heart: where a shot counts (or glances off), px")
TI(heart_rings, 1, 6, "rings of the field round the Heart that must be healed to open it")
TF(heart_ring_first, 0.0f, 20.0f, "how far from the Heart the innermost ring begins, cells")
TF(heart_ring_width, 0.5f, 20.0f, "width of each ring, cells")
TFA(heart_pulse_gap, 3, 0.2f, 60.0f, "seconds between the Heart's pulses of blight", "phase_1 phase_2 phase_3")
TIA(heart_pulse_count, 3, 0, 40, "crystals each pulse blights in the active ring", "phase_1 phase_2 phase_3")
TIA(heart_cleanse_need, 3, 1, 100, "blighted crystals to cleanse in a ring to heal it", "phase_1 phase_2 phase_3")
TF(heart_open_time, 0.2f, 60.0f, "seconds the Heart stays open once every ring is healed")
TF(heart_draw_size, 10.0f, 1000.0f, "drawn width of the Blight Heart, px")
TFA(music_gain, 11, 0.0f, 2.0f, "x the volume of each music track, so they all sound as loud (the Wyrm's is 2.5 dB hotter than the other guardians')", "menu glasswood ember_hollow tidelight_reef circuit_orchard duskheart wyrm matriarch abyss_lantern tanglewood blight_heart")
TI(demo_guardian_rows, 0, 27, "the demo bot aims at a guardian while the lowest Coil is at least this many rows above the root zone")

TSECTION("Modes (M10): Classic's loops, the Endless / Daily generator, the grove modifiers")
TI(classic_loop_length, 0, 10, "Classic, each time round the hand-made waves: segments added to every Coil (up to coil_length_max)")
TF(classic_loop_speed, 0.0f, 1.0f, "Classic, each time round the hand-made waves: this much more Coil speed (0.08 = 8% a loop)")
TI(classic_victory_bonus, 0, 1000000, "points when Classic's last guardian is beaten (x the times round so far, x the difficulty)")
TF(classic_victory_time, 0.0f, 30.0f, "seconds THE THICKET IS QUIET stays on screen")
TI(endless_modifier_first_grove, 1, 100, "Endless and Daily: the first grove of a game that has a modifier (2 = the opening grove is plain)")
TF(endless_modifier_chance, 0.0f, 1.0f, "Endless and Daily: chance that a grove (from endless_modifier_first_grove) has a modifier")
TI(endless_length_jitter, 0, 6, "Endless and Daily: a wave's first Coil is up to this many segments longer or shorter than the wave curve says")
TF(endless_speed_jitter, 0.0f, 0.5f, "Endless and Daily: a wave's Coils are up to this much faster or slower (0.06 = 6%)")
TF(mod_dark, 0.0f, 1.0f, "DARK GROVE: how dark the field is away from any light (0 = not at all, 1 = black)")
TF(mod_dark_rate, 0.05f, 20.0f, "DARK GROVE: how fast the dark comes on and lifts (per second)")
TF(mod_dark_light, 50.0f, 2000.0f, "DARK GROVE: radius of the Pruner's light, px")
TF(mod_overgrowth_regrow, 1.0f, 10.0f, "OVERGROWTH: x how fast a damaged crystal heals")
TI(mod_overgrowth_sprouts, 1, 6, "OVERGROWTH: crystals the Rootline sprouts each time a Coil turns back at the bottom")
TI(mod_swarm_split, 1, 4, "SWARM: Coils each Coil of a wave becomes (each 1 / this as long)")
TI(mod_swarm_min_length, 1, 20, "SWARM: the shortest a split Coil can be, segments")
TI(mod_brittle_hp, 1, 10, "BRITTLE: hits a crystal takes (thorns keep their own)")
TF(mod_frenzy_time, 0.0f, 60.0f, "FRENZY: seconds a Coil stays frenzied after it comes in")
TF(hiscores_ship_x, 0.0f, 1920.0f, "high-score table: left edge of the CRAFT column (units)")

/* Living groves steps 3 and 4 (2026-11-28): the video loops, life out in the forest, the forest's reactions. */
TF(video_title_alpha, 0.0f, 1.0f, "the title and menus: how much the title loop covers the plain background (1 = fully)")
TF(video_title_brightness, 0.0f, 3.0f, "the title loop's brightness (1 = as made)")
TF(video_loop_alpha, 0.0f, 1.0f, "a grove's backdrop loop laid over its painted backdrop (0 = off, 1 = the loop alone: it is softer than the painting)")
TF(video_loop_brightness, 0.0f, 3.0f, "the backdrop loop's brightness, x the backdrop's own (the loops are a little darker than the paintings)")
TF(video_intro_alpha, 0.0f, 1.0f, "a grove's intro clip over its first wave's card (0 = off)")
TF(video_boss_alpha, 0.0f, 1.0f, "a guardian's entrance clip over its card (0 = off)")
TF(video_once_fade, 0.05f, 2.0f, "seconds an intro or entrance clip fades in and out")
TF(video_once_brightness, 0.0f, 3.0f, "intro and entrance clips' brightness (1 = as made)")
TF(life_ray_period, 5.0f, 600.0f, "seconds between one sky-ray setting out and the next")
TF(life_ray_time, 5.0f, 600.0f, "seconds a sky-ray takes to cross the screen")
TF(life_ray_width, 100.0f, 3000.0f, "a sky-ray's width, units")
TF(life_ray_alpha, 0.0f, 1.0f, "a sky-ray's brightness (0 = none)")
TF(life_ray_beat, 0.1f, 10.0f, "a sky-ray's wing-beat, radians per second")
TF(life_ray_trail, 0.0f, 1.0f, "the sparks a sky-ray sheds behind it: brightness (0 = none)")
TF(life_leaf_size, 8.0f, 300.0f, "a falling glass leaf's height, units")
TF(life_leaf_speed, 5.0f, 300.0f, "how fast glass leaves fall, units per second")
TF(life_leaf_sway, 0.0f, 400.0f, "how far a falling leaf drifts from side to side, units")
TF(life_leaf_alpha, 0.0f, 1.0f, "a falling leaf's brightness (0 = none)")
TF(life_shaft_alpha, 0.0f, 1.0f, "the swinging shafts of light's brightness (0 = none)")
TF(life_shaft_width, 20.0f, 1500.0f, "a light shaft's width, units")
TF(life_shaft_swing, 0.0f, 1.0f, "how far a light shaft swings, radians")
TF(life_shaft_speed, 0.0f, 2.0f, "how fast a light shaft swings, radians per second")
TF(react_ripple_time, 0.2f, 10.0f, "seconds a ripple of light takes to cross the forest (a guardian arriving, a wave cleared)")
TF(react_ripple_alpha, 0.0f, 1.0f, "a ripple's brightness (0 = none)")
TF(react_sweep_alpha, 0.0f, 1.0f, "the harvest's sweep of light across the field: brightness (0 = none)")
TF(react_trail_alpha, 0.0f, 1.0f, "the light a Coil's head casts on the forest behind the field (0 = none)")
TF(react_trail_size, 10.0f, 800.0f, "radius of that light, units")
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

/* More power-ups (2026-11-28): head and clear drops with a pity clock, PIERCE, ARC, SHIELD and the four SURGEs. */
TF(capsule_head_chance, 0.0f, 1.0f, "chance that destroying a Coil HEAD drops a capsule")
TF(capsule_pity_rate, 0.0f, 1.0f, "added to that chance for every second of play since a capsule last dropped (so a long dry spell ends)")
TF(capsule_pity_max, 0.0f, 1.0f, "the most a head's drop chance can grow to")
TF(capsule_clear_chance, 0.0f, 1.0f, "chance that clearing a wave WITHOUT losing a life drops a capsule")
TF(capsule_surge_chance, 0.0f, 1.0f, "share of ordinary capsule drops that are a SURGE (rare, short, game-changing)")
TF(capsule_surge_elite, 0.0f, 1.0f, "the same for the capsule an Elite drops")
TFA(surge_time, 4, 1.0f, 120.0f, "seconds each SURGE lasts", "overdrive chain_reaction lance_storm ghost_form")
TI(overdrive_extra_shots, 0, 12, "OVERDRIVE: extra shots that may be in flight at once")
TF(overdrive_shot_speed, 0.1f, 4.0f, "OVERDRIVE: x the shot speed")
TF(overdrive_cooldown, 0.05f, 1.0f, "OVERDRIVE: x the time between shots (smaller = faster fire)")
TF(overdrive_score, 1.0f, 10.0f, "OVERDRIVE: x every score while it lasts")
TI(overdrive_pierce, 0, 8, "OVERDRIVE: segments each shot goes through")
TF(chain_radius, 10.0f, 1000.0f, "CHAIN REACTION: how far a blast reaches, units")
TF(beam_gap, 0.05f, 5.0f, "LANCE STORM: seconds between two beams")
TIA(pierce_count, 3, 0, 12, "PIERCE: segments a shot goes through", "level_1 level_2 level_3")
TI(arc_segments, 1, 12, "ARC: segments one strike reaches (at most 12)")
TF(arc_range, 10.0f, 3000.0f, "ARC: how far from the Pruner it reaches, units")
TF(shield_time, 1.0f, 300.0f, "SHIELD: seconds it holds if nothing hits the Pruner")
TF(shield_invuln, 0.0f, 10.0f, "SHIELD: seconds the Pruner can not be hurt after it absorbs a hit")
TF(hud_surge_y, 0.0f, 1080.0f, "y of the SURGE bar under the HUD strip, units")
TF(hud_surge_width, 50.0f, 1500.0f, "width of the SURGE bar, units")
