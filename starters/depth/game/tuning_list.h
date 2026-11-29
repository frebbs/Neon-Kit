/* =============================================================================
 * game/tuning_list.h: the NAME, RANGE and MEANING of every one of the game's
 * tuned numbers (part of the game manifest)
 *
 * The VALUES are in data/tuning.cfg, the one place to change them: the build
 * bakes that file into the program (tools/bake_tuning.py), and a Debug build
 * reads it again with F7. The code reads a number as tune.name (core/tuning.h).
 * The engine's own numbers are core/tuning_kit_list.h; the game's file may
 * change one by giving it a value.
 *
 *     TF(name, min, max, "what it means")   a float
 *     TI(name, min, max, "what it means")   an int
 *     TFA(name, count, min, max, "what it means", "the columns")   a row of
 *         'count' floats, one per type (in the file: name = 1 1.25); the
 *         code reads tune.name[i]
 *
 * min and max are guard rails against typos (the build stops), not design
 * limits. Distances in the world are metres, on the HUD game units (the
 * screen is 1920 x 1080), times seconds.
 *
 * HOW IT WORKS (an "X-macro"): no #pragma once on purpose. The engine
 * includes this file several times with TF and TI defined differently: once
 * to make the fields of the Tuning struct, once for the table of names and
 * ranges. One list, several uses.
 * YOUR GAME: a line here AND a "name = value" line in data/tuning.cfg for each new number.
 * ============================================================================= */

#ifndef TSECTION
#define TSECTION(title)
#endif
#ifndef TFA
#define TFA(name, count, lo, hi, doc, cols)
#endif

TSECTION("Game flow and scoring")
TF(game_over_input_delay, 0.0f, 10.0f, "seconds of GAME OVER before FIRE plays again")
TF(level_clear_time, 0.0f, 20.0f, "seconds after reaching the exit before the level starts again")
TF(respawn_time, 0.0f, 10.0f, "seconds from a death to the next life at the start")
TI(exit_bonus, 0, 100000, "points for reaching the exit, times the wave")
TI(score_walker, 0, 100000, "points for a walker")
TI(score_barrel, 0, 100000, "points for a barrel that goes off")
TI(score_pickup, 0, 100000, "points for a pickup")
TF(music_calm, 0.0f, 1.0f, "music intensity with no walker chasing (and in menus)")
TF(music_per_chaser, 0.0f, 1.0f, "music intensity added by each walker chasing")

TSECTION("The player")
TF(player_speed, 0.5f, 40.0f, "running speed, metres a second (pmove3 move_speed)")
TI(player_health, 1, 1000, "health at the start of a life")
TF(mouse_turn, 0.0f, 0.1f, "radians the view turns per pixel of mouse motion")
TF(turn_rate, 0.0f, 10.0f, "radians a second the LOOK keys and stick turn the view")
TF(pitch_limit, 0.1f, 1.55f, "how far up or down the view may look, radians")
TF(fire_cooldown, 0.02f, 3.0f, "seconds between two shots")
TI(shot_damage, 0, 1000, "damage of one shot")
TF(shot_range, 1.0f, 500.0f, "metres a shot reaches")
TF(tracer_time, 0.0f, 1.0f, "seconds a shot tracer shows")
TF(blast_push, 0.0f, 60.0f, "metres a second a full blast throws the player")

TSECTION("The kits (a column per kit, game/ship.h)")
TFA(kit_speed, 2, 0.1f, 4.0f, "x the walking speed", "ranger runner")
TFA(kit_health, 2, 0.1f, 4.0f, "x the health", "ranger runner")

TSECTION("Pickups and doors")
TI(health_pickup, 0, 1000, "health a health box gives")
TF(pickup_radius, 0.0f, 5.0f, "metres sideways from the player that reach a pickup")
TF(door_speed, 0.1f, 40.0f, "metres a second a door slides")
TF(door_hold_time, 0.0f, 30.0f, "seconds a door stays open after the last body leaves")
TF(door_trigger_range, 0.0f, 10.0f, "a body this near a shut door opens it, metres")
TF(door_lock_range, 0.0f, 10.0f, "the player this near a locked door is told it needs the key, metres")
TF(message_time, 0.0f, 20.0f, "seconds a HUD message shows")

TSECTION("Barrels and blasts")
TI(barrel_health, 1, 1000, "damage a barrel takes before its fuse is lit")
TF(blast_radius, 0.1f, 50.0f, "metres a blast reaches")
TF(blast_damage, 0.0f, 1000.0f, "damage at a blast heart, falling to none at its rim")
TF(chain_delay, 0.0f, 5.0f, "seconds a blast takes to set off a barrel in reach")
TF(blast_light_time, 0.0f, 5.0f, "seconds a blast flash lights the scene")

TSECTION("Walkers and their map")
TI(walker_health, 1, 10000, "health of a walker")
TF(walker_speed, 0.0f, 30.0f, "chasing speed, metres a second")
TI(walker_damage, 0, 1000, "damage of one blow")
TF(walker_reach, 0.2f, 10.0f, "metres a blow reaches")
TF(walker_windup, 0.05f, 0.8f, "seconds from the start of an attack to its blow")
TF(walker_sight, 0.0f, 200.0f, "metres a walker notices the player from")
TF(walker_eye_height, 0.1f, 5.0f, "metres from the feet of a walker to its eyes")
TI(nav_budget, -1, 1000000, "walking-map nodes the walkers may search a tick (-1: no limit)")

TSECTION("The view and the light")
TF(fov_degrees, 40.0f, 140.0f, "the horizontal field of view")
TF(eye_near, 0.01f, 1.0f, "metres: nothing nearer the eye is drawn")
TF(fog_density, 0.0f, 1.0f, "fog per metre")
TF(fog_falloff, 0.0f, 1.0f, "the fog thins this fast with height, per metre")
TF(sun_scatter, 0.0f, 4.0f, "how much the fog takes the sun colour looking towards it")
TF(cloud_speed, 0.0f, 100.0f, "metres a second the clouds drift")
TF(cloud_cover, 0.0f, 1.0f, "share of the sky the clouds cover")
TI(shadow_map_size, 0, 8192, "sun shadow map texels a side (0: no shadows)")
TF(shadow_range, 1.0f, 500.0f, "metres the sharp shadows reach")
TF(shadow_far_range, 1.0f, 2000.0f, "metres the soft shadows reach")
TF(shadow_depth, 1.0f, 2000.0f, "metres the shadow map reaches towards the sun")
TF(shadow_normal_bias, 0.0f, 1.0f, "metres of normal bias")
TF(shadow_slope_bias, 0.0f, 10.0f, "slope bias")
TF(shadow_strength, 0.0f, 1.0f, "how much a shadow takes away")
TF(wind_sway, 0.0f, 0.2f, "metres a top sways per metre of height at a full gust")

TSECTION("Feel: screen shake")
TF(trauma_decay, 0.0f, 10.0f, "how fast screen shake fades, per second")
TF(trauma_hurt, 0.0f, 1.0f, "shake when the player is hit")
TF(trauma_blast, 0.0f, 1.0f, "shake from a blast nearby")
TF(shake_max, 0.0f, 100.0f, "the furthest full shake moves the view, units")

TSECTION("HUD")
TF(hud_large_scale, 0.0f, 5.0f, "HUD text scale with the LARGE HUD setting")
TF(hud_message_size, 4.0f, 200.0f, "size of the big words, units")
TF(crosshair_size, 0.0f, 100.0f, "the crosshair arms, units")
