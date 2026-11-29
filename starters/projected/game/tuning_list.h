/* =============================================================================
 * game/tuning_list.h: the NAME, RANGE and MEANING of every number of the game
 *
 * Part of the game manifest: the game's OWN numbers (the engine's, the
 * layout of its menus and screens, are in core/tuning_kit_list.h with
 * defaults; a game changes one by giving it a value in data/tuning.cfg).
 * The VALUES live in data/tuning.cfg: the build bakes that file into the
 * game (tools/bake_tuning.py), and a Debug build re-reads it with F7.
 *
 *     TF(name, min, max, "what it means")   a float
 *     TI(name, min, max, "what it means")   an int
 *     TFA(name, count, min, max, "meaning", "column names")   a row of floats,
 *         one per craft here: in the file "ship_speed = 1 1.3", in the code
 *         tune.ship_speed[SHIP_FAST]
 *
 * The code reads each as tune.name. min and max are guard rails against
 * typos (the build stops), not design limits. Adding a number: a line here
 * AND a "name = value" line in data/tuning.cfg.
 *
 * An "X-macro": no #pragma once on purpose. The engine includes this file
 * several times with TF and TI defined differently (a struct field each in
 * core/tuning.h, a row of the name and range table in core/tuning.c).
 * ============================================================================= */

#ifndef TSECTION
#define TSECTION(title)
#endif
#ifndef TFA
#define TFA(name, count, lo, hi, doc, cols)
#endif

/* YOUR GAME: its own numbers, a line each (and a value in data/tuning.cfg). */

TSECTION("Game flow and scoring")
TF(wave_intro_time, 0.0f, 10.0f, "seconds of WAVE n before the drones come")
TF(wave_clear_time, 0.0f, 10.0f, "seconds of WAVE CLEAR before the next wave")
TF(game_over_input_delay, 0.0f, 10.0f, "seconds of GAME OVER before FIRE plays again")
TF(combo_window, 0.0f, 10.0f, "seconds after a kill in which the next one raises the combo")
TI(combo_max, 1, 99, "highest combo multiplier")
TI(extra_life_every, 0, 10000000, "an extra life every this many points (0 = never)")
TI(lives_max, 1, 99, "most lives that can be held")
TI(wave_clear_bonus, 0, 100000, "points for clearing a wave, times the wave number")
TI(score_drone, 0, 100000, "points for a drone (times the combo)")

TSECTION("The player")
TF(player_speed, 0.0f, 50.0f, "walking speed, metres per second")
TF(player_radius, 0.1f, 5.0f, "the player's size: what touches pillars and drones, metres")
TF(eye_height, 0.1f, 10.0f, "how high the eyes are, metres")
TF(mouse_turn, 0.0f, 0.05f, "radians the view turns per window pixel of mouse motion")
TF(look_rate, 0.0f, 10.0f, "radians per second the view turns with the arrows or the right stick")
TF(pitch_limit, 0.0f, 1.55f, "furthest the view looks up or down, radians")
TF(player_dead_time, 0.0f, 10.0f, "seconds after a hit before the next life (or game over)")
TF(player_fire_cooldown, 0.0f, 2.0f, "least seconds between two shots")
TF(arena_half, 5.0f, 500.0f, "half the width of the square field, metres")
TFA(ship_speed, 2, 0.1f, 4.0f, "x the walking speed, per craft (a column per craft of game/ship.h)", "walker runner")
TI(ship_unlock_wave, 1, 999, "the wave whose start opens the runner (its unlock text in game/ship.c names it too)")

TSECTION("Shots")
TF(shot_speed, 1.0f, 1000.0f, "shot speed, metres per second")
TF(shot_life, 0.1f, 10.0f, "seconds a shot flies before it is spent (a miss)")
TF(shot_radius, 0.01f, 2.0f, "a shot's size for hits, metres")
TF(shot_length, 0.0f, 10.0f, "drawn length of a shot, metres")
TF(shot_width, 0.001f, 1.0f, "drawn width of a shot, metres")

TSECTION("Drones")
TI(drone_count_base, 1, 32, "drones in wave 1 (the pool holds 32)")
TI(drone_count_per_wave, 0, 32, "more drones each wave after the first")
TF(drone_spawn_gap, 0.0f, 10.0f, "seconds between two drones arriving")
TF(drone_speed, 0.0f, 50.0f, "how fast a drone closes in on wave 1 on Normal, metres per second")
TF(drone_speed_gain, 0.0f, 10.0f, "x how much faster drones are at the wave curve's top (1 = twice as fast)")
TF(drone_radius, 0.1f, 5.0f, "a drone's size: drawn and hit, metres")
TF(drone_height, 0.0f, 20.0f, "how high drones float, metres")
TF(drone_bob, 0.0f, 5.0f, "how far a drone bobs up and down, metres")
TF(drone_bob_speed, 0.0f, 20.0f, "speed of the bob, radians per second")

TSECTION("Pillars")
TI(pillar_count, 0, 16, "pillars on the field (the pool holds 16)")
TF(pillar_half, 0.1f, 20.0f, "half a pillar's width, metres")
TF(pillar_height, 0.1f, 50.0f, "a pillar's height, metres")
TF(pillar_clear, 0.0f, 100.0f, "no pillar stands this near the middle, metres")

TSECTION("The view and the look")
TF(view_fov, 0.3f, 2.8f, "the field of view across the screen, radians")
TF(view_near, 0.01f, 5.0f, "the near plane: nearer than this is cut off, metres")
TF(fog_start, 0.0f, 1000.0f, "the fog starts this far away, metres")
TF(fog_end, 1.0f, 2000.0f, "things this far away are at the fog's floor, metres")
TF(fog_floor, 0.0f, 1.0f, "the faintest the fog leaves anything, 0..1")
TF(grid_step, 0.5f, 50.0f, "the ground grid's cell, metres")
TF(line_width, 0.1f, 10.0f, "neon line width, screen units")
TF(sky_distance, 10.0f, 10000.0f, "how far off the stars are drawn, metres")

TSECTION("Feel: screen shake")
TF(trauma_drone, 0.0f, 1.0f, "shake when a drone is shot down, 0..1")
TF(trauma_death, 0.0f, 1.0f, "shake when the player is hit, 0..1")
TF(trauma_decay, 0.0f, 10.0f, "how fast shake fades, per second")
TF(shake_max, 0.0f, 100.0f, "the furthest full shake moves the screen, units")

TSECTION("HUD")
TF(hud_large_scale, 0.0f, 5.0f, "HUD text scale with the LARGE HUD setting")
TF(hud_strip_height, 0.0f, 200.0f, "height of the dark strip behind the top line, units")
TF(hud_strip_alpha, 0.0f, 1.0f, "how dark the strip is")
TF(hud_message_size, 4.0f, 200.0f, "size of WAVE n and GAME OVER, units")
TF(crosshair_size, 0.0f, 100.0f, "half the crosshair's width, units")

TSECTION("The menus' backdrop")
TF(menu_orbit_speed, 0.0f, 2.0f, "how fast the menus' camera circles the field, radians per second")
TF(menu_orbit_radius, 0.0f, 500.0f, "how far from the middle it circles, metres")
TF(menu_eye_height, 0.0f, 200.0f, "how high it is, metres")
TF(menu_pitch, -1.5f, 1.5f, "how far it looks down, radians")
