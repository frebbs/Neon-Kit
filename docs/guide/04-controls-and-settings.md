# Controls, settings and the mouse

Part of the guide to making a game on Neon Kit: [the contents](../MAKING_A_GAME.md). For every kind of game: the game's own actions and keys, analog
controls, its own settings, the mouse and mouse-look (the first-person and flying games' way of turning), and what to do
when the default controls change.

**The mouse wheel.** Put `INPUT_MOUSE_WHEEL_DOWN` (or `_UP`) in an action's mouse column in `game/actions.def`:
each notch presses it for one tick. For a scroll amount, read `Input.wheel`.

**Your own actions and controls** (`game/actions.def`). List what the player can do, in your words, with default keys,
pad buttons and a mouse button: `GAME_ACTION(FIRE, "fire", "FIRE", INPUT_ACTION_CONFIRMS, SDL_SCANCODE_LCTRL,
SDL_SCANCODE_UNKNOWN, INPUT_PAD_RT, SDL_GAMEPAD_BUTTON_WEST, INPUT_MOUSE_LEFT)`; and the axes that pair two actions with a
stick: `GAME_AXIS(MOVE_X, MOVE_LEFT, MOVE_RIGHT, INPUT_STICK_LEFT_X)`. The rules read `input_down(in, ACTION_FIRE)` and
`in->axis[AXIS_MOVE_X]`; the controls screen lists the actions in your order and words; the save file keeps the player's
bindings under each save name (keep it once players have saves). Flag movement actions `INPUT_ACTION_MOVES` (they may
use the arrows and the d-pad, which also move the menus) and one or two main buttons `INPUT_ACTION_CONFIRMS` (they also
confirm in menus). With no list, the game gets the engine's default one (move, FIRE, JUMP, DASH, USE). Neon Skimmer's
list is a full example: flying, climbing, the height hold, turning and aiming, with the mouse on FIRE.

**An analog control** (a throttle, a brake). Bind the action to a trigger (`INPUT_PAD_LT` / `INPUT_PAD_RT` in
`game/actions.def`) and read `input_amount(in, ACTION_THRUST)`: 0..1 as far as the trigger is pulled, 1 for a key or
button. `input_down` still says "held" (past half way), for everything else.

**The engine's own settings: the frame rate** (engine 0.32, `core/pacing.h`). Every game's settings screen has FRAME
RATE (DISPLAY, 30, 60, 75, 90, 120, 144, 165, 240 or UNLIMITED; 60 for a new player), VSYNC (on: no tearing) and
PERFORMANCE (the overlay, also F12 in every build), saved as `frame_cap`, `vsync` and `show_perf`. The game does
nothing: the fixed tick runs the same rules at every cap (two ticks a frame at 30, one at 60, blending between ticks at
144), so a game that draws by blending the last two ticks (`alpha`) looks smooth at all of them. The engine draws no
frame while the window is minimised or covered (the loop wakes `tune.pace_hidden_fps` times a second, sound plays on, a
game in play is paused by the focus loss) and caps an unfocused window at `tune.pace_unfocused_fps` (30; 0 = no lower
cap): both are engine numbers a game may change in its `data/tuning.cfg`. A benchmark (`NEON_BENCH`) and a snapshot run
are never paced.

**Your own settings** (`game/settings.def`). One line each, the engine shows them on the settings screen and saves them:
```c
GAME_SETTING(PILOTING,    "piloting",    "PILOTING",    2, 0, "CLASSIC|ASSISTED")   /* words for each value */
GAME_SETTING(MOUSE_SPEED, "mouse_speed", "MOUSE SPEED", 9, 4, "")                   /* "": a bar of 8 steps */
```
Name a function in `game/game_info.h` (`#define GAME_APPLY_SETTINGS my_apply_settings`) taking `(World *w, const int
*values)`: it gets `values[GAME_SETTING_PILOTING]` and the rest after every change and at the start of every game. Put
what they change in the World (the rules stay a function of the World and the input), and leave the demo as it is.

**Mouse-look** (a game seen from behind its player, a flight or shooting game). `#define GAME_MOUSE_LOOK 1` in
`game/game_info.h`: while the game is played the engine captures the pointer, and `in->mouse_dx` / `in->mouse_dy` say how far
the mouse moved since the last tick (window pixels). Turn the view by `mouse_dx` times a sensitivity from the tuning file,
and the aim by `mouse_dy`; for a pad (and the keyboard), list LOOK axes on the right stick in `game/actions.def` and add
`in->axis[AXIS_LOOK_X]` times a rate and dt (`in->look_x` / `look_y` are the raw right stick). Keep the view's
direction in the World, so the rules and the tests see it. Neon Skimmer does it.

**Mouse-look between ticks.** The rules turn the view once a tick, so a view drawn by blending the last two ticks lags
the mouse by up to a tick and turns unevenly when a frame gets no tick or two (a first-person view shows it most). The
optional hook `GAME_FRAME_INPUT(world, input)` (`game/game_info.h`) is called every drawn frame of play, before
`world_draw`, with the App's `Input`: `input->mouse_dx_pending` / `mouse_dy_pending` are the motion since the last tick,
not yet used by a tick. Keep them in drawing-only fields of the World and draw the view at the LAST tick's direction
plus that motion times the sensitivity (not blended); the tick then turns by the same amount, so nothing jumps. The
rules and the shots still use the tick's direction: the screen is at most one tick of mouse motion ahead. Neon FPV
does it (`fpv_frame_input`, `world_yaw`).

**The mouse.** `in->mouse_x / mouse_y` are in game units; `camera_to_world` gives the place in the world; `in->mouse_down[INPUT_MOUSE_LEFT]`,
`mouse_pressed`, `mouse_moved`. Check `mouse_seen` first: before the mouse has been used its place means nothing. A point-and-click
game walks its character to where a click landed; the arena aims its gun at the cursor.

**When the default controls change** (engine 0.28). A save keeps every action's keys, pad buttons and mouse button, so
a player who saved before the game changed a default keeps the old one (a mouse button that does nothing, two actions
on one key). Add once, in `game/actions.def`:
```c
#define GAME_CONTROLS_VERSION 2   /* 2026-12-01: FIRE on the left mouse button, CROUCH off Left Ctrl */
```
and raise it at each change of a default. It is saved as `controls_version`; a save made under a smaller number (or
before the line existed: 0) gets every action's new defaults when it is read, once, and the log says so. A game without
the line is version 0 and its players' bindings are always kept. The rest of the save (difficulty, volumes, the craft
earned) is never touched.
