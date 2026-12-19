/* keys.h - a keyboard on the screen, as a phone has it (delivery 81; the owner
   2026-12-19 17:10: "Make the keyboard mode like an android / ios one -
   familiar"; notes/spike.md 43). NOT product code.

   Five rows in the screen's lower part: the digits, always there (Android's does
   so for a password); the letters; shift and delete at the third row's ends; ?123
   for the signs, a comma, the bar, a stop, and the key that ends it, whose word
   the caller gives. All 95 plain characters, which is all a WiFi password may
   have (notes/wifi-network.md 2), on two layers.
   - The key under the finger comes up above it, large; it counts WHEN LET GO, so
     a finger may slide to the one next to it.
   - Shift for one letter; twice, quickly, for capitals until it is touched again.
   - Delete at once, and again and again while held.

   IT KEEPS AND PRINTS NOTHING OF WHAT IS TYPED: passwords are. Nor does it draw
   by itself: the caller's picture has it painted. Core 0, but for keys_paint. */

#ifndef KEYS_H
#define KEYS_H

#include <stdbool.h>
#include <stdint.h>

#include "screen.h"

/* What keys_touch gives back beside characters: delete ... */
#define KEYS_BACK 8
/* ... and the key that ends it. */
#define KEYS_DONE 13

/* How the keyboard looks: kept by the caller in what its picture shows. */
typedef struct {
    /* 0 the letters, 1 the signs. */
    uint8_t layer;
    /* 0 small letters, 1 the next one a capital, 2 capitals. */
    uint8_t shift;
    /* The key under the finger (its number, from 1; 0: none). */
    uint8_t key;
} keys_look_t;

/* Begins: the letters, no shift. done: the word on the ending key, five letters
   at most, kept by the caller. two_fingers: the panel says where ONE finger is
   when there are two (the Presto's): a place that jumps is the next key's. */
void keys_start(const char *done, bool two_fingers);

/* The keyboard's first row of pixels. */
int keys_top(void);

/* Told of the touch each time round: whether there is one and where
   (touch_at), and the ms since power-on. Gives back a character, KEYS_BACK,
   KEYS_DONE, or 0. */
int keys_touch(bool down, int x, int y, uint32_t ms);

/* How it looks now. */
keys_look_t keys_look(void);

/* Draws it. */
void keys_paint(const screen_canvas_t *to, const keys_look_t *look);

/* The rows of pixels that differ between two looks, *y0 to *y1 - 1; false:
   none. */
bool keys_differ(const keys_look_t *a, const keys_look_t *b, int *y0, int *y1);

/* The middle of a character's key, small letter or capital; false when it is not
   on the layer shown. For the touch test. */
bool keys_middle(char c, int *x, int *y);

#endif
