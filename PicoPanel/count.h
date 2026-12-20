/* count.h - seconds counted down on the screen, with "Cancel", before what
   cannot be undone (delivery 105; the owner 2026-12-20 21:10: "For factory
   reset and update there should be a 10 second countdown with a Cancel
   button"). NOT product code.

   The factory reset (factory.c) and the new firmware's writing (main.c's
   do_update) wait in it, however they were asked for - "Settings", port 8000,
   the setup's page. It replaces the reset's own five seconds ("To stop it:
   pull the plug", delivery 77) and the update's two. */

#ifndef COUNT_H
#define COUNT_H

#include <stdbool.h>
#include <stdint.h>

/* The seconds both count. */
#define COUNT_SECONDS 10

/* Shows title, the seconds left - `seconds` of them at first - and words (what
   happens when they are over), with "Cancel" where the panel can be touched; a
   panel with no touch, or none calibrated, says that it cannot be stopped
   there. tick is called again and again meanwhile: the main loop's least.

   TRUE: the seconds are over. FALSE: "CANCEL" - touched and let go there, or
   under the finger when the seconds ran out; a touch that was on the panel
   when it began does nothing until it has left. It comes back with no finger
   on the panel (3 s are waited for that at most).

   Its picture stays on the screen: the caller draws what is next. Core 0; it
   draws by screen_paint, which lights a dark screen. */
bool count_run(const char *title, const char *words, int seconds, void (*tick)(void));

/* THE SAME PAGE WITH A WORD IN PLACE OF THE SECONDS, AND NOTHING TO TOUCH, for
   ms milliseconds (delivery 108): what is said when the seconds are over and it
   is being done - "Updating" before the screen goes dark. The update had its
   old lines there, in the timings' letters (the owner 2026-12-20 21:59: "The
   OTA update still shows the old text message after the countdown"). */
void count_say(const char *title, const char *word, const char *words, uint32_t ms, void (*tick)(void));

#endif
