/* =============================================================================
 * game/tuning_list.h: the NAME, RANGE and MEANING of every one of this
 * game's tuned numbers
 *
 * Part of the GAME MANIFEST. The VALUES live in data/tuning.cfg: the one
 * place to change them. At build time tools/bake_tuning.py checks the file
 * against this list and bakes it into the program; a Debug build re-reads
 * it while playing (F7). The code reads a number as tune.name (core/tuning.h).
 * The engine's own numbers (menus, the HUD's text size and margin, the
 * difficulty levels, player_shots) are in core/tuning_kit_list.h with
 * defaults in core/tuning_kit.cfg; data/tuning.cfg changes one by giving it
 * a value, without a line here.
 *
 *     TF(name, min, max, "what it means")   a float
 *     TI(name, min, max, "what it means")   an int
 *     (TFA / TIA: a row of numbers, one per difficulty or craft: sample/)
 *
 * min and max are guard rails against typos (the build stops with a
 * message), not design limits. Distances are in game units (the screen is
 * 1920 x 1080), times in seconds, speeds in units per second.
 *
 * YOUR GAME: a new number is a line here AND a "name = value" line in
 * data/tuning.cfg (the build says if one is missing).
 *
 * An "X-macro" list: no #pragma once on purpose. It is #included several
 * times, each time with TF and TI defined differently: tuning.h turns every
 * line into a struct field, tuning.c into a row of the name/range table.
 * ============================================================================= */

#ifndef TSECTION
#define TSECTION(title)
#endif

TSECTION("Game flow and scoring")
TF(wave_intro_time, 0.0f, 10.0f,
   "seconds of WAVE n / GET READY before the wave starts")
TF(wave_clear_time, 0.0f, 10.0f,
   "seconds of WAVE CLEAR before the next wave")
TF(game_over_input_delay, 0.0f, 10.0f,
   "seconds of GAME OVER before FIRE plays again")
TF(combo_window, 0.0f, 10.0f,
   "seconds after a kill in which the next one raises the combo")
TI(combo_max, 1, 99,
   "highest combo multiplier (enemy points are multiplied by it)")
TI(score_enemy, 0, 100000,
   "points for an enemy (times the combo)")
TI(wave_clear_bonus, 0, 100000,
   "points for clearing a wave, times the wave number")
TI(extra_life_every, 0, 10000000,
   "an extra life every this many points (0 = never)")
TI(lives_max, 1, 99,
   "most lives that can be held")

TSECTION("The room and the camera")
TF(room_cell, 16.0f, 128.0f,
   "the side of one cell of the room, units (the room is 36 x 22 cells)")
TF(camera_rate, 0.0f, 60.0f,
   "how quickly the camera catches up with the player, share of the gap per second")

TSECTION("The player and his shots")
TF(player_speed, 0.0f, 1200.0f,
   "walking speed, units per second (keep it under room_cell x 60: one tick never crosses a cell)")
TF(player_size, 8.0f, 64.0f,
   "his size, units (the box the walls stop; the drawn body)")
TF(player_hit_radius, 1.0f, 200.0f,
   "an enemy whose middle comes this close to his hurts him, units")
TF(player_fire_cooldown, 0.0f, 2.0f,
   "least seconds between two shots")
TF(player_dead_time, 0.0f, 6.0f,
   "seconds between being hit and coming back (or game over)")
TF(player_blink_period, 0.02f, 2.0f,
   "seconds per blink while invulnerable after coming back")
TF(mouse_aim_hold, 0.0f, 30.0f,
   "seconds the mouse keeps aiming after it was last moved or clicked; then he aims the way he walks")
TF(shot_speed, 100.0f, 6000.0f,
   "shot speed, units per second")
TF(shot_length, 1.0f, 200.0f,
   "drawn length of a shot, units")
TF(shot_width, 0.5f, 30.0f,
   "drawn width of a shot, units")
TF(shot_brightness, 0.0f, 8.0f,
   "shot brightness (x the neon colour)")

TSECTION("The enemies and their waves")
TI(enemy_count_base, 1, 48,
   "enemies in wave 1")
TI(enemy_count_per_wave, 0, 16,
   "more enemies each wave after the first")
TI(enemy_count_max, 1, 48,
   "the most enemies a wave brings (the pool holds 48)")
TF(enemy_spawn_gap, 0.0f, 10.0f,
   "seconds between two enemies coming in")
TF(enemy_speed, 0.0f, 1000.0f,
   "walking speed in wave 1 on Normal, units per second (x 0.8..1.2 each)")
TF(enemy_speed_gain, 0.0f, 10.0f,
   "x how much faster enemies walk when the wave pressure is at its top (1 = twice as fast)")
TF(enemy_size, 8.0f, 128.0f,
   "an enemy's size, units (the box the walls stop; a shot this close to its middle hits)")
TI(enemy_hp, 1, 20,
   "hits an enemy takes")
TF(enemy_flash_time, 0.0f, 1.0f,
   "seconds an enemy flashes when hit")
TF(enemy_flash_brightness, 0.0f, 8.0f,
   "its brightness while it flashes (x its colour)")
TF(gate_safe_distance, 0.0f, 2000.0f,
   "no enemy comes in at a gate this close to the player, units; those this close are cleared when he is hit")

TSECTION("Feel: screen shake")
TF(trauma_decay, 0.0f, 10.0f,
   "how fast screen shake (trauma) fades, per second")
TF(trauma_kill, 0.0f, 1.0f,
   "shake added by a destroyed enemy, 0..1")
TF(trauma_death, 0.0f, 1.0f,
   "shake when the player is hit, 0..1")
TF(shake_max, 0.0f, 100.0f,
   "the furthest full shake moves the screen, units")

TSECTION("The HUD and the look")
TF(hud_large_scale, 0.0f, 5.0f,
   "HUD text scale with the LARGE HUD setting")
TF(hud_message_size, 4.0f, 200.0f,
   "size of WAVE n / GAME OVER, units")
TF(cursor_size, 0.0f, 100.0f,
   "the ring where the mouse points, radius in units")
TF(backdrop_field_strength, 0.0f, 1.0f,
   "the backdrop behind the room, x the menus' (1 = the same)")
TF(vector_line_width, 0.5f, 20.0f,
   "line width of the vector shapes, units")
