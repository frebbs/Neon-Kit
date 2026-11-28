/* =============================================================================
 * core/events.c: event queue and bus (see events.h)
 * ============================================================================= */

#include "core/events.h"

#include <SDL3/SDL.h>

void events_clear(EventQueue *q)
{
    q->count = 0;   /* the old items stay in memory but count says they're gone */
}

bool events_push(EventQueue *q, const GameEvent *e)
{
    if (q->count >= EVENT_QUEUE_MAX) {
        if (q->dropped++ == 0) SDL_Log("Event queue full: events dropped this tick (raise EVENT_QUEUE_MAX)");
        return false;
    }
    /* '*e' is the whole struct the pointer points at, so this line COPIES
     * it into the array. The caller's event can go out of scope afterwards. */
    q->items[q->count++] = *e;
    return true;
}

void event_bus_init(EventBus *bus)
{
    SDL_memset(bus, 0, sizeof *bus);
}

bool event_bus_subscribe(EventBus *bus, EventListener fn, void *ctx)
{
    if (fn == NULL || bus->count >= EVENT_BUS_MAX_LISTENERS) {
        SDL_Log("Event bus: can't add a listener (full or NULL)");
        return false;
    }
    bus->listeners[bus->count].fn  = fn;
    bus->listeners[bus->count].ctx = ctx;
    bus->count++;
    return true;
}

void event_bus_dispatch(const EventBus *bus, const EventQueue *q)
{
    for (int i = 0; i < q->count; i++) {
        for (int l = 0; l < bus->count; l++) {
            /* Calling through a function pointer looks just like a normal
             * call. Each listener gets back the ctx it subscribed with. */
            bus->listeners[l].fn(bus->listeners[l].ctx, &q->items[i]);
        }
    }
}

static const char *const EVENT_NAMES[EVT_COUNT] = {
    [EVT_GAME_STARTED]  = "game_started",
    [EVT_WAVE_STARTED]  = "wave_started",
    [EVT_WAVE_CLEARED]  = "wave_cleared",
    [EVT_SHOT_FIRED]    = "shot_fired",
    [EVT_SHOT_MISSED]   = "shot_missed",
    [EVT_PLAYER_HIT]    = "player_hit",
    [EVT_COMBO_CHANGED] = "combo_changed",
    [EVT_EXTRA_LIFE]    = "extra_life",
    [EVT_SCORE_CHANGED] = "score_changed",
    [EVT_GAME_OVER]     = "game_over",
    [EVT_COIL_ENTERED]  = "coil_entered",
    [EVT_SEGMENT_SHOT]  = "segment_shot",
    [EVT_COIL_SPLIT]    = "coil_split",
    [EVT_CRYSTAL_HIT]   = "crystal_hit",
    [EVT_CRYSTAL_BROKEN] = "crystal_broken",
    [EVT_CRYSTAL_SPROUTED] = "crystal_sprouted",
    [EVT_BLOOM_BURST]   = "bloom_burst",
    [EVT_HARVEST]       = "harvest",
    [EVT_DASHED]        = "dashed",
    [EVT_LANCE_READY]   = "lance_ready",
    [EVT_LANCE_FIRED]   = "lance_fired",
    [EVT_LUMEN_DIMMED]  = "lumen_dimmed",
    [EVT_WYRM_ARRIVED]  = "wyrm_arrived",
    [EVT_WYRM_GLANCE]   = "wyrm_glance",
    [EVT_WYRM_CORE_BROKEN] = "wyrm_core_broken",
    [EVT_WYRM_PHASE]    = "wyrm_phase",
    [EVT_WYRM_CRUMBLED] = "wyrm_crumbled",
    [EVT_WYRM_DEFEATED] = "wyrm_defeated",
    [EVT_HARVEST_RUN_STARTED] = "harvest_run_started",
    [EVT_HARVEST_RUN_ENDED]   = "harvest_run_ended",
    [EVT_MOTH_ARRIVED]  = "moth_arrived",
    [EVT_MOTH_ATE]      = "moth_ate",
    [EVT_SOWER_ARRIVED] = "sower_arrived",
    [EVT_SOWER_SHOT]    = "sower_shot",
    [EVT_SEED_DROPPED]  = "seed_dropped",
    [EVT_SEED_SHOT]     = "seed_shot",
    [EVT_SEED_SPROUTED] = "seed_sprouted",
    [EVT_WISP_ARRIVED]  = "wisp_arrived",
    [EVT_WISP_SHOT]     = "wisp_shot",
    [EVT_BLIGHT_SPREAD] = "blight_spread",
    [EVT_BLIGHT_CLEANSED] = "blight_cleansed",
    [EVT_COIL_FRENZIED] = "coil_frenzied",
    [EVT_WEAVER_ARRIVED] = "weaver_arrived",
    [EVT_WEAVER_SHOT]   = "weaver_shot",
    [EVT_THREAD_SPUN]   = "thread_spun",
    [EVT_THREAD_HIT]    = "thread_hit",
    [EVT_THREAD_CUT]    = "thread_cut",
    [EVT_MOTH_SHOT]     = "moth_shot",
    [EVT_SHOT_REFLECTED] = "shot_reflected",
    [EVT_FIELD_TRANSMUTED] = "field_transmuted",
    [EVT_COIL_PLATE_HIT] = "coil_plate_hit",
    [EVT_CAPSULE_DROPPED] = "capsule_dropped",
    [EVT_CAPSULE_TAKEN]  = "capsule_taken",
    [EVT_WEAPON_CHANGED] = "weapon_changed",
    [EVT_SPECIAL_GAINED] = "special_gained",
    [EVT_SPECIAL_USED]   = "special_used",
    [EVT_MINE_TRIPPED]   = "mine_tripped",
    [EVT_ELITE_ARRIVED]  = "elite_arrived",
    [EVT_ELITE_HIT]      = "elite_hit",
    [EVT_ELITE_KILLED]   = "elite_killed",
    [EVT_UPGRADE_OFFERED] = "upgrade_offered",
    [EVT_UPGRADE_MOVED]  = "upgrade_moved",
    [EVT_UPGRADE_CHOSEN] = "upgrade_chosen",
    [EVT_GUARDIAN_ARRIVED]  = "guardian_arrived",
    [EVT_GUARDIAN_HIT]      = "guardian_hit",
    [EVT_GUARDIAN_GLANCE]   = "guardian_glance",
    [EVT_GUARDIAN_OPENED]   = "guardian_opened",
    [EVT_GUARDIAN_CLOSED]   = "guardian_closed",
    [EVT_GUARDIAN_PHASE]    = "guardian_phase",
    [EVT_GUARDIAN_ATTACK]   = "guardian_attack",
    [EVT_VINE_CUT]          = "vine_cut",
    [EVT_RING_HEALED]       = "ring_healed",
    [EVT_GUARDIAN_DEFEATED] = "guardian_defeated",
    [EVT_MODIFIER_STARTED]  = "modifier_started",
    [EVT_THICKET_QUIET]     = "thicket_quiet",
    [EVT_SURGE_STARTED]     = "surge_started",
    [EVT_SURGE_ENDED]       = "surge_ended",
    [EVT_SHIELD_ABSORBED]   = "shield_absorbed",
    [EVT_CHAIN_BLAST]       = "chain_blast",
};

const char *event_type_name(EventType type)
{
    return (type >= 0 && type < EVT_COUNT) ? EVENT_NAMES[type] : NULL;
}

EventType event_type_from_name(const char *name)
{
    for (int i = 0; i < EVT_COUNT; i++) {
        /* An event added to the enum but not to EVENT_NAMES has a NULL name:
         * skip it instead of handing NULL to strcmp (a crash). */
        if (EVENT_NAMES[i] != NULL && SDL_strcmp(name, EVENT_NAMES[i]) == 0) {
            return (EventType)i;
        }
    }
    return EVT_COUNT;
}
