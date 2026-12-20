/* pairui.h - pairing on the panel's own screen (delivery 100; notes/spike.md
   57): what port 8000's /readers, /pair/N and /code/NNNNNN do from a PC, and
   what nothing did - who is paired, and ending one. NOT product code.

   ONE LIST, "Paired Readers" - its row in "Settings" has the same words -
   (delivery 107; two lists before, with a button to change
   between them - the owner 2026-12-20 21:46: "the first screen says no reader is
   heard (untrue) ... These screens can be combined as the pair screen just waits
   for a pairing request anyway so everything is cleaner"):
   - THE READERS HEARD THAT ARE NOT PAIRED come first, "Pair" at each row's end;
     one touched is asked to pair (link 2's 6): IT shows a code, typed here on
     digits and sent to it. A reader is heard while its link panel is open.
   - THE PAIRINGS after them, each with when it was last used; one touched, and
     "End it": its token is good no more (link_pair_end).
   With three rows or fewer, the line under them says how a reader comes to be
   listed. A reader that cannot listen (an LG TV's) pairs itself (6a): its code is on
   the home screen, with "Refuse" (home.c).

   The home screen (home.c) puts it on and takes it off, and is what turns the
   screen off and on; while it is on and lit, home_step calls pairui_step.
   WHAT IS TYPED IS NOT LOGGED, and wiped when it is sent or left. wifiui.c's
   pattern: `now`, `shown`, screen_paint. Core 0, the main loop. */

#ifndef PAIRUI_H
#define PAIRUI_H

#include <stdbool.h>

/* Puts it on: the list. Drawn whole by the next step. */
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
