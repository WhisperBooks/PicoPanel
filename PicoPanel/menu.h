/* menu.h - the panel's "Settings" (delivery 103; notes/spike.md 59; the owner
   2026-12-20 20:35: "The screen is getting too cramped. Add a long button to the
   bottom marked "Settings". Pressing this button opens a submenu with more
   buttons to call up further submenus/screens... Pairings... / Brightness - / +
   / Details / Back ... There will be more menu items here as well I imagine so
   we'll be altering it as we go"; 20:37: a Library item; 20:40: "There should,
   at a minimum, be a System submenu with About, Factory Reset and Send Log (TBD)
   buttons"; 20:41: "an Account button in the System menu (TBD)"; 20:45: "System
   should also have an Update button - this will do an OTA update from the
   website at some point"; 20:55: "The About page should also have a 7 tap hidden
   "Enable Developer Mode" function"). NOT product code.

   PAGES OF ROWS: "Settings" - "Library..." (library.c), "Paired Readers..."
   (pairui.c; "Pairings..." until delivery 107 - the owner 21:49: "I guess the
   Settings menu should read "Paired Readers""), the brightness (minus, its figure, plus, set where it stands),
   "Details" (the spike's own screen), "System..."; "System" - "About" (a page
   of facts), "Factory Reset" (a page that says what goes, with "Cancel" and
   "Reset"), and TO COME, shown and not to be touched: "Licenses" (20:58:
   "Licenses should also be in System - this will allow license complicance" -
   licenses/ shown, the next delivery), "Account", "Update", "Send Log". "Back"
   at each page's foot; five rows are shown, a page with more has "More" beside
   "Back". A NEW THING IS A LINE IN menu.c's `items` (and a value here when
   home.c is to do something for it).

   DEVELOPER MODE: "About" touched seven times anywhere between its title and
   "Back", each within 3 s of the last. From the third touch a line there says
   how many more it takes ("4 more: developer mode on"); on, "Developer mode is
   on" stands there (20:56: "only if it is"), and seven more turn it off. Off
   when the panel starts; NOTHING IS BEHIND IT YET (menu_developer is what will
   ask). Until delivery 106 the place was the first line alone and nothing
   showed the count: "About doesn't set dev mode" (the owner 21:29).

   The home screen (home.c) puts it on and takes it off, and is what turns the
   screen off and on; while it is on and lit, home_step calls menu_step.
   wifiui.c's pattern: `now`, `shown`, screen_paint. Core 0, the main loop. */

#ifndef MENU_H
#define MENU_H

#include <stdbool.h>

/* "About"'s lines, and a line's bytes. */
#define MENU_ABOUT 6
/* As said. */
#define MENU_LINE 40
/* Why the factory reset cannot be done: its bytes. */
#define MENU_WHY 96

/* What menu_step gives back. */
typedef enum {
    /* Nothing. */
    MENU_NOTHING = 0,
    /* "Back" on "Settings": it is left. */
    MENU_BACK,
    /* "Library...". */
    MENU_LIBRARY,
    /* "Paired Readers...". */
    MENU_PAIRINGS,
    /* The brightness a step down ... */
    MENU_DIMMER,
    /* ... or up. */
    MENU_BRIGHTER,
    /* "Details": the spike's own screen. */
    MENU_DETAILS,
    /* "Reset" under "Factory Reset": to be done (factory.h). */
    MENU_FACTORY
} menu_want_t;

/* What its pages show of the panel: main.c writes it (home_fill). */
typedef struct {
    /* How bright the screen is, 1 to 100. */
    int bright;
    /* "About"'s lines, "" for none. */
    char about[MENU_ABOUT][MENU_LINE];
    /* Why the factory reset cannot be done now; "" when it can. */
    char reset_why[MENU_WHY];
} menu_facts_t;

/* Where they are written: kept over menu_open. */
menu_facts_t *menu_facts(void);

/* Developer mode is on ("About", above). */
bool menu_developer(void);

/* Puts it on, at "Settings". Drawn whole by the next step. */
void menu_open(void);

/* Another had the screen, or it was dark: drawn whole by the next step, the
   page it was at. */
void menu_redraw(void);

/* Each time round the main loop while it is on and lit. down: the panel is
   touched (and the touch is not the one that lit the screen or opened this),
   at x, y of the picture. */
menu_want_t menu_step(bool down, int x, int y);

#endif
