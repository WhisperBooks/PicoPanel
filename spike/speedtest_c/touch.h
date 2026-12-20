/* touch.h - where a finger or a pen is on the screen (delivery 80;
   notes/spike.md 42). NOT product code.

   Two panels behind the same calls, one per build:
   - the Presto's: glass, a chip of FocalTech's kind on I2C that says where the
     finger is in the panel's own pixels - nothing to calibrate;
   - the ResTouch 3.5's: two foils pressed together, read by an XPT2046 on the
     SPI that the LCD and the card are on. Its numbers are no pixels: where the
     panel's corners lie among them is learned once (touchtest.c) and kept in
     the board's flash.

   NOTHING IS READ UNTIL touch_start, and then only when touch_poll is called.
   Core 0, the main loop - never inside lwIP. */

#ifndef TOUCH_H
#define TOUCH_H

#include <stdbool.h>

/* Places touched to calibrate, at least. */
#define TOUCH_AIMS 4

/* Looks for the touch chip and says what it found, once. False: none answers
   (asked again by the next call). */
bool touch_start(void);

/* Reads the panel when the last time is TOUCH_EVERY_MS ago (touch.c): call it
   often. */
void touch_poll(void);

/* Reads the panel less often (true), or as often as ever (delivery 98): for
   the time when nothing is waited for but a touch that lights a dark screen,
   while a book is sent. The Presto's chip is asked over I2C at each reading, a
   quarter of a millisecond of the main loop's; the ResTouch's has a line that
   says "touched" and costs nothing untouched - read as often as ever.
   touch_start puts it back. */
void touch_slow(bool slow);

/* Something touches the panel now; where, or where last, in the picture's
   pixels (screen_grab_size) into x and y. Without a calibration where one is
   wanted: false always. */
bool touch_at(int *x, int *y);

/* The panel wants a calibration and has none. */
bool touch_blind(void);

/* The panel can be calibrated: its numbers are no pixels. */
bool touch_learns(void);

/* As touch_at, in the panel's own numbers - to calibrate by. */
bool touch_raw(int *x, int *y);

/* One of the panel's own numbers (touch_raw's) as the picture's pixels, by the
   calibration. False without one where one is wanted. */
bool touch_map(int from_x, int from_y, int *x, int *y);

/* The last good readings as they came, the oldest first, each "x,y z1/z2" in
   the panel's numbers with the two pressures (the Presto's: 0/0) - what the
   panel said as it was let go, for the log (cap bytes; 150 hold them). */
void touch_trail(char *out, int cap);

/* Learns from n places (TOUCH_AIMS or more): raw as touched, want as shown, in
   pixels; into memory only (store_save keeps it). False, the calibration as it
   was, when they do not fit one another; worst gets how far the worst of them
   is off, in pixels. */
bool touch_learn(const int raw[][2], const int want[][2], int n, int *worst);

/* What the readings were like since touch_start, for the log (cap bytes). */
void touch_words(char *out, int cap);

#endif
