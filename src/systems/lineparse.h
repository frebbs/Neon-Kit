/* =============================================================================
 * systems/lineparse.h: the pieces of a reader for a game's own text files
 *
 * A game that keeps its levels, waves or rooms in a text file of its own
 * (one thing a line, "key=value" words, lists with commas) needs the same
 * small pieces every time; the GRAMMAR (which words mean what) stays the
 * game's. These are the pieces:
 *
 *   LineParse                 where the reading is (the line number) and
 *                             the FIRST mistake, as "line 12: ..." in the
 *                             caller's buffer
 *   lineparse_next_line       one line of the text, its '#' comment cut off
 *   lineparse_word            the next word of a line (cut at spaces)
 *   lineparse_item            the next item of a list (cut at commas)
 *   lineparse_whole / _decimal  a number that fills ALL of a word ("12x" is refused)
 *   lineparse_key             a word's place in a table of keywords
 *   lineparse_fail            notes a mistake (printf-style)
 *
 * Everything works IN PLACE on a copy of a line the caller owns (a local
 * char array): a word or an item is cut off by writing a '\0' over the
 * space or comma after it, and the pointer handed back points into that
 * copy. So the text handed in is never changed, nothing is allocated, and
 * a word lives exactly as long as the caller's line buffer. Moved here from
 * Neon Thicket's wave file.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <stddef.h>   /* size_t */
#include <SDL3/SDL_stdinc.h>

typedef struct LineParse {
    char  *error;        /* BORROWED: the caller's buffer for the first mistake (may be NULL) */
    size_t error_size;
    int    line;         /* the line being read, from 1 (0 before the first) */
    bool   failed;       /* a mistake has been noted */
} LineParse;

/* A parse at its start, writing its first mistake into 'error' (which is
 * emptied; it may be NULL, error_size 0). */
void lineparse_init(LineParse *lp, char *error, size_t error_size);

/* Notes the FIRST mistake, as "line N: " and the message, and returns
 * false, so a caller can write 'return lineparse_fail(lp, ...)'. Later
 * mistakes are not written (the first one is what to fix). */
bool lineparse_fail(LineParse *lp, SDL_PRINTF_FORMAT_STRING const char *fmt, ...) SDL_PRINTF_VARARG_FUNC(2);

/* Copies the next line of the text at '*at' into 'line' ('size' bytes,
 * '\0'-ended), without its '#' comment and its newline, moves '*at' past
 * it and counts it in lp->line. '*too_long' says whether characters were
 * dropped because the line did not fit. False at the end of the text
 * (nothing read). */
bool lineparse_next_line(LineParse *lp, const char **at, char *line, size_t size, bool *too_long);

/* The next word of '*rest' (spaces, tabs and '\r' between words), cut off
 * with a '\0', or NULL at the end. '*rest' moves on past it: a pointer to
 * a pointer, so this function can move the caller's pointer. */
char *lineparse_word(char **rest);

/* The next comma-separated item of '*rest', cut off in place, or NULL at the
 * end (also for an empty rest). After the last item '*rest' is NULL. */
char *lineparse_item(char **rest);

/* A whole number filling all of 'text', -100000 .. 100000. */
bool lineparse_whole(const char *text, int *out);

/* A decimal number filling all of 'text', -1e6 .. 1e6, not NaN. */
bool lineparse_decimal(const char *text, float *out);

/* The index of 'word' in the 'count' strings of 'keys', or -1. */
int lineparse_key(const char *word, const char *const *keys, int count);
