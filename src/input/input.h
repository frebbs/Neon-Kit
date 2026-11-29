/* =============================================================================
 * input/input.h: turns keys, gamepad buttons and mouse buttons into ACTIONS
 *
 * Game code never asks "is the space bar down?". It asks "is FIRE down?".
 *
 * THE GAME DECIDES ITS ACTIONS (engine 0.10). Its list, game/actions.def,
 * names each action, the words the controls screen shows for it, its default
 * keys, pad buttons and mouse button, and a few flags; and its AXES, each
 * made of two actions and a stick. A game that lists nothing gets the
 * engine's default list (src/defaults/game/actions.def: move four ways,
 * FIRE, JUMP, DASH, USE). The engine keeps only its OWN actions: pause, the
 * fixed menu keys and the developer keys. So the engine supports every
 * device and the rebinding, and the game says what there is to do.
 *
 * A game action line:
 *     GAME_ACTION(ID, "save_name", "WORDS", flags, key1, key2, pad1, pad2, mouse)
 *   ID           the enum value ACTION_ID
 *   save_name    its name in the save file (key_<save_name>_1 = ...): keep it
 *                once players have saves, or their bindings for it reset
 *   WORDS        the controls screen's words (the vector font's characters)
 *   flags        INPUT_ACTION_MOVES: may share keys with the fixed menu
 *                  directions (arrows, W, S, the d-pad);
 *                INPUT_ACTION_CONFIRMS: also confirms in menus (as Space and
 *                  Ctrl did); INPUT_ACTION_HIDDEN: not on the controls
 *                  screen (still saved); INPUT_ACTION_FIXED: hidden and not
 *                  rebindable at all; 0: none
 *   key1, key2   SDL_SCANCODE_... (SDL_SCANCODE_UNKNOWN: none)
 *   pad1, pad2   SDL_GAMEPAD_BUTTON_..., INPUT_PAD_LT / INPUT_PAD_RT (the
 *                triggers) or INPUT_PAD_NONE
 *   mouse        INPUT_MOUSE_LEFT / _RIGHT / _MIDDLE, INPUT_MOUSE_WHEEL_UP / _DOWN
 *                (0.14) or INPUT_MOUSE_NONE
 * An axis line (Input.axis[AXIS_ID], -1..1):
 *     GAME_AXIS(ID, NEGATIVE_ACTION_ID, POSITIVE_ACTION_ID, stick)
 *   stick        INPUT_STICK_LEFT_X / _LEFT_Y / _RIGHT_X / _RIGHT_Y or
 *                INPUT_STICK_NONE; the keys give -1 / 0 / +1, the stick
 *                anything between, and whichever is pushed further counts.
 * The version of the list (engine 0.28, optional): a game that changes its
 * default bindings after players have saves adds, once, in its list
 *     #define GAME_CONTROLS_VERSION 2
 * and raises it at each such change; a save made under a smaller number
 * gets every action's new defaults (systems/save.h, save_controls_upgrade).
 * Without the line the version is 0 and saved bindings are always kept.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL.h>
#include "game/game_info.h"   /* the default list asks GAME_NO_JUMP */

/* The flags of a game action (combine with |). */
enum {
    INPUT_ACTION_MOVES    = 1,   /* may share keys with the fixed menu directions */
    INPUT_ACTION_CONFIRMS = 2,   /* also confirms in menus */
    INPUT_ACTION_FIXED    = 4,   /* not rebindable, not on the controls screen */
    INPUT_ACTION_HIDDEN   = 8,   /* not on the controls screen, but rebindable and saved */
};

/* The sticks an axis can read. */
typedef enum InputStick {
    INPUT_STICK_NONE = -1,
    INPUT_STICK_LEFT_X, INPUT_STICK_LEFT_Y, INPUT_STICK_RIGHT_X, INPUT_STICK_RIGHT_Y,
} InputStick;

/* The mouse's buttons, as indices into Input.mouse_down and friends;
 * INPUT_MOUSE_NONE in a binding means "no mouse button". */
enum { INPUT_MOUSE_NONE = -1, INPUT_MOUSE_LEFT, INPUT_MOUSE_RIGHT, INPUT_MOUSE_MIDDLE, INPUT_MOUSE_BUTTONS };

/* The mouse WHEEL as two more bindings (engine 0.14): a notch up or down
 * presses the action bound to it for one tick, as a click would (it is
 * never "held"). Bound, saved and shown like the buttons. */
enum { INPUT_MOUSE_WHEEL_UP = INPUT_MOUSE_BUTTONS, INPUT_MOUSE_WHEEL_DOWN, INPUT_MOUSE_BINDINGS };

/* Every action: the GAME's first (from its list), then the engine's own.
 * ACTION_COUNT isn't an action: because enum values count up from 0, the
 * last entry equals the number of entries before it, which is perfect for
 * sizing arrays. */
typedef enum Action {
#define GAME_ACTION(id, ...) ACTION_##id,
#define GAME_AXIS(...)
#include "game/actions.def"
#undef GAME_ACTION
#undef GAME_AXIS
    ACTION_GAME_COUNT,                    /* how many the game listed */
    /* The engine's own. */
    ACTION_MENU = ACTION_GAME_COUNT,      /* Esc / Start: pause in game, back in menus (rebindable: PAUSE) */
    /* Menu navigation (FIXED). FIRE also confirms in menus, so Space works there too. */
    ACTION_UP,
    ACTION_DOWN,
    ACTION_CONFIRM,     /* Enter / Space / Z, pad A (south) */
    ACTION_BACK,        /* Esc / Backspace, pad B (east) */
    /* Menu left / right (M10): FIXED (arrows, pad d-pad), so rebinding the
     * gameplay MOVE keys can never break menu navigation. */
    ACTION_MENU_LEFT,
    ACTION_MENU_RIGHT,
    /* Developer cheats (F8 / F9 / F10). They only have keys in Debug builds with
     * NEON_DEV_CHEATS defined (see CMakeLists.txt); otherwise nothing is bound
     * to them, so they can never be pressed. */
    ACTION_DEV_IMMORTAL, /* F9: toggle immortal (nothing can destroy the player) */
    ACTION_DEV_SKIP,    /* F10: jump to the next wave */
    ACTION_DEV_CLEAR,   /* F6: every enemy gone: the wave ends */
    ACTION_DEV_SPEED,   /* F4: game speed 1x -> 2x -> 4x -> 1/2x */
    ACTION_DEV_HELP,    /* F1: show / hide the cheat list */
    ACTION_DEV_UNLOCK,  /* F8, on the launch screen: every craft unlocked for this session */
    ACTION_DEV_TUNING,  /* F7, in a game: re-read the tuning file (try a number before rebuilding) */
    /* Four keys for a game's OWN cheats (F2, F3, F5, F11): what they do is
     * up to the game's GAME_DEV_KEYS hook (game/game_info.h). */
    ACTION_DEV_GAME_1, ACTION_DEV_GAME_2, ACTION_DEV_GAME_3, ACTION_DEV_GAME_4,
    ACTION_COUNT
} Action;

/* The game's axes (Input.axis). */
typedef enum Axis {
#define GAME_ACTION(...)
#define GAME_AXIS(id, ...) AXIS_##id,
#include "game/actions.def"
#undef GAME_ACTION
#undef GAME_AXIS
    AXIS_COUNT
} Axis;

enum { INPUT_MAX_GAMEPADS = 4, INPUT_KEYS_PER_ACTION = 2 };

/* Gamepad "buttons" for the bindings: SDL's buttons (0 .. SDL_GAMEPAD_BUTTON_COUNT-1)
 * plus the two triggers as virtual buttons (pressed past half way). */
enum {
    INPUT_PAD_NONE = -1,
    INPUT_PAD_LT   = SDL_GAMEPAD_BUTTON_COUNT,
    INPUT_PAD_RT,
    INPUT_PAD_COUNT
};

typedef struct Input {
    bool  down[ACTION_COUNT];      /* held this tick                         */
    bool  was_down[ACTION_COUNT];  /* held last tick (to detect new presses) */
    bool  pressed[ACTION_COUNT];   /* newly pressed this tick                */

    /* Presses seen in SDL events since the last tick. A very quick tap can go
     * down AND up between two ticks; polling the key state alone would miss
     * it, so the event handler "latches" it here until the next tick uses it. */
    bool  latched[ACTION_COUNT];
    /* Down this tick ONLY because of a mouse button bound to it (so menus,
     * which handle clicks themselves, don't count it as a key press). */
    bool  from_mouse[ACTION_COUNT];
    /* How far each action is pulled, 0..1 (engine 0.11): an action bound to a
     * trigger (INPUT_PAD_LT / _RT) gives the trigger's pull, even below the
     * half way that makes it "down"; a key, button or mouse button gives 1.
     * Read it with input_amount (which also gives 1 for an action a bot or a
     * test set down by hand). */
    float amount[ACTION_COUNT];
    /* The game's AXES this tick (-1..1), from their two actions and their
     * stick. (+1: a game may list none.) */
    float axis[AXIS_COUNT + 1];
    /* The MOUSE, as of this tick (input_set_mouse). Its place is in GAME
     * units, like everything drawn: (0, 0) is the top-left of the 1920 x 1080
     * picture, whatever the window's size; over the black bars round the
     * picture it is outside that range. A game with a camera turns it into
     * a place in its world with camera_to_world (render/camera.h). */
    float mouse_x, mouse_y;
    bool  mouse_down[INPUT_MOUSE_BUTTONS];      /* held this tick */
    bool  mouse_was_down[INPUT_MOUSE_BUTTONS];  /* held last tick */
    bool  mouse_pressed[INPUT_MOUSE_BUTTONS];   /* newly pressed this tick */
    bool  mouse_moved;                          /* it moved since last tick */
    bool  mouse_seen;                           /* it has moved at least once: before that its place means nothing */
    /* MOUSE-LOOK: how far the mouse moved since the last tick, in the
     * window's pixels (right and down are positive), from SDL's motion
     * events. It keeps counting when the pointer is captured (a game with
     * GAME_MOUSE_LOOK, while it is played), where the pointer's place no
     * longer means anything. 'mouse_dx_pending' collects the motion between
     * two ticks; input_update moves it into mouse_dx / mouse_dy. */
    float mouse_dx, mouse_dy;
    float mouse_dx_pending, mouse_dy_pending;
    /* The WHEEL (engine 0.14): notches turned since the last tick, up
     * positive ("natural" scrolling undone), whole or in parts for a
     * smooth wheel. 'wheel_pending' collects them between two ticks. */
    float wheel;
    float wheel_pending;
    /* The RIGHT STICK, -1..1 each way (right and down are positive), past the
     * dead zone: for looking round and aiming with a gamepad. */
    float look_x, look_y;

    float move_x;                  /* the game's FIRST axis, axis[0] (in the default list: MOVE LEFT / RIGHT) */
    float move_y;                  /* its SECOND axis, axis[1] (in the default list: MOVE UP / DOWN) */
    float menu_y;                  /* -1 / +1: menu up / down (fixed keys, d-pad, stick) */
    float menu_x;                  /* -1 / +1: menu left / right (fixed keys, d-pad, stick) */

    /* The KEYBOARD bindings in use (M10 key rebinding): keys[action][slot],
     * SDL_SCANCODE_UNKNOWN (0) = empty slot. Starts as the defaults; the App
     * copies the player's saved bindings in. Gamepad buttons stay fixed. */
    SDL_Scancode keys[ACTION_COUNT][INPUT_KEYS_PER_ACTION];
    /* The last key pressed (a fresh press, not auto-repeat), for the controls
     * screen's "press a key" (cleared with input_take_key). */
    SDL_Scancode last_key;

    /* GAMEPAD bindings in use (M10): pads[action][slot] is an SDL gamepad
     * button, or INPUT_PAD_LT / INPUT_PAD_RT for the triggers (which SDL
     * reports as axes, not buttons), or INPUT_PAD_NONE. */
    int          pads[ACTION_COUNT][INPUT_KEYS_PER_ACTION];
    int          last_button;          /* last fresh pad press (INPUT_PAD_NONE if none) */
    /* MOUSE bindings in use, one button per action, kept as the button
     * PLUS ONE so that 0 (a zeroed Input, as tests and bots make) means
     * "none". Read them with input_mouse_binding, set them with
     * input_bind_mouse. */
    int          mice[ACTION_COUNT];
    int          last_mouse;           /* last fresh mouse button press (INPUT_MOUSE_NONE if none), for the controls screen */
    bool         trigger_down[2];      /* LT, RT held last time we looked (for fresh presses) */

    /* Open gamepads. An empty slot is NULL. SDL owns the gamepad objects; we
     * hold pointers to them and must close each one we opened. */
    SDL_Gamepad *gamepads[INPUT_MAX_GAMEPADS];
} Input;

void input_init(Input *input);
void input_shutdown(Input *input);

/* Call for every SDL event: handles gamepads connecting and disconnecting,
 * and latches key/button presses so short taps are never lost. */
void input_handle_event(Input *input, const SDL_Event *event);

/* Call once per GAMEPLAY TICK (not per rendered frame): samples the keyboard
 * and gamepads and updates down/was_down/move_x. */
void input_update(Input *input);

/* Call once per gameplay tick with where the mouse is (game units) and
 * which buttons are held: works out what moved and what was newly pressed.
 * The App does it (it knows the window's size); a test or a bot calls it to
 * play the mouse's part. */
void input_set_mouse(Input *input, float x, float y, bool left, bool right, bool middle);

/* 'const Input *' promises these functions only READ the Input. The
 * compiler enforces it, and readers can see it from the signature alone. */
bool input_down(const Input *input, Action action);

/* How far 'action' is pulled this tick, 0..1: a trigger's pull for an
 * analog control (thrust, a brake), 1 for anything else held, 0 when not
 * held. (engine 0.11) */
float input_amount(const Input *input, Action action);     /* held right now      */
bool input_pressed(const Input *input, Action action);  /* went down this tick */

/* Autofire (Settings > Accessibility): holds 'action' down in this tick's
 * input, a copy the game is handed. It counts as pressed on the tick it
 * goes down (!was_down), or on EVERY tick with 'press_every_tick', for a
 * gun that fires once per press. (No 'const': it writes to the Input.) */
void input_autofire(Input *input, Action action, bool press_every_tick);

/* Whether the player is doing ANYTHING this tick: any action held, or a
 * stick pushed. Used to tell an idle title screen (start the demo) from
 * one someone is using. */
bool input_any_activity(const Input *input);

/* "Confirm" in a menu this tick: CONFIRM (Enter, pad A), or an action the
 * game flags INPUT_ACTION_CONFIRMS, pressed by a key or a pad button (not
 * by the mouse: menus take their clicks themselves). */
bool input_confirm_pressed(const Input *input);

/* The flags of an action (INPUT_ACTION_*; 0 for the engine's own). */
int input_action_flags(Action action);

/* An action's name in the save file ("fire"), or NULL if it is never saved. */
const char *input_action_save_name(Action action);

/* What axis 'axis' is made of (from the game's list); false if no such axis. */
bool input_axis_parts(Axis axis, Action *negative, Action *positive, InputStick *stick);

/* ---- Key rebinding (M10) ---------------------------------------------- */

/* The default key for 'action' in 'slot' (0 if none). */
SDL_Scancode input_default_key(Action action, int slot);

/* Puts every key back to its default. */
void input_reset_keys(Input *input);

/* Whether the player may rebind 'action': the game's actions (unless it
 * flags one INPUT_ACTION_FIXED) and PAUSE. The menu keys (arrows up/down,
 * Enter, Esc, Backspace) are fixed, so a player can never lock themselves
 * out of the menus. */
bool input_action_rebindable(Action action);

/* Whether 'key' may be bound at all (not Esc, Enter, Backspace, F9/F10). */
bool input_key_bindable(SDL_Scancode key);

/* Binds 'key' to 'action' in 'slot'. A key can only do one thing: if
 * another rebindable action had it, it's taken from there. key 0 clears
 * the slot. Returns false (nothing changed) if the action or key can't be
 * bound. */
bool input_bind_key(Input *input, Action action, int slot, SDL_Scancode key);

/* The player's name for an action ("FIRE"), for the controls screen. */
const char *input_action_label(Action action);

/* Returns the last fresh key press and forgets it (0 if none since the
 * last call). */
SDL_Scancode input_take_key(Input *input);

/* ---- Gamepad rebinding (M10) -------------------------------------------
 * The same rules as the keys: only the rebindable actions, two slots each,
 * a button does one thing. B (back), Start (pause) and Guide can't be
 * bound, so the menus always work with a pad too. */
int         input_default_button(Action action, int slot);
void        input_reset_buttons(Input *input);
bool        input_button_bindable(int button);
bool        input_bind_button(Input *input, Action action, int slot, int button);
const char *input_button_name(int button);   /* Xbox-style: "A", "RB", "LT", "D-PAD UP"; "-" for none */
int         input_take_button(Input *input); /* the last fresh pad press, then forgets it */

/* ---- Mouse button bindings (engine 0.10) ---------------------------------
 * One mouse button per action at most; a button does one thing. Pause and
 * the engine's menu keys take no mouse button (menus use the mouse their
 * own way: a click picks a row, the right button goes back). Reset with
 * input_reset_keys (the keyboard-and-mouse page). */
int         input_default_mouse(Action action);
int         input_mouse_binding(const Input *input, Action action);   /* INPUT_MOUSE_LEFT.. or INPUT_MOUSE_NONE */
bool        input_bind_mouse(Input *input, Action action, int button);   /* INPUT_MOUSE_NONE clears */
const char *input_mouse_name(int button);    /* "MOUSE LEFT"; "-" for none */
int         input_take_mouse(Input *input);  /* the last fresh mouse button press, then forgets it */
