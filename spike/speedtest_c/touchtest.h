/* touchtest.h - the touch panel tried out (delivery 80; notes/spike.md 42):
   port 8000's /touch. NOT product code.

   The ResTouch's is calibrated first, when it has none or /touch/aim asks for
   it: four crosses to touch, and a fifth to prove it. Then, on both, THE
   KEYBOARD (keys.h) and some lines to type on it: how many characters were right
   at once, and how far from their keys' middles the presses were - in the log,
   for the keyboard's design. The lines are given and no secret; nothing else is
   to be typed here: wrong keys are logged.

   The screen is the test's while it goes on (main.c's status waits). It ends at
   touchtest_stop, and by itself when nothing was touched for two minutes. */

#ifndef TOUCHTEST_H
#define TOUCHTEST_H

#include <stdbool.h>

/* Starts it, or starts it again. aim: calibrate first whatever is kept. NULL
   when it goes; else why not. */
const char *touchtest_start(bool aim);

/* The main loop's, each time round: the panel read, the screen kept up. */
void touchtest_step(void);

/* It goes on. */
bool touchtest_on(void);

/* Ends it. The screen is the caller's again. */
void touchtest_stop(void);

#endif
