/* =============================================================================
 * systems/kvfile.h: reading and writing small "key = value" text files
 *
 * The save file, the achievement progress file and the achievement
 * definitions (data/achievements.txt) all use the same simple format:
 *
 *     # a comment
 *     [section]          <- optional: starts a named group of keys
 *     key = value
 *
 * kv_parse walks the text line by line and calls a CALLBACK for every
 * "key = value" line, with the spaces around key and value removed. What
 * the keys mean is up to the caller: this module only knows the format.
 * Bad lines (no '=', empty key) are skipped, so a damaged file never stops
 * the game.
 *
 * Pure helpers with no state of their own: the caller owns every buffer
 * and the 'ctx' it hands through. Used by the save, scores, stats and
 * achievements files and by the tuning file (core/tuning.c).
 *
 * Example (the pattern of src/systems/stats.c):
 *     static void on_entry(void *ctx, const char *section, const char *key, const char *value)
 *     {
 *         Stats *s = ctx;
 *         long n;
 *         if (kv_parse_int(value, &n)) { ... }   // copy what is kept: 'key' dies after the call
 *     }
 *     kv_parse(text, on_entry, s);
 *     if (!kv_appendf(buffer, size, &used, "%s = %lld\n", key, value)) return 0;
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <SDL3/SDL_stdinc.h>   /* SDL_PRINTF_FORMAT_STRING / SDL_PRINTF_VARARG_FUNC */

/* The sizes of kv_parse's buffers ('\0' included). */
enum {
    KV_MAX_KEY   = 64,    /* longer keys/sections are cut to fit */
    KV_MAX_VALUE = 160,   /* longer values are cut to fit */
};

/* Called once per "key = value" line. 'section' is the name inside the
 * last [brackets] seen, or "" before any. The three strings are only valid
 * during the call (they live in kv_parse's local buffers): copy what you keep. */
typedef void (*KvCallback)(void *ctx, const char *section, const char *key, const char *value);

/* Parses 'text' (0-terminated, only read), calling 'fn(ctx, ...)' for every
 * entry, in the order of the file. Lines starting with '#' are comments.
 * 'ctx' is passed through untouched (the caller's own struct). */
void kv_parse(const char *text, KvCallback fn, void *ctx);

/* Parses a whole number (base 10) into '*out'. Returns false (and leaves
 * '*out' alone) unless ALL of 'text' was a number. No range check beyond
 * what a long holds: the caller clamps. */
bool kv_parse_int(const char *text, long *out);

/* Loads the file at 'path' and parses it (the file's buffer is freed before
 * returning). Returns false if it can't be read; 'fn' is then never called. */
bool kv_parse_file(const char *path, KvCallback fn, void *ctx);

/* Writes 'len' bytes of 'text' to 'path' SAFELY: to "<path>.tmp" first,
 * then renames it over the old file, so a crash mid-write can't leave a
 * half-written file (no fsync: a power cut can still lose a fresh save,
 * TECH_DEBT TD-036). False, with a log line, if either step failed. */
bool kv_write_file(const char *path, const char *text, size_t len);

/* Builds the full path of 'file_name' in the game's pref folder
 * (~/.local/share/<GAME_SAVE_ORG>/<GAME_SAVE_APP>/, game/game_info.h) into
 * 'out' ('size' bytes; SDL creates the folder if needed). False if SDL has
 * none, or if the path did not fit. */
bool kv_pref_path(const char *file_name, char *out, size_t size);

/* M14: builds a file in a buffer, one printf-style piece at a time. Writes
 * at buffer + *used and moves *used on; false if it doesn't fit (the
 * caller gives up: a cut-off file must never be written). Used by every
 * *_format function (save, scores, stats, achievements), which each had
 * their own copy of these lines. The VARARG_FUNC note lets the compiler
 * check the format string against the arguments, as it does for printf. */
bool kv_appendf(char *buffer, size_t size, size_t *used, SDL_PRINTF_FORMAT_STRING const char *fmt, ...)
    SDL_PRINTF_VARARG_FUNC(4);
