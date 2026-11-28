/* =============================================================================
 * audio/sound_events.c: event -> sound table (see sound_events.h)
 * ============================================================================= */

#include "audio/sound_events.h"

#include "audio/audio.h"
#include "core/config.h"
#include "core/math.h"
#include "game/boss.h"      /* GuardianKind, BossAttack */
#include "game/rewards.h"   /* SpecialType: which special an EVT_SPECIAL_USED was */

/* One row per event type that makes a sound. Events not listed (score
 * changes, missed shots...) are silent. The volumes are the ones tuned in
 * M3 when the rules still requested sounds directly. */
typedef struct EventSound {
    bool  has_sound;
    SfxId id;
    float volume;
} EventSound;

/* M16: which sound each event plays, and how loud: the game's mix, kept
 * with the sounds themselves rather than in data/tuning.cfg. */
static const EventSound EVENT_SOUNDS[EVT_COUNT] = {
    [EVT_SHOT_FIRED]    = { true, SFX_PRUNER_SHOT,    0.7f },
    [EVT_PLAYER_HIT]    = { true, SFX_PLAYER_EXPLODE, 1.0f },
    [EVT_WAVE_STARTED]  = { true, SFX_WAVE_START,     0.8f },
    [EVT_WAVE_CLEARED]  = { true, SFX_WAVE_CLEAR,     0.9f },
    [EVT_COMBO_CHANGED] = { true, SFX_COMBO_UP,       0.8f },   /* silent when it breaks (value 1): see below */
    [EVT_EXTRA_LIFE]    = { true, SFX_EXTRA_LIFE,     1.0f },
    /* Neon Thicket's own synth sounds (audio/sfx.c). */
    [EVT_COIL_ENTERED]  = { true, SFX_COIL_ENTER,     0.9f },
    [EVT_SEGMENT_SHOT]  = { true, SFX_SEGMENT_POP,    0.9f },   /* a head: see below */
    [EVT_COIL_SPLIT]    = { true, SFX_COIL_SPLIT,     0.8f },
    [EVT_CRYSTAL_HIT]   = { true, SFX_CRYSTAL_CHIP,   0.8f },
    [EVT_CRYSTAL_BROKEN] = { true, SFX_CRYSTAL_SHATTER, 0.9f },
    [EVT_CRYSTAL_SPROUTED] = { true, SFX_CRYSTAL_SPROUT, 0.7f },
    [EVT_BLOOM_BURST]   = { true, SFX_BLAST,          0.9f },   /* Bulwark's deep thump fits a burst */
    [EVT_HARVEST]       = { true, SFX_MEDAL,          1.0f },   /* a sparkly ping */
    [EVT_DASHED]        = { true, SFX_DASH,           0.8f },
    [EVT_LANCE_READY]   = { true, SFX_LANCE_READY,    0.9f },
    [EVT_LANCE_FIRED]   = { true, SFX_LANCE_FIRE,     1.0f },
    [EVT_LUMEN_DIMMED]  = { true, SFX_LUMEN_DIM,      0.7f },
    /* The guardian and the Harvest Run. */
    [EVT_WYRM_ARRIVED]  = { true, SFX_WYRM_ARRIVE,    1.0f },
    [EVT_WYRM_GLANCE]   = { true, SFX_WYRM_GLANCE,    0.7f },
    [EVT_WYRM_CORE_BROKEN] = { true, SFX_WYRM_CORE,   1.0f },
    [EVT_WYRM_PHASE]    = { true, SFX_WYRM_PHASE,     0.9f },
    [EVT_WYRM_CRUMBLED] = { true, SFX_CRYSTAL_SHATTER, 1.0f },
    [EVT_WYRM_DEFEATED] = { true, SFX_WYRM_DEFEAT,    1.0f },
    [EVT_HARVEST_RUN_STARTED] = { true, SFX_HARVEST_RUN, 1.0f },
    [EVT_HARVEST_RUN_ENDED]   = { true, SFX_HARVEST_END, 1.0f },
    [EVT_MOTH_ARRIVED]  = { true, SFX_MOTH_ARRIVE,    0.8f },
    [EVT_MOTH_ATE]      = { true, SFX_MOTH_EAT,       0.6f },
    [EVT_MOTH_SHOT]     = { true, SFX_MOTH_SHOT,      0.9f },
    /* The Sower, the Blight Wisp and the Weaver (approved 2026-11-28). A
     * shot creature reuses the moth's pop; a sprout the Rootline's. */
    [EVT_SOWER_ARRIVED] = { true, SFX_SOWER_ARRIVE,   0.8f },
    [EVT_SOWER_SHOT]    = { true, SFX_MOTH_SHOT,      0.9f },
    [EVT_SEED_DROPPED]  = { true, SFX_SEED_DROP,      0.5f },
    [EVT_SEED_SHOT]     = { true, SFX_SEED_SHOT,      0.8f },
    [EVT_SEED_SPROUTED] = { true, SFX_CRYSTAL_SPROUT, 0.5f },
    [EVT_WISP_ARRIVED]  = { true, SFX_WISP_ARRIVE,    0.8f },
    [EVT_WISP_SHOT]     = { true, SFX_MOTH_SHOT,      0.9f },
    [EVT_BLIGHT_SPREAD] = { true, SFX_BLIGHT_SPREAD,  0.45f },
    [EVT_BLIGHT_CLEANSED] = { true, SFX_BLIGHT_CLEANSED, 0.9f },
    [EVT_COIL_FRENZIED] = { true, SFX_FRENZY,         0.6f },
    [EVT_WEAVER_ARRIVED] = { true, SFX_WEAVER_ARRIVE, 0.8f },
    [EVT_WEAVER_SHOT]   = { true, SFX_MOTH_SHOT,      0.9f },
    [EVT_THREAD_SPUN]   = { true, SFX_THREAD_SPIN,    0.8f },
    [EVT_THREAD_HIT]    = { true, SFX_WYRM_GLANCE,    0.45f },
    [EVT_THREAD_CUT]    = { true, SFX_THREAD_CUT,     0.9f },
    /* M6 / M7 (2026-11-28): stand-ins from the sounds the game has (TD-011).
     * A mirror's ping and a plate's knock are both a glance; the field
     * changing kind is a chorus of sprouts. */
    [EVT_SHOT_REFLECTED] = { true, SFX_MIRROR_PING,  0.6f },
    [EVT_FIELD_TRANSMUTED] = { true, SFX_FIELD_SHIFT, 0.9f },
    [EVT_COIL_PLATE_HIT] = { true, SFX_PLATE_KNOCK,   0.8f },
    /* Rewards (M8, 2026-11-28): Neon Bulwark's power-up sounds, which were
     * waiting in the synth unused, and stand-ins from the game's own
     * (TD-012). A weapon only sounds when it ENDS and a special by its kind:
     * see below. */
    [EVT_CAPSULE_DROPPED] = { true, SFX_PICKUP_DROP,  0.8f },
    [EVT_CAPSULE_TAKEN]  = { true, SFX_POWERUP,       0.9f },
    [EVT_WEAPON_CHANGED] = { true, SFX_POWER_DOWN,    0.8f },
    [EVT_SPECIAL_USED]   = { true, SFX_SPECIAL_USE,   1.0f },
    [EVT_MINE_TRIPPED]   = { true, SFX_BLAST,         1.0f },
    [EVT_ELITE_ARRIVED]  = { true, SFX_ELITE_ARRIVE,  0.7f },
    [EVT_ELITE_HIT]      = { true, SFX_ELITE_HIT,     0.8f },
    [EVT_ELITE_KILLED]   = { true, SFX_BLAST,         0.9f },
    [EVT_UPGRADE_OFFERED] = { true, SFX_UPGRADE_OFFER, 0.9f },
    [EVT_UPGRADE_MOVED]  = { true, SFX_MENU_MOVE,     1.0f },
    [EVT_UPGRADE_CHOSEN] = { true, SFX_ACHIEVEMENT,   1.0f },
    /* The four other guardians (2026-11-28): the Wyrm's sounds and other
     * stand-ins (TD-013) until the M12 sound pass gives each its own voice. */
    [EVT_GUARDIAN_ARRIVED]  = { true, SFX_WYRM_ARRIVE,  1.0f },
    [EVT_GUARDIAN_HIT]      = { true, SFX_GUARD_HIT,    0.8f },
    [EVT_GUARDIAN_GLANCE]   = { true, SFX_WYRM_GLANCE,  0.7f },
    [EVT_GUARDIAN_OPENED]   = { true, SFX_GUARD_OPEN,   0.9f },
    [EVT_GUARDIAN_CLOSED]   = { true, SFX_GUARD_CLOSE,  0.8f },
    [EVT_GUARDIAN_PHASE]    = { true, SFX_WYRM_PHASE,   0.9f },
    [EVT_GUARDIAN_ATTACK]   = { true, SFX_BOSS_ALARM,   0.6f },
    [EVT_VINE_CUT]          = { true, SFX_THREAD_CUT,   1.0f },
    [EVT_RING_HEALED]       = { true, SFX_MEDAL,        0.9f },
    [EVT_GUARDIAN_DEFEATED] = { true, SFX_WYRM_DEFEAT,  1.0f },   /* not for the Wyrm (it has EVT_WYRM_DEFEATED): see below */
    /* Modes (M10): stand-ins from the sounds there are (TECH_DEBT TD-014). */
    [EVT_MODIFIER_STARTED]  = { true, SFX_MODIFIER,     0.9f },   /* a two-tone call: this grove has a twist */
    [EVT_THICKET_QUIET]     = { true, SFX_VICTORY,      1.0f },
    /* Power-ups, second round. */
    [EVT_SURGE_STARTED]     = { true, SFX_SURGE_ON,     1.0f },
    [EVT_SURGE_ENDED]       = { true, SFX_POWER_DOWN,   0.8f },
    [EVT_SHIELD_ABSORBED]   = { true, SFX_SHIELD_BREAK, 1.0f },
    [EVT_CHAIN_BLAST]       = { true, SFX_BLAST,        0.55f },   /* the long triumphant arpeggio */
};

bool sound_for_event(const GameEvent *e, SfxId *id, float *volume, float *pan)
{
    if (e->type < 0 || e->type >= EVT_COUNT || !EVENT_SOUNDS[e->type].has_sound) {
        return false;
    }
    if (e->type == EVT_WAVE_CLEARED && e->value == 1) {
        return false;   /* a guardian wave: the guardian's defeat plays its own sounds */
    }
    if (e->type == EVT_COMBO_CHANGED && e->value <= 1) {
        return false;   /* only a RISING combo chimes; a broken chain is silent */
    }
    if (e->type == EVT_WEAPON_CHANGED && e->value > 0) {
        return false;   /* gained or levelled up: the capsule's own chime says it; only running out sounds */
    }
    if (e->type == EVT_GUARDIAN_DEFEATED && e->value == 0) {
        return false;   /* GuardianKind 0 is the Wyrm: EVT_WYRM_DEFEATED already played this sound */
    }
    *id     = EVENT_SOUNDS[e->type].id;
    *volume = EVENT_SOUNDS[e->type].volume;
    if (e->type == EVT_SPECIAL_USED) {   /* value = a SpecialType: each has its own voice (M12) */
        switch (e->value) {
        case SPECIAL_PRUNE:  *id = SFX_SPECIAL_PRUNE;  break;
        case SPECIAL_MINE:   *id = SFX_SPECIAL_MINE;   break;
        case SPECIAL_STASIS: *id = SFX_SPECIAL_STASIS; break;
        case SPECIAL_BURST:  *id = SFX_SPECIAL_BURST;  break;
        case SPECIAL_DRONE:  *id = SFX_SPECIAL_DRONE;  break;
        case SPECIAL_ARC:    *id = SFX_SPECIAL_ARC;    break;
        case SPECIAL_SHIELD: *id = SFX_SPECIAL_SHIELD; break;
        default: break;
        }
    }
    if (e->type == EVT_GUARDIAN_ARRIVED) {   /* value = a GuardianKind: each its own entrance */
        switch (e->value) {
        case GUARDIAN_MATRIARCH:  *id = SFX_MATRIARCH_ARRIVE; break;
        case GUARDIAN_LANTERN:    *id = SFX_LANTERN_ARRIVE;   break;
        case GUARDIAN_TANGLEWOOD: *id = SFX_TANGLE_ARRIVE;    break;
        case GUARDIAN_HEART:      *id = SFX_HEART_ARRIVE;     break;
        default: break;   /* the Wyrm keeps its own growl */
        }
    }
    if (e->type == EVT_GUARDIAN_ATTACK) {   /* value = a BossAttack */
        switch (e->value) {
        case BOSS_ATTACK_VOLLEY:      *id = SFX_GUARD_VOLLEY; break;
        case BOSS_ATTACK_PULL_WARN:   *id = SFX_GUARD_WARN;   break;
        case BOSS_ATTACK_PULL:        *id = SFX_GUARD_PULL;   break;
        case BOSS_ATTACK_VINE:        *id = SFX_GUARD_VINE;   break;
        case BOSS_ATTACK_VINE_ROOTED: *id = SFX_GUARD_PULL;   break;   /* a vine taking root: the deep rumble */
        case BOSS_ATTACK_PULSE:       *id = SFX_GUARD_PULSE;  break;
        default: break;
        }
    }
    if (e->type == EVT_SEGMENT_SHOT && e->value == 1) {
        *id = SFX_HEAD_BURST;            /* a head goes with a thump and a falling chime */
        *volume = 1.0f;
    }
    /* x 0..GAME_WIDTH -> pan -1..+1 */
    *pan    = clampf(e->x / (float)GAME_WIDTH * 2.0f - 1.0f, -1.0f, 1.0f);
    return true;
}

void sound_events_listener(void *ctx, const GameEvent *e)
{
    /* The bus gives us back the pointer we subscribed with. We KNOW it's
     * the App's Audio, so converting 'void *' back to 'Audio *' is safe. */
    Audio *audio = ctx;
    SfxId id;
    float volume, pan;
    if (sound_for_event(e, &id, &volume, &pan)) {
        audio_play(audio, id, volume, pan);
    }
}
