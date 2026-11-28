/* =============================================================================
 * input/input.h: turns keys and gamepad buttons into game ACTIONS
 *
 * Game code never asks "is the space bar down?". It asks "is FIRE down?".
 * The binding tables in input.c decide which keys and buttons mean FIRE. This
 * gives us keyboard and gamepad support in one place, and lets us add key
 * rebinding later without touching gameplay code.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL.h>

/* Every action the game understands. ACTION_COUNT isn't an action. It's a
 * trick: because enum values count up from 0, the last entry equals the
 * number of entries before it, which is perfect for sizing arrays. */
typedef enum Action {
    /* Gameplay (rebindable on the controls screen). The player moves in all
     * four directions, so up and down are gameplay keys of their own, apart
     * from the FIXED menu keys below. */
    ACTION_MOVE_LEFT,
    ACTION_MOVE_RIGHT,
    ACTION_MOVE_UP,
    ACTION_MOVE_DOWN,
    ACTION_FIRE,        /* Left Ctrl / Z, pad X (west) or right shoulder */
    ACTION_JUMP,        /* Space, pad A (south): jump, in a game that has one. In menus it confirms, like FIRE */
    ACTION_DASH,        /* Left Shift / X, pad left shoulder */
    ACTION_USE,         /* E / C, pad Y (north): use an item or a special */
    ACTION_MENU,        /* Esc / Start: pause in game, back in menus */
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

enum { INPUT_MAX_GAMEPADS = 4, INPUT_KEYS_PER_ACTION = 2 };

/* The mouse's buttons, as indices into Input.mouse_down and friends. */
enum { INPUT_MOUSE_LEFT, INPUT_MOUSE_RIGHT, INPUT_MOUSE_MIDDLE, INPUT_MOUSE_BUTTONS };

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
    /* The RIGHT STICK, -1..1 each way (right and down are positive), past the
     * dead zone: for looking round and aiming with a gamepad. */
    float look_x, look_y;

    float move_x;                  /* -1 = full left, +1 = full right (gameplay MOVE keys) */
    float move_y;                  /* -1 = full up,   +1 = full down (gameplay MOVE keys) */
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
bool input_down(const Input *input, Action action);     /* held right now      */
bool input_pressed(const Input *input, Action action);  /* went down this tick */

/* Whether the player is doing ANYTHING this tick: any action held, or a
 * stick pushed. Used to tell an idle title screen (start the demo) from
 * one someone is using. */
bool input_any_activity(const Input *input);

/* ---- Key rebinding (M10) ---------------------------------------------- */

/* The default key for 'action' in 'slot' (0 if none). */
SDL_Scancode input_default_key(Action action, int slot);

/* Puts every key back to its default. */
void input_reset_keys(Input *input);

/* Whether the player may rebind 'action' (move, fire, dash, use special, pause).
 * The menu keys (arrows up/down, Enter, Esc, Backspace) are fixed, so a
 * player can never lock themselves out of the menus. */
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
