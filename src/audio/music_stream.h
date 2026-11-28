/* =============================================================================
 * audio/music_stream.h: which music tracks exist, and loading them ON DEMAND
 *
 * The game has eleven loops (the menu's, one per grove, one per guardian),
 * each with a CALM layer (audio.h). A track is decoded whole into memory
 * (music.h): about 5.8 MB for 30 s, twice that with its calm layer, so all
 * eleven would hold some 127 MB and take seconds to decode at start-up.
 * Instead only the menu's loop is loaded at start-up, and a WORKER THREAD
 * decodes the others when they are wanted: the grove being played, its
 * guardian's, and the next grove's just before it begins. Tracks no longer
 * wanted are freed. (The same idea as the picture streamer in game/art.h.)
 *
 * THREADS: the worker only ever touches its own two Music buffers and the
 * few fields below marked "under lock". Handing a finished track to the
 * mixer (audio_adopt_music) and freeing one (audio_drop_music) happen on
 * the MAIN thread, inside the audio stream's lock, and never to the track
 * that is playing, so the audio thread can't be reading a buffer as it
 * changes.
 *
 * Ownership: the App embeds one MusicStream and owns its thread, mutex and
 * condition; music_stream_stop releases them and must run BEFORE
 * audio_shutdown.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL.h>
#include "audio/audio.h"

enum { MUSIC_GROVES = 5 };   /* one loop and one guardian per grove (core/app.c checks it against GROVE_COUNT) */

/* Every track. A MusicId is also its SLOT in the mixer (Audio.music[id])
 * and its column in tune.music_gain. */
typedef enum MusicId {
    MUSIC_MENU,                 /* title and menus */
    /* The five groves' loops, IN GROVE ORDER (MUSIC_GROVE_FIRST + grove)... */
    MUSIC_GLASSWOOD, MUSIC_EMBER_HOLLOW, MUSIC_TIDELIGHT_REEF, MUSIC_CIRCUIT_ORCHARD, MUSIC_DUSKHEART,
    /* ...and their guardians' tracks, in the same order (MUSIC_GUARDIAN_FIRST + grove). */
    MUSIC_WYRM, MUSIC_MATRIARCH, MUSIC_ABYSS_LANTERN, MUSIC_TANGLEWOOD, MUSIC_BLIGHT_HEART,
    MUSIC_COUNT,
    /* Other names for some of the above (an enum may give one number two names). */
    MUSIC_GROVE_FIRST    = MUSIC_GLASSWOOD,
    MUSIC_GUARDIAN_FIRST = MUSIC_WYRM,
    MUSIC_GAME           = MUSIC_GLASSWOOD,   /* the first grove's loop */
    MUSIC_GUARDIAN       = MUSIC_WYRM,        /* the first guardian's */
} MusicId;

/* The two runs really are MUSIC_GROVES long each (the build stops if not). */
_Static_assert(MUSIC_GUARDIAN_FIRST - MUSIC_GROVE_FIRST == MUSIC_GROVES && MUSIC_COUNT - MUSIC_GUARDIAN_FIRST == MUSIC_GROVES,
               "a loop and a guardian track per grove");

typedef struct MusicStream {
    SDL_Thread    *thread;      /* OWNED: joined in music_stream_stop; NULL = not running (no sound device) */
    SDL_Mutex     *lock;        /* OWNED */
    SDL_Condition *wake;        /* OWNED: the worker sleeps on it until there is a job */
    bool           quit;        /* main -> worker: stop (under lock) */
    int            job;         /* main -> worker: the MusicId to decode, or -1 (under lock) */
    bool           busy;        /* the worker is decoding right now (under lock) */
    int            done;        /* worker -> main: the MusicId decoded, or -1 (under lock) */
    bool           done_ok;     /*   ...false: the file is missing or broken */
    Music          done_full;   /*   ...its samples: OWNED here until the main thread takes them */
    Music          done_calm;   /*   ...and its calm layer's (empty if it has none) */
    bool           failed[MUSIC_COUNT];   /* tracks that couldn't be loaded: not asked for again (main thread only) */
} MusicStream;

/* The file of track 'id' ("assets/music/glasswood.ogg"), or of its calm layer. */
const char *music_track_path(MusicId id, bool calm);

/* Loads the menu's loop now and starts the worker. Does nothing without a
 * sound device (the game is silent then). */
void music_stream_start(MusicStream *s, Audio *a);

/* Once a frame, on the main thread. 'want' lists the tracks needed now or
 * soon, most urgent first; the menu's is always kept. Hands a finished
 * decode to the mixer, frees tracks no longer wanted (never the one
 * playing) and gives the worker the next missing one. */
void music_stream_update(MusicStream *s, Audio *a, const MusicId *want, int count);

/* Stops the worker and frees what it was holding. Safe if never started. */
void music_stream_stop(MusicStream *s);
