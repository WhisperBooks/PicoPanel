/* pairui.h - pairing on the panel's own screen (delivery 100; notes/spike.md
   57): what port 8000's /readers, /pair/N and /code/NNNNNN do from a PC, and
   what nothing did - who is paired, and ending one. NOT product code.

   - THE READERS HEARD, a row each; one touched is asked to pair (link 2's 6):
     IT shows a code, typed here on digits and sent to it.
   - THE PAIRINGS, a row each; one touched, and "End it": its token is good no
     more (link_pair_end).
   A reader that cannot listen (an LG TV's) pairs itself (6a): its code is on
   the home screen, with "Refuse" (home.c).

   The home screen (home.c) puts it on and takes it off, and is what turns the
   screen off and on; while it is on and lit, home_step calls pairui_step.
   WHAT IS TYPED IS NOT LOGGED, and wiped when it is sent or left. wifiui.c's
   pattern: `now`, `shown`, screen_paint. Core 0, the main loop. */

#ifndef PAIRUI_H
#define PAIRUI_H

#include <stdbool.h>

/* Puts it on: the readers heard. Drawn whole by the next step. */
void pairui_open(void);

/* Another had the screen, or it was dark: drawn whole by the next step. */
void pairui_redraw(void);

/* Each time round the main loop while it is on and lit. down: the panel is
   touched (and the touch is not the one that lit the screen or opened this),
   at x, y of the picture. False when it was left ("Back"): closed already. */
bool pairui_step(bool down, int x, int y);

/* Takes it off: what was typed wiped. */
void pairui_close(void);

#endif
