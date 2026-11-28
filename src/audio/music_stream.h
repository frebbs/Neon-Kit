/* =============================================================================
 * audio/music_stream.h: which music tracks exist, and loading them ON DEMAND
 *
 * A game has a handful of loops (the sample: the menu's and one for play),
 * each with an optional CALM layer (audio.h). A track is decoded whole into
 * memory (music.h): about 5.8 MB for 30 s, twice that with its calm layer,
 * so a game with eleven tracks would hold some 127 MB and take seconds to
 * decode at start-up. Instead only the menu's loop is loaded at start-up,
 * and a WORKER THREAD decodes the others when they are wanted. Tracks no
 * longer wanted are freed.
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

/* Every track. A MusicId is also its SLOT in the mixer (Audio.music[id])
 * and its column in tune.music_gain. */
typedef enum MusicId {
    MUSIC_MENU,                 /* title and menus: assets/music/menu.ogg */
    /* The game's tracks (game/music.def): each GAME_MUSIC(ID, "stem") line
     * is MUSIC_ID here, read from assets/music/<stem>.ogg (and its calm
     * layer <stem>_calm.ogg). A game with no list has one: MUSIC_GAME. */
#define GAME_MUSIC(id, stem) MUSIC_##id,
#include "game/music.def"
#undef GAME_MUSIC
    MUSIC_COUNT,
} MusicId;

/* tune.music_gain has one column per track, MUSIC_GAIN_COLUMNS of them: a
 * game with more tracks than that needs the list (core/tuning_kit_list.h) widened. */
enum { MUSIC_GAIN_COLUMNS = 16 };
_Static_assert((int)MUSIC_COUNT <= (int)MUSIC_GAIN_COLUMNS, "more music tracks than tune.music_gain has columns");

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

/* The file of track 'id' ("assets/music/game.ogg"), or of its calm layer. */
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
