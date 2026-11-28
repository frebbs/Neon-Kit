/* =============================================================================
 * core/events.h: the EVENT BUS (gameplay says what happened, others react)
 *
 * The game rules (game/world.c) don't play sounds or unlock achievements.
 * They only EMIT events: "a segment was shot at x = 812", "wave 3 was
 * cleared without losing a life". Each event is a small struct, written into
 * a fixed-size queue inside the World during one tick.
 *
 * After the tick, the App DISPATCHES the queue: every event is handed to
 * every LISTENER that subscribed (the sound player, the achievement system).
 * The rules never know who's listening, so new listeners (a stats screen,
 * Steam achievements...) can be added without touching gameplay code.
 *
 *     world_update --emit--> EventQueue --dispatch--> EventBus --> listeners
 *
 * A listener is a FUNCTION POINTER plus a 'void *ctx': an untyped pointer to
 * whatever data that listener needs (the Audio mixer, the Achievements
 * struct). The bus just stores the pointer and passes it back; only the
 * listener knows what it really points to. This "callback + user data" pair
 * is how C does what other languages do with closures or objects.
 *
 * No malloc anywhere: the queue and the listener list are fixed arrays.
 * ============================================================================= */
#pragma once

#include <stdbool.h>

/* Everything gameplay can report. Names (for data files) come from
 * event_type_name / event_type_from_name, in the same order. */
typedef enum EventType {
    EVT_GAME_STARTED,    /* a new game began (also after "play again") */
    EVT_WAVE_STARTED,    /* wave 'wave' is about to start */
    EVT_WAVE_CLEARED,    /* every Coil segment of wave 'wave' destroyed; see flawless/perfect */
    EVT_SHOT_FIRED,      /* the Pruner fired; value = the weapon (0 = the basic shot) */
    EVT_SHOT_MISSED,     /* a player shot left the top of the field */
    EVT_PLAYER_HIT,      /* the player lost a life; value = what hit it (defined with the creatures, M2+) */
    EVT_COMBO_CHANGED,   /* the multiplier changed; value = the new one (1 = the chain broke) */
    EVT_EXTRA_LIFE,      /* a life was gained */
    EVT_SCORE_CHANGED,   /* value = points just added ('score' is the new total) */
    EVT_GAME_OVER,       /* 'score' and 'wave' are the final ones */
    /* Coils and crystals (M1-M3). */
    EVT_COIL_ENTERED,    /* a Coil came onto the field; value = its length */
    EVT_SEGMENT_SHOT,    /* a Coil segment was shot; value = 1 for a head, 0 for a body segment */
    EVT_COIL_SPLIT,      /* that shot cut a Coil in two */
    EVT_CRYSTAL_HIT,     /* a shot chipped a crystal */
    EVT_CRYSTAL_BROKEN,  /* a shot destroyed a crystal */
    EVT_CRYSTAL_SPROUTED, /* the Rootline grew a crystal in the root zone */
    EVT_BLOOM_BURST,     /* a bloom crystal burst (one event per bloom of a chain) */
    EVT_HARVEST,         /* a wave was cleared with lumen crystals standing; value = how many */
    EVT_DASHED,          /* the Pruner started a slip dash */
    EVT_LANCE_READY,     /* the lance is charged (enough crystals broken) */
    EVT_LANCE_FIRED,     /* the lance was released; value = Coil segments it destroyed */
    EVT_LUMEN_DIMMED,    /* a Coil touched a lumen crystal: it won't pay at this wave's harvest */
    EVT_WYRM_ARRIVED,    /* the Lattice Wyrm (Glasswood's guardian) came onto the field */
    EVT_WYRM_GLANCE,     /* a shot glanced off its armour; value = armour left on a head (0 = a plate) */
    EVT_WYRM_CORE_BROKEN, /* one of its weak points broke (it is cut there) */
    EVT_WYRM_PHASE,      /* it moulted (value 1) or went frenzied (value 2) */
    EVT_WYRM_CRUMBLED,   /* a piece with no core left fell into crystals */
    EVT_WYRM_DEFEATED,   /* every piece of it is gone */
    EVT_HARVEST_RUN_STARTED,
    EVT_HARVEST_RUN_ENDED, /* value = lumens shot */
    EVT_MOTH_ARRIVED,    /* a Lantern Moth came onto the field */
    EVT_MOTH_ATE,        /* a moth ate a crystal; value = 1 for a lumen */
    EVT_MOTH_SHOT,       /* a moth was shot; value = its points */
    /* The Sower, the Blight Wisp and the Weaver (M7, 2026-11-28). */
    EVT_SOWER_ARRIVED,   /* a Sower drifted onto the field */
    EVT_SOWER_SHOT,      /* a Sower was shot */
    EVT_SEED_DROPPED,    /* a Sower dropped a seed */
    EVT_SEED_SHOT,       /* a seed was shot before it sprouted */
    EVT_SEED_SPROUTED,   /* a seed grew into a crystal */
    EVT_WISP_ARRIVED,    /* a Blight Wisp came onto the field */
    EVT_WISP_SHOT,       /* a Wisp was shot */
    EVT_BLIGHT_SPREAD,   /* a crystal was blighted; value = 1 by a Wisp, 0 by spreading */
    EVT_BLIGHT_CLEANSED, /* a shot cleansed blight; value = how many crystals */
    EVT_COIL_FRENZIED,   /* a Coil's head touched blight: it is frenzied */
    EVT_WEAVER_ARRIVED,  /* a Weaver reached its gap and began spinning */
    EVT_WEAVER_SHOT,     /* a Weaver was shot */
    EVT_THREAD_SPUN,     /* a thread now crosses a gap */
    EVT_THREAD_HIT,      /* a shot was stopped by a thread */
    EVT_THREAD_CUT,      /* a thread was cut (an anchor broke, or the lance) */
    /* Mirror crystals, the grove's crystal mix and the Coil types (M6 / M7, 2026-11-28). */
    EVT_SHOT_REFLECTED,  /* a mirror crystal turned a shot; value = 0 up-left, 1 up-right */
    EVT_FIELD_TRANSMUTED, /* a new grove changed the standing crystals' kinds; value = how many */
    EVT_COIL_PLATE_HIT,  /* a shot hit the plate on an Armoured Coil's head; value = hits the plate still takes */
    /* Rewards (M8, 2026-11-28): capsules, weapons, specials, upgrades, Elites. */
    EVT_CAPSULE_DROPPED, /* a capsule fell out of something; value = its CapsuleKind (3 = a special) */
    EVT_CAPSULE_TAKEN,   /* the Pruner picked one up; value = its CapsuleKind */
    EVT_WEAPON_CHANGED,  /* the capsule weapon changed; value = its level now (0 = it ran out or was lost) */
    EVT_SPECIAL_GAINED,  /* a special went into a slot; value = its SpecialType (0 = the rack was full: points instead) */
    EVT_SPECIAL_USED,    /* a special was fired; value = its SpecialType */
    EVT_MINE_TRIPPED,    /* a Coil head touched a Seed Mine; value = segments it lost */
    EVT_ELITE_ARRIVED,   /* a creature came as an Elite */
    EVT_ELITE_HIT,       /* an Elite took a hit and lives; value = hits it still takes */
    EVT_ELITE_KILLED,    /* an Elite was destroyed */
    EVT_UPGRADE_OFFERED, /* the choose-1-of-3 screen opened; value = how many are offered */
    EVT_UPGRADE_MOVED,   /* the cursor on it moved */
    EVT_UPGRADE_CHOSEN,  /* an upgrade was taken; value = its UpgradeType */
    /* The four guardians that aren't Coils (M8, 2026-11-28; game/boss.h). */
    EVT_GUARDIAN_ARRIVED,  /* its fight began; value = its GuardianKind */
    EVT_GUARDIAN_HIT,      /* its weak point was hurt; value = health left */
    EVT_GUARDIAN_GLANCE,   /* a shot did nothing to it (closed petals, a closed heart, a chip off a vine's root) */
    EVT_GUARDIAN_OPENED,   /* its weak point opened (petals apart, the lure lit, the core recoiling, the heart open) */
    EVT_GUARDIAN_CLOSED,   /* ...and closed again */
    EVT_GUARDIAN_PHASE,    /* its health passed a phase mark; value = the phase now (1 or 2) */
    EVT_GUARDIAN_ATTACK,   /* it did its thing; value = a BossAttack (seeds, a pull, a vine, a pulse) */
    EVT_VINE_CUT,          /* one of Tanglewood's vines was cut at the root; value = how many so far */
    EVT_RING_HEALED,       /* a ring round the Blight Heart was healed; value = which (0 = the outermost) */
    EVT_GUARDIAN_DEFEATED, /* ANY guardian was beaten, the Wyrm too; value = its GuardianKind */
    /* Modes (M10, 2026-11-28). */
    EVT_MODIFIER_STARTED,  /* a grove with a modifier began (Endless, Daily); value = its GroveModifier */
    EVT_THICKET_QUIET,     /* Classic's last guardian was beaten: the hand-made list is done; value = times round so far */
    /* Power-ups, second round (2026-11-28). */
    EVT_SURGE_STARTED,     /* a SURGE capsule was taken; value = its SurgeType */
    EVT_SURGE_ENDED,       /* the surge ran out; value = its SurgeType */
    EVT_SHIELD_ABSORBED,   /* a SHIELD took a hit that would have destroyed the Pruner */
    EVT_CHAIN_BLAST,       /* CHAIN REACTION: a destroyed segment blew up the Coils round it; value = segments it took */
    /* New events are added here as each milestone builds its rules
     * (crystal types in M6, creatures in M7...), each with a name in
     * events.c, a sound row in audio/sound_events.c if it makes one, and
     * (if it should count) a stat in systems/stats.c. */
    EVT_COUNT
} EventType;

/* One event. Besides the type-specific 'value', every event carries a
 * SNAPSHOT of the game at that moment (wave, lives, score, difficulty), so
 * a listener never has to reach back into the World to make sense of it. */
typedef struct GameEvent {
    EventType type;
    int   value;        /* meaning depends on 'type' (see above) */
    float x;            /* where it happened, in game units (for stereo panning) */
    int   wave;
    int   lives;        /* lives left AFTER the event */
    int   score;
    int   difficulty;   /* a Difficulty value */
    int   mode;         /* M13: a GameMode value (an int, like difficulty: core/ doesn't include game/) */
    bool  flawless;     /* EVT_WAVE_CLEARED: no life lost during the wave */
    bool  perfect;      /* EVT_WAVE_CLEARED: no shot missed during the wave */
    bool  cheated;      /* a dev cheat was used this game: achievements ignore the event */
} GameEvent;

/* --------------------------------------------------------------------------
 * The queue: events of ONE tick
 * -------------------------------------------------------------------------- */

/* Far more than one tick normally produces. Neon Bulwark's worst case (a
 * smart bomb clearing a full wave: ~280 events) needed more than 256; a
 * Prune Wave or a bloom chain here can do the same, so 1024 leaves room. */
enum { EVENT_QUEUE_MAX = 1024 };

typedef struct EventQueue {
    GameEvent items[EVENT_QUEUE_MAX];
    int       count;
    int       dropped;   /* events lost because the queue was full (should stay 0) */
} EventQueue;

void events_clear(EventQueue *q);

/* Copies '*e' into the queue. Returns false (and counts a drop) if full.
 * 'const GameEvent *': we only read the caller's event, never change it. */
bool events_push(EventQueue *q, const GameEvent *e);

/* --------------------------------------------------------------------------
 * The bus: who listens
 * -------------------------------------------------------------------------- */

/* The type of a listener function. Read it as: "EventListener is a POINTER
 * to a function that takes (void *, const GameEvent *) and returns nothing". */
typedef void (*EventListener)(void *ctx, const GameEvent *e);

enum { EVENT_BUS_MAX_LISTENERS = 8 };

typedef struct EventBus {
    struct {
        EventListener fn;
        void         *ctx;   /* BORROWED: the bus never frees it */
    } listeners[EVENT_BUS_MAX_LISTENERS];
    int count;
} EventBus;

void event_bus_init(EventBus *bus);

/* Adds a listener. 'ctx' must stay valid as long as the bus is used (in the
 * game it points into App, which outlives everything). Returns false if
 * the list is full. */
bool event_bus_subscribe(EventBus *bus, EventListener fn, void *ctx);

/* Sends every event in 'q', oldest first, to every listener in the order
 * they subscribed. The queue is not changed. */
void event_bus_dispatch(const EventBus *bus, const EventQueue *q);

/* "enemy_killed" etc., for data files and logs. NULL / EVT_COUNT if unknown. */
const char *event_type_name(EventType type);
EventType   event_type_from_name(const char *name);
