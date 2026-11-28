/* =============================================================================
 * game/waves.c: the Classic wave file: the baked table and the parser (see
 * waves.h), and the grove modifiers' names
 * ============================================================================= */

#include "game/waves.h"

#include <SDL3/SDL.h>
#include "game/boss.h"      /* GuardianKind */
#include "game/coil.h"      /* CoilType */
#include "game/grove.h"     /* the groves' file stems: the names a 'grove' line uses */
#include "game/layout.h"    /* PALETTE_COUNT */
#include "game/tuning.h"

/* The waves baked from data/groves/classic.txt (tools/bake_waves.py writes
 * classic_waves.h into the build folder: CLASSIC_WAVES_COUNT and the rows). */
#include "classic_waves.h"
static const WaveSet BAKED = { .waves = { CLASSIC_WAVES_ROWS }, .count = CLASSIC_WAVES_COUNT };

/* The ones in use. Like 'tune' (game/tuning.h) this is a global: read-only
 * data for the rules, exactly one of it. 'static': only reachable through
 * the functions below. 'in_use_ready' is false until the first use copies
 * the baked table in (a struct this big can't be copied in an initialiser). */
static WaveSet in_use;
static bool    in_use_ready = false;

/* The words of the file. Their order is the enums' order. The baker has the
 * same words (tools/bake_waves.py); tests/test_modes.c checks they agree. */
static const char *const CREATURE_KEYS[CREATURE_KIND_COUNT] = { "moth", "sower", "wisp", "weaver" };
static const char *const GUARDIAN_KEYS[GUARDIAN_COUNT] = { "wyrm", "matriarch", "lantern", "tanglewood", "heart" };
static const char        TYPE_LETTERS[COIL_TYPE_COUNT] = { '\0', 'a', 'p', 'r' };   /* plain has no letter */

const char *grove_modifier_name(GroveModifier m)
{
    switch (m) {
    case MOD_DARK:       return "DARK GROVE";
    case MOD_OVERGROWTH: return "OVERGROWTH";
    case MOD_SWARM:      return "SWARM";
    case MOD_BRITTLE:    return "BRITTLE";
    case MOD_FRENZY:     return "FRENZY";
    default:             return "";
    }
}

const char *grove_modifier_hint(GroveModifier m)
{
    switch (m) {
    case MOD_DARK:       return "YOU ONLY SEE NEAR LIGHT";
    case MOD_OVERGROWTH: return "THE THICKET GROWS BACK TWICE AS FAST";
    case MOD_SWARM:      return "TWICE THE COILS AT HALF THE LENGTH";
    case MOD_BRITTLE:    return "CRYSTALS BREAK IN ONE HIT";
    case MOD_FRENZY:     return "EVERY COIL COMES IN FRENZIED";
    default:             return "";
    }
}

void wave_def_clear(WaveDef *def)
{
    SDL_memset(def, 0, sizeof *def);   /* every byte, padding too: two equal waves then compare equal with memcmp */
    def->speed = 1.0f;
    for (int k = 0; k < CREATURE_KIND_COUNT; k++) def->creatures[k] = (float)WAVE_AUTO;
    def->palette  = WAVE_AUTO;
    def->guardian = WAVE_AUTO;
}

/* ---------------------------------------------------------------------------
 * The parser. One line at a time; a line is cut into words at spaces, and
 * each word after the first is "key=value". Everything works on a COPY of
 * the line in a local buffer, so the text handed in is never changed.
 * --------------------------------------------------------------------------- */

typedef struct Parser {
    WaveSet *set;
    char    *error;        /* BORROWED: the caller's buffer (may be NULL) */
    size_t   error_size;
    int      line;         /* the line being read, from 1 */
    int      grove;        /* groves begun so far */
    int      in_grove;     /* lines (waves and the guardian) the current grove has */
    bool     closed;       /* the current grove has had its guardian line */
    bool     failed;
} Parser;

/* Notes the FIRST mistake (with its line) and returns false, so a caller
 * can write 'return fail(p, ...)'. The "..." are printf-style arguments. */
static bool fail(Parser *p, SDL_PRINTF_FORMAT_STRING const char *fmt, ...) SDL_PRINTF_VARARG_FUNC(2);
static bool fail(Parser *p, const char *fmt, ...)
{
    if (!p->failed && p->error != NULL && p->error_size > 0) {
        int used = SDL_snprintf(p->error, p->error_size, "line %d: ", p->line);
        if (used > 0 && (size_t)used < p->error_size) {
            va_list args;   /* the "..." arguments, handed on to vsnprintf */
            va_start(args, fmt);
            SDL_vsnprintf(p->error + used, p->error_size - (size_t)used, fmt, args);
            va_end(args);
        }
    }
    p->failed = true;
    return false;
}

/* A whole number / a decimal number filling ALL of 'text' ("12x" is refused). */
static bool whole_number(const char *text, int *out)
{
    char *end = NULL;
    long v = SDL_strtol(text, &end, 10);
    if (end == text || *end != '\0' || v < -100000 || v > 100000) return false;
    *out = (int)v;
    return true;
}

static bool decimal_number(const char *text, float *out)
{
    char *end = NULL;
    double v = SDL_strtod(text, &end);
    if (end == text || *end != '\0' || !(v == v) || v < -1.0e6 || v > 1.0e6) return false;   /* (v == v) is false for NaN */
    *out = (float)v;
    return true;
}

static int find_key(const char *word, const char *const *keys, int count)
{
    for (int i = 0; i < count; i++) {
        if (SDL_strcmp(word, keys[i]) == 0) return i;
    }
    return -1;
}

/* "12aR@3.5": LENGTH [TYPE] SIDE [@SECONDS]. */
static bool parse_coil(Parser *p, const char *token, WaveCoil *out)
{
    const char *at = token;
    int length = 0, digits = 0;
    while (*at >= '0' && *at <= '9' && digits < 4) {
        length = length * 10 + (*at - '0');
        at++;
        digits++;
    }
    if (digits == 0) return fail(p, "Coil '%s': it starts with its length, e.g. 10L", token);
    if (length < 1 || length > WAVE_LENGTH_MAX) return fail(p, "Coil '%s': length %d is outside 1 .. %d", token, length, WAVE_LENGTH_MAX);
    int type = COIL_PLAIN;
    if (*at >= 'a' && *at <= 'z') {
        type = -1;
        for (int t = 1; t < COIL_TYPE_COUNT; t++) {
            if (TYPE_LETTERS[t] == *at) type = t;
        }
        if (type < 0) return fail(p, "Coil '%s': unknown type '%c' (a = Armoured, p = Phase, r = Root)", token, *at);
        at++;
    }
    int side;
    if (*at == 'L') side = 1;
    else if (*at == 'R') side = -1;
    else if (*at == '?') side = 0;
    else return fail(p, "Coil '%s': needs a side after its length: L, R or ?", token);
    at++;
    float delay = (float)WAVE_AUTO;
    if (*at == '@') {
        if (!decimal_number(at + 1, &delay) || delay < 0.0f || delay > 300.0f) {
            return fail(p, "Coil '%s': '%s' is not a time of 0 .. 300 seconds", token, at + 1);
        }
    } else if (*at != '\0') {
        return fail(p, "Coil '%s': unexpected '%s' (a time is written @3.5)", token, at);
    }
    *out = (WaveCoil){ .delay = delay, .length = length, .side = side, .type = type };
    return true;
}

/* Cuts 'list' at its commas IN PLACE (each comma becomes a '\0') and hands
 * back the next piece, or NULL at the end. '*rest' remembers where we are:
 * a pointer to a pointer, so this function can move the caller's pointer on. */
static char *next_item(char **rest)
{
    char *item = *rest;
    if (item == NULL || *item == '\0') return NULL;
    char *comma = SDL_strchr(item, ',');
    if (comma != NULL) {
        *comma = '\0';
        *rest = comma + 1;
    } else {
        *rest = NULL;
    }
    return item;
}

static bool parse_coils(Parser *p, char *value, WaveDef *def)
{
    char *rest = value;
    for (char *item = next_item(&rest); item != NULL; item = next_item(&rest)) {
        if (def->coil_count >= WAVE_SPAWN_MAX) return fail(p, "more than %d Coils in one wave", WAVE_SPAWN_MAX);
        if (!parse_coil(p, item, &def->coils[def->coil_count])) return false;
        def->coil_count++;
    }
    return def->coil_count > 0 || fail(p, "coils= lists no Coil");
}

/* "none", or "moth,sower:2": only the kinds listed come, each at its rate. */
static bool parse_creatures(Parser *p, char *value, WaveDef *def)
{
    for (int k = 0; k < CREATURE_KIND_COUNT; k++) def->creatures[k] = 0.0f;
    if (SDL_strcmp(value, "none") == 0) return true;
    char *rest = value;
    int listed = 0;
    for (char *item = next_item(&rest); item != NULL; item = next_item(&rest)) {
        float rate = 1.0f;
        char *colon = SDL_strchr(item, ':');
        if (colon != NULL) {
            *colon = '\0';
            if (!decimal_number(colon + 1, &rate) || rate < 0.0f || rate > 4.0f) {
                return fail(p, "creature '%s': '%s' is not a rate of 0 .. 4", item, colon + 1);
            }
        }
        int kind = find_key(item, CREATURE_KEYS, CREATURE_KIND_COUNT);
        if (kind < 0) return fail(p, "unknown creature '%s' (moth, sower, wisp, weaver or none)", item);
        def->creatures[kind] = rate;
        listed++;
    }
    return listed > 0 || fail(p, "creatures= lists nothing (write creatures=none)");
}

/* One "key=value" word of a wave or guardian line. */
static bool parse_field(Parser *p, char *word, WaveDef *def, bool guardian_line)
{
    char *equals = SDL_strchr(word, '=');
    if (equals == NULL) return fail(p, "'%s': expected key=value", word);
    *equals = '\0';
    char *value = equals + 1;
    if (SDL_strcmp(word, "palette") == 0) {
        if (!whole_number(value, &def->palette) || def->palette < 0 || def->palette >= PALETTE_COUNT) {
            return fail(p, "palette=%s is not a palette of 0 .. %d", value, PALETTE_COUNT - 1);
        }
        return true;
    }
    if (guardian_line) return fail(p, "a guardian line only takes palette=, not '%s='", word);
    if (SDL_strcmp(word, "coils") == 0) return def->coil_count == 0 ? parse_coils(p, value, def) : fail(p, "coils= is given twice");
    if (SDL_strcmp(word, "creatures") == 0) return parse_creatures(p, value, def);
    if (SDL_strcmp(word, "speed") == 0) {
        if (!decimal_number(value, &def->speed) || def->speed < 0.25f || def->speed > 3.0f) {
            return fail(p, "speed=%s is not a factor of 0.25 .. 3", value);
        }
        return true;
    }
    return fail(p, "unknown field '%s=' (coils, speed, creatures, palette)", word);
}

/* The next word of '*rest' (cut off with a '\0'), or NULL. */
static char *next_word(char **rest)
{
    char *at = *rest;
    while (*at == ' ' || *at == '\t' || *at == '\r') at++;
    if (*at == '\0') return NULL;
    char *word = at;
    while (*at != '\0' && *at != ' ' && *at != '\t' && *at != '\r') at++;
    if (*at != '\0') *at++ = '\0';
    *rest = at;
    return word;
}

/* One line (already a private copy, its comment cut off). */
static bool parse_line(Parser *p, char *line)
{
    const int per_grove = SDL_max(tune.wyrm_every, 1);
    char *rest = line;
    char *first = next_word(&rest);
    if (first == NULL) return true;   /* blank */
    if (SDL_strcmp(first, "grove") == 0) {
        const char *name = next_word(&rest);
        if (p->grove > 0 && !p->closed) return fail(p, "grove '%s' has no guardian line yet", grove_get(p->grove - 1)->file);
        if (p->grove >= GROVE_COUNT) return fail(p, "more than %d groves", GROVE_COUNT);
        if (name == NULL || SDL_strcmp(name, grove_get(p->grove)->file) != 0) {
            return fail(p, "grove %d must be '%s' (the groves come in the game's order)", p->grove + 1, grove_get(p->grove)->file);
        }
        if (next_word(&rest) != NULL) return fail(p, "a grove line is just: grove %s", name);
        p->grove++;
        p->in_grove = 0;
        p->closed = false;
        return true;
    }
    const bool guardian = SDL_strcmp(first, "guardian") == 0;
    if (!guardian && SDL_strcmp(first, "wave") != 0) return fail(p, "'%s': a line starts with grove, wave or guardian", first);
    if (p->grove == 0) return fail(p, "a '%s' line before the first 'grove' line", first);
    if (p->closed) return fail(p, "'%s' after the grove's guardian: the guardian is a grove's last line", first);
    if (p->set->count >= WAVES_MAX) return fail(p, "more than %d waves", WAVES_MAX);
    WaveDef *def = &p->set->waves[p->set->count];
    wave_def_clear(def);
    if (guardian) {
        const char *name = next_word(&rest);
        def->guardian = name != NULL ? find_key(name, GUARDIAN_KEYS, GUARDIAN_COUNT) : -1;
        if (def->guardian < 0) return fail(p, "unknown guardian '%s' (wyrm, matriarch, lantern, tanglewood, heart)", name != NULL ? name : "");
        if (p->in_grove != per_grove - 1) {
            return fail(p, "grove '%s' has %d waves before its guardian; wyrm_every = %d needs %d", grove_get(p->grove - 1)->file,
                        p->in_grove, per_grove, per_grove - 1);
        }
        p->closed = true;
    }
    for (char *word = next_word(&rest); word != NULL; word = next_word(&rest)) {
        if (!parse_field(p, word, def, guardian)) return false;
    }
    if (!guardian && def->coil_count == 0) return fail(p, "a wave needs coils=");
    p->in_grove++;
    p->set->count++;
    return true;
}

bool waves_parse(WaveSet *set, const char *text, char *error, size_t error_size)
{
    Parser p = { .set = set, .error = error, .error_size = error_size };
    SDL_memset(set, 0, sizeof *set);
    if (error != NULL && error_size > 0) error[0] = '\0';
    const char *at = text;
    while (*at != '\0' && !p.failed) {
        /* Copy one line into 'line' (cut at its '#' comment), then step past it. */
        char line[512];
        size_t n = 0;
        bool comment = false, too_long = false;
        while (*at != '\0' && *at != '\n') {
            if (*at == '#') comment = true;
            if (!comment) {
                if (n < sizeof line - 1) line[n++] = *at;
                else too_long = true;
            }
            at++;
        }
        if (*at == '\n') at++;
        line[n] = '\0';
        p.line++;
        if (too_long) fail(&p, "the line is longer than %d characters", (int)sizeof line - 1);
        else parse_line(&p, line);
    }
    if (!p.failed) {
        p.line++;   /* mistakes found at the end are "after the last line" */
        if (p.grove < GROVE_COUNT) fail(&p, "the file ends after %d of the %d groves", p.grove, GROVE_COUNT);
        else if (!p.closed) fail(&p, "grove '%s' has no guardian line", grove_get(p.grove - 1)->file);
    }
    if (p.failed) SDL_memset(set, 0, sizeof *set);
    return !p.failed;
}

/* ---------------------------------------------------------------------------
 * The Classic waves in use
 * --------------------------------------------------------------------------- */

const WaveSet *waves_classic(void)
{
    if (!in_use_ready) waves_classic_reset();
    return &in_use;
}

void waves_classic_reset(void)
{
    in_use = BAKED;   /* a struct assignment copies all of it */
    in_use_ready = true;
}

void waves_classic_use(const WaveSet *set)
{
    if (set != NULL) in_use = *set;
    else SDL_memset(&in_use, 0, sizeof in_use);
    in_use_ready = true;
}

bool waves_classic_load_file(const char *path)
{
    /* SDL_LoadFile allocates the whole file plus a '\0': we OWN 'text' and
     * must SDL_free it. (Not in the game loop: only on the F7 dev key.) */
    char *text = SDL_LoadFile(path, NULL);
    if (text == NULL) {
        SDL_Log("Waves: can't read %s (%s)", path, SDL_GetError());
        return false;
    }
    static WaveSet loaded;   /* static: too big for the stack */
    char error[200];
    const bool ok = waves_parse(&loaded, text, error, sizeof error);
    SDL_free(text);
    if (!ok) {
        SDL_Log("Waves: %s: %s (the waves in use are unchanged)", path, error);
        return false;
    }
    waves_classic_use(&loaded);
    SDL_Log("Waves: %d Classic waves from %s", loaded.count, path);
    return true;
}

Uint64 waves_daily_seed(int date)
{
    /* An integer hash ("splitmix64"'s mixing steps): multiply and fold the
     * high bits down a few times, so 20261128 and 20261129 give seeds with
     * nothing in common. */
    Uint64 x = (Uint64)(Uint32)date * 0x9E3779B97F4A7C15ull;
    x ^= x >> 31;
    x *= 0xBF58476D1CE4E5B9ull;
    x ^= x >> 29;
    return x;
}
