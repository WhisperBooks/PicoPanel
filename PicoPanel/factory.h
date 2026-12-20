/* factory.h - the factory reset (delivery 77; notes/spike.md 13, 40). NOT
   product code.

   GONE: the WiFi networks and the time zone (the board's flash, store.h);
   the panel's id, name, nick and pairings, and the catalogue of its books
   (the card). KEPT: the books and all else on the card; the firmware, with
   the network built in by wifi.cmake.

   Asked for on port 8000 (/factory-reset, a code on the panel's screen,
   /factory-reset/NNNN) and on the setup's page, for a panel on no network.
   The panel then starts as a new one: the WiFi's setup first. */

#ifndef FACTORY_H
#define FACTORY_H

#include <stdbool.h>

/* Why it cannot be done now, for whoever asks; NULL: it can. Asks neither
   the card nor the radio: may be called inside lwIP's callbacks. */
const char *factory_refused(void);

/* Does it: the readers told goodbye, TEN SECONDS COUNTED DOWN ON THE SCREEN WITH
   "CANCEL" (count.h, delivery 105; five and no way to stop it before) - nothing
   is erased until they are over, and "Cancel" is a way it stops -, the card's part,
   the screen dark, the flash's part, the restart. Core 0's main loop or the
   setup; never inside lwIP.
   COMES BACK ONLY WHEN IT STOPPED, the networks then as they were: why is
   returned, for the screen and the page. The card may have been taken out or
   changed: the caller looks at it as after card_watch. */
const char *factory_reset(void);

/* main.c's: a moment of the main loop's least - the watchdog fed, lwIP and
   the radio run. Called again and again while the seconds are counted. */
void factory_tick(void);

/* main.c's: restarts the board, the reason kept for its next start. */
void __attribute__((noreturn)) factory_restart(void);

#endif
