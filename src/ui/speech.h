/* =============================================================================
 * ui/speech.h: a line of words over something, for a moment
 *
 * What a character says ("LOCKED. I NEED A KEY"), or the name of the thing
 * under the mouse ("CHEST"). Two parts:
 *
 *   label_draw   words on a dark plate, centred over a point of the SCREEN,
 *                kept inside the screen's edges. For a name under the mouse.
 *   Speech       one line that stays up for a number of seconds and fades
 *                at the end: speech_say sets it, speech_update counts it
 *                down each tick, speech_draw shows it over a point.
 *
 * The words are COPIED into the Speech (a fixed array of characters), so
 * the caller's string need not outlive the call. Use the vector font's
 * characters (render/font.h): A-Z 0-9 - + . : ! < > / % and space.
 *
 * Points are in screen units: for something in the world, pass
 * camera_to_screen of its place and draw after camera_end.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "render/renderer.h"

enum { SPEECH_TEXT_MAX = 80 };

typedef struct Speech {
    char  text[SPEECH_TEXT_MAX];   /* the line, always ending in '\0' */
    float time_left;               /* seconds it still shows; 0 = nothing said */
} Speech;

/* Says 'text' for 'seconds' (replacing anything still showing). A line too
 * long for the array is cut short. */
void speech_say(Speech *s, const char *text, float seconds);

/* Counts the line down; call once a tick. */
void speech_update(Speech *s, float dt);

/* True while a line is showing. */
bool speech_active(const Speech *s);

/* Draws the line with its bottom 'size' above screen point 'over' (a
 * character's head). Nothing is drawn when nothing is being said. */
void speech_draw(const Speech *s, Renderer *r, Vec2 over, float size, Color color);

/* Draws 'text' on a dark plate, centred on 'at.x' with its top at 'at.y',
 * moved as needed to stay on the screen. */
void label_draw(Renderer *r, const char *text, Vec2 at, float size, Color color);
