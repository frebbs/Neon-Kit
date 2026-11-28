/* =============================================================================
 * core/game_mode.c: the modes' words (from the game's list) and the Daily seed
 * ============================================================================= */

#include "core/game_mode.h"

#include <stddef.h>   /* NULL */

/* The game's words, one row per mode. '[MODE_##id] =' puts each line of the
 * list in its mode's own slot whatever order the list is in ('##' glues
 * MODE_ and the id into one name). A mode the list leaves out stays NULL. */
typedef struct ModeWords { const char *name, *about; } ModeWords;
static const ModeWords WORDS[MODE_COUNT] = {
#define GAME_MODE(id, name_, about_) [MODE_##id] = { (name_), (about_) },
#include "game/modes.def"
#undef GAME_MODE
};

const char *game_mode_name(GameMode mode)
{
    if (mode < 0 || mode >= MODE_COUNT || WORDS[mode].name == NULL) return "?";
    return WORDS[mode].name;
}

const char *game_mode_about(GameMode mode)
{
    if (mode < 0 || mode >= MODE_COUNT || WORDS[mode].about == NULL) mode = MODE_CLASSIC;
    return WORDS[mode].about != NULL ? WORDS[mode].about : "";
}

Uint64 game_mode_daily_seed(int date)
{
    /* An integer hash ("splitmix64"'s mixing steps): multiply and fold the
     * high bits down a few times, so 20261128 and 20261129 give seeds with
     * nothing in common. */
    Uint64 x = (Uint64)(Uint32)date * 0x9E3779B97F4A7C15ull;
    x ^= x >> 31;
    x *= 0xBF58476D1CE4E5B9ull;
    x ^= x >> 29;
    x *= 0x94D049BB133111EBull;
    x ^= x >> 32;
    return x;
}
