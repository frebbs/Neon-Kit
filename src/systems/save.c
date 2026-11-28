/* =============================================================================
 * systems/save.c: SaveData <-> "key = value" text, and the file itself
 *
 * The text format and the file handling are shared with the achievements
 * (systems/kvfile.c); this file only knows what the keys MEAN.
 * ============================================================================= */

#include "systems/save.h"
#include "game/game_info.h"   /* the game's name and save folder */

#include <stddef.h>   /* offsetof */
#include <SDL3/SDL.h>
#include "systems/kvfile.h"

/* ---------------------------------------------------------------------------
 * The key table
 *
 * Instead of one if/else per key, a TABLE describes every setting: its name
 * in the file, its range, and WHERE it lives inside Settings. 'offsetof'
 * gives the byte distance of a field from the start of the struct, so
 *     (char *)&settings + offset
 * is the address of that field. Parsing and formatting then become one loop
 * over the table: adding a setting means adding one line here.
 * --------------------------------------------------------------------------- */

typedef enum KeyType { KEY_INT, KEY_BOOL } KeyType;

typedef struct KeyDef {
    const char *name;
    KeyType     type;
    size_t      offset;   /* offsetof(Settings, field) */
    int         min, max; /* allowed range (bools: 0..1) */
} KeyDef;

static const KeyDef KEYS[] = {
    { "difficulty",    KEY_INT,  offsetof(Settings, difficulty),    0, DIFFICULTY_COUNT - 1 },
    { "mode",          KEY_INT,  offsetof(Settings, mode),          0, MODE_COUNT - 1 },
    { "ship",          KEY_INT,  offsetof(Settings, ship),          0, SHIP_COUNT - 1 },
    /* offsetof can also name ONE ELEMENT of an array field. */
    { "ship_fast_unlocked",  KEY_BOOL, offsetof(Settings, ship_unlocked[SHIP_FAST]),  0, 1 },
    { "ship_heavy_unlocked", KEY_BOOL, offsetof(Settings, ship_unlocked[SHIP_HEAVY]), 0, 1 },
    { "sprites",       KEY_BOOL, offsetof(Settings, sprites),       0, 1 },
    { "background",    KEY_BOOL, offsetof(Settings, background),    0, 1 },
    { "bloom",         KEY_BOOL, offsetof(Settings, bloom),         0, 1 },
    { "crt",           KEY_BOOL, offsetof(Settings, crt),           0, 1 },
    { "fullscreen",    KEY_BOOL, offsetof(Settings, fullscreen),    0, 1 },
    { "render_native", KEY_BOOL, offsetof(Settings, render_native), 0, 1 },
    { "shake",         KEY_INT,  offsetof(Settings, shake),         0, SAVE_SHAKE_STEPS },
    { "master_volume", KEY_INT,  offsetof(Settings, master_volume), 0, SAVE_VOLUME_STEPS },
    { "music_volume",  KEY_INT,  offsetof(Settings, music_volume),  0, SAVE_VOLUME_STEPS },
    { "reduce_flashing", KEY_BOOL, offsetof(Settings, reduce_flashing), 0, 1 },
    { "autofire",      KEY_BOOL, offsetof(Settings, autofire),      0, 1 },
    { "colour_aid",    KEY_BOOL, offsetof(Settings, colour_aid),    0, 1 },
    { "game_speed",    KEY_INT,  offsetof(Settings, game_speed),    0, SAVE_SPEED_STEPS - 1 },
    { "hud_large",     KEY_BOOL, offsetof(Settings, hud_large),     0, 1 },
};
enum { KEY_COUNT = sizeof KEYS / sizeof KEYS[0] };

/* Binding names in the file (M10): "key_<name>_<slot 1 or 2>", e.g.
 * "key_fire_1 = 44" (an SDL scancode, a physical key position; 44 = Space;
 * 0 = empty), "pad_<name>_<slot>" and, since engine 0.10, "mouse_<name>".
 * The names come from the game's action list (input_action_save_name); only
 * rebindable actions are saved. */
static const char *bind_name(Action a)
{
    return input_action_save_name(a);
}

static void bind_mouse_name(Action a, char *out, size_t size)
{
    SDL_snprintf(out, size, "mouse_%s", bind_name(a));
}

static void bind_key_name(Action a, int slot, char *out, size_t size)
{
    SDL_snprintf(out, size, "key_%s_%d", bind_name(a), slot + 1);
}

static void bind_pad_name(Action a, int slot, char *out, size_t size)
{
    SDL_snprintf(out, size, "pad_%s_%d", bind_name(a), slot + 1);
}

/* The game's settings list as a table (an X-macro over game/settings.def).
 * (+1: a game may list none.) */
typedef struct GameSettingDef {
    const char *name, *label;
    int         count, fallback;
    const char *words;
} GameSettingDef;

static const GameSettingDef GAME_SETTINGS[GAME_SETTING_COUNT + 1] = {
#define GAME_SETTING(id, name, label, count, fallback, words) [GAME_SETTING_##id] = { name, label, count, fallback, words },
#include "game/settings.def"
#undef GAME_SETTING
    { NULL, "", 1, 0, NULL },   /* the spare last row (C allows no empty initialiser) */
};

int save_game_settings(void)
{
    return GAME_SETTING_COUNT;
}

static bool valid_setting(int id)
{
    return (int)id >= 0 && (int)id < save_game_settings();
}

const char *save_game_setting_name(int id)  { return valid_setting(id) ? GAME_SETTINGS[id].name : NULL; }
const char *save_game_setting_label(int id) { return valid_setting(id) ? GAME_SETTINGS[id].label : ""; }
int save_game_setting_count(int id)          { return valid_setting(id) ? SDL_max(GAME_SETTINGS[id].count, 1) : 1; }

int save_game_setting_default(int id)
{
    return valid_setting(id) ? SDL_clamp(GAME_SETTINGS[id].fallback, 0, save_game_setting_count(id) - 1) : 0;
}

bool save_game_setting_word(int id, int value, char *out, size_t size)
{
    if (!valid_setting(id) || GAME_SETTINGS[id].words == NULL || GAME_SETTINGS[id].words[0] == '\0' || size == 0) return false;
    /* Walk the "A|B|C" string to the value-th word. */
    const char *w = GAME_SETTINGS[id].words;
    for (int k = 0; k < value && w != NULL; k++) {
        w = SDL_strchr(w, '|');
        if (w != NULL) w++;
    }
    if (w == NULL) return false;
    const char *end = SDL_strchr(w, '|');
    const size_t len = end != NULL ? (size_t)(end - w) : SDL_strlen(w);
    SDL_strlcpy(out, w, SDL_min(len + 1, size));
    return true;
}

int save_speed_percent(int step)
{
    /* A small lookup table: index = setting step. 'static const' keeps it
     * in read-only memory, built once, not on the stack every call. */
    static const int PERCENT[SAVE_SPEED_STEPS] = { 100, 85, 70 };
    return PERCENT[SDL_clamp(step, 0, SAVE_SPEED_STEPS - 1)];
}

void save_defaults(SaveData *data)
{
    SDL_memset(data, 0, sizeof *data);
    data->settings = (Settings){
        .difficulty    = DIFFICULTY_NORMAL,
        .mode          = MODE_CLASSIC,
        .sprites       = true,
        .background    = true,
        .bloom         = true,
        .crt           = false,
        .fullscreen    = false,
        .render_native = false,   /* 1080p by default; NATIVE goes up to 4K */
        .shake         = SAVE_SHAKE_STEPS,   /* full shake */
        .master_volume = 8,
        .music_volume  = 5,
    };
    for (int a = 0; a < ACTION_COUNT; a++) {
        for (int b = 0; b < INPUT_KEYS_PER_ACTION; b++) {
            data->settings.keys[a][b] = (int)input_default_key((Action)a, b);
            data->settings.pads[a][b] = input_default_button((Action)a, b);
        }
        data->settings.mice[a] = input_default_mouse((Action)a);
    }
    for (int g = 0; g < GAME_SETTING_COUNT; g++) data->settings.game[g] = save_game_setting_default(g);
}

static void apply_key(SaveData *data, const char *key, long value)
{
    for (int i = 0; i < KEY_COUNT; i++) {
        const KeyDef *k = &KEYS[i];
        if (SDL_strcmp(key, k->name) != 0) continue;

        int v = (int)SDL_clamp(value, (long)k->min, (long)k->max);
        /* The field's address: start of the Settings struct, as a BYTE
         * pointer (char *), plus the field's byte offset. Then we tell C
         * what type lives there by casting to int * or bool *. */
        char *field = (char *)&data->settings + k->offset;
        if (k->type == KEY_INT) {
            *(int *)field = v;
        } else {
            *(bool *)field = (v != 0);
        }
        return;
    }
    for (int a = 0; a < ACTION_COUNT; a++) {
        if (bind_name((Action)a) == NULL) continue;
        for (int b = 0; b < INPUT_KEYS_PER_ACTION; b++) {
            char name[48];
            bind_key_name((Action)a, b, name, sizeof name);
            if (SDL_strcmp(key, name) != 0) continue;
            /* A key that can't be bound (Esc, out of range...) keeps the
             * default; 0 means "left empty on purpose". */
            if (value == 0 || input_key_bindable((SDL_Scancode)value)) {
                data->settings.keys[a][b] = (int)value;
            }
            return;
        }
        for (int b = 0; b < INPUT_KEYS_PER_ACTION; b++) {
            char name[48];
            bind_pad_name((Action)a, b, name, sizeof name);
            if (SDL_strcmp(key, name) != 0) continue;
            if (value == INPUT_PAD_NONE || input_button_bindable((int)value)) {
                data->settings.pads[a][b] = (int)value;
            }
            return;
        }
        char name[48];
        bind_mouse_name((Action)a, name, sizeof name);
        if (SDL_strcmp(key, name) == 0) {
            if (value >= INPUT_MOUSE_NONE && value < INPUT_MOUSE_BINDINGS) data->settings.mice[a] = (int)value;
            return;
        }
    }
    for (int g = 0; g < GAME_SETTING_COUNT; g++) {
        char name[64];
        SDL_snprintf(name, sizeof name, "game_%s", save_game_setting_name(g));
        if (SDL_strcmp(key, name) == 0) {
            data->settings.game[g] = (int)SDL_clamp(value, 0L, (long)save_game_setting_count(g) - 1);
            return;
        }
    }
    /* Unknown key: ignored (maybe a newer version wrote it). */
}

/* kv_parse calls this for every "key = value" line. 'ctx' is the SaveData
 * that save_parse passed in, handed back to us as a 'void *': we know what
 * it really is, so we convert it back. */
static void on_entry(void *ctx, const char *section, const char *key, const char *value_text)
{
    (void)section;   /* the save file has no sections */
    SaveData *data = ctx;
    long value;
    if (kv_parse_int(value_text, &value)) {
        apply_key(data, key, value);
    }
}

void save_parse(SaveData *data, const char *text)
{
    kv_parse(text, on_entry, data);
}

size_t save_format(const SaveData *data, char *buffer, size_t size)
{
    size_t used = 0;

    if (!kv_appendf(buffer, size, &used, "# " GAME_WINDOW_NAME " save file. Safe to edit; bad values are clamped.\n")) return 0;
    for (int i = 0; i < KEY_COUNT; i++) {
        const KeyDef *k = &KEYS[i];
        const char *field = (const char *)&data->settings + k->offset;
        int value = (k->type == KEY_INT) ? *(const int *)field : (*(const bool *)field ? 1 : 0);
        if (!kv_appendf(buffer, size, &used, "%s = %d\n", k->name, value)) return 0;
    }
    /* M13: hi-scores are no longer written here (systems/scores.c keeps the
     * top-10 tables). Old ones in a save file are not read any more either. */
    for (int a = 0; a < ACTION_COUNT; a++) {
        if (bind_name((Action)a) == NULL) continue;
        for (int b = 0; b < INPUT_KEYS_PER_ACTION; b++) {
            char name[48];
            bind_key_name((Action)a, b, name, sizeof name);
            if (!kv_appendf(buffer, size, &used, "%s = %d\n", name, data->settings.keys[a][b])) return 0;
        }
        for (int b = 0; b < INPUT_KEYS_PER_ACTION; b++) {
            char name[48];
            bind_pad_name((Action)a, b, name, sizeof name);
            if (!kv_appendf(buffer, size, &used, "%s = %d\n", name, data->settings.pads[a][b])) return 0;
        }
        if (a < ACTION_GAME_COUNT) {   /* (pause takes no mouse button) */
            char name[48];
            bind_mouse_name((Action)a, name, sizeof name);
            if (!kv_appendf(buffer, size, &used, "%s = %d\n", name, data->settings.mice[a])) return 0;
        }
    }
    for (int g = 0; g < GAME_SETTING_COUNT; g++) {
        if (!kv_appendf(buffer, size, &used, "game_%s = %d\n", save_game_setting_name(g), data->settings.game[g])) return 0;
    }
    return used;
}

bool save_default_path(char *out, size_t size)
{
    return kv_pref_path("save.cfg", out, size);
}

bool save_read_file(SaveData *data, const char *path)
{
    save_defaults(data);
    if (!kv_parse_file(path, on_entry, data)) {
        SDL_Log("No save file yet (%s): using defaults", path);
        return false;
    }
    return true;
}

bool save_write_file(const SaveData *data, const char *path)
{
    /* Room for the whole file, worked out from the game's lists at compile
     * time (an array's size may be any constant expression): the engine's
     * own keys, then five lines for each action (two keys, two pad buttons,
     * a mouse button; the longest possible line is a 48-char name and a
     * number) and one for each of the game's settings. A fixed 4096 was
     * enough for about 27 actions; a game with more could not save. */
    char text[2048 + ACTION_COUNT * 5 * 64 + (GAME_SETTING_COUNT + 1) * 96];
    size_t len = save_format(data, text, sizeof text);
    if (len == 0) {
        SDL_Log("Save: text buffer too small");
        return false;
    }
    return kv_write_file(path, text, len);
}
