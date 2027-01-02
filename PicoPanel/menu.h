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

   PAGES OF ROWS, AS THEY ARE SINCE DELIVERY 112 (the owner 2026-12-21 10:20:
   "Add a Screen Blank menu item like the brightness one"; "Details now needs
   moving"; "Settings is a little on the long side so add a "Device" submenu.
   That can then contain Details, Account, Update and Factory Reset"; "Licenses
   - add them to the button - a submenu if needed"):
   - "SETTINGS": "Library..." (library.c), "Paired Readers..." (pairui.c;
     "Pairings..." until 107), "Brightness" and "Screen Blank" - each minus, what
     it is at, plus, set where it stands: how bright, and how long the screen
     stays lit untouched (1, 2, 5, 10, 30 min, "Never") -, "System...".
   - "SYSTEM": "About" (a page of facts), "What's New" (the page an update
     shows, again - home.c, textui.c), "Licenses..." (2026-12-20 20:58:
     "Licenses should also be in System - this will allow license complicance"),
     "Device...", and "Send Log", to come: shown and not to be touched.
   - "DEVICE": "Details" (the spike's own screen), "Format Card" (delivery 122:
     what is on it, that all of it goes, "Cancel" and "Format"), "Factory Reset"
     (a page that says what goes, with "Cancel" and "Reset"), and to come:
     "Account", "Update".
   - "LICENSES": whose there are, from licenses/index.txt (licenses.h) - these
     rows are not `items`'; one touched, home.c shows its text (textui.c).
   Until 112 "Details" was in "Settings" and all of "Device" in "System", six
   rows there. "DEVICE" IS UNDER "SYSTEM", NOT BESIDE IT: "Settings" would have
   six rows with it, and no page of `items` has more than the five shown now.
   "Back" at each page's foot; a page with more than five rows - "Licenses" -
   has "More" beside it. A NEW THING IS A LINE IN menu.c's `items` (and a value
   here when home.c is to do something for it).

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
/* What is in the slot: its bytes. */
#define MENU_CARD 72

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
    MENU_FACTORY,
    /* "Format" under "Format Card" (delivery 122): the card erased, made FAT32. */
    MENU_FORMAT,
    /* The screen dark a step sooner when untouched ... */
    MENU_SOONER,
    /* ... or later (delivery 112, "Screen Blank"). */
    MENU_LATER,
    /* "What's New": the page an update shows, again. */
    MENU_NEWS,
    /* A license was touched in "Licenses": its text is wanted (menu_license). */
    MENU_LICENSE
} menu_want_t;

/* What its pages show of the panel: main.c writes it (home_fill). */
typedef struct {
    /* How bright the screen is, 1 to 100. */
    int bright;
    /* How long the screen stays lit untouched, in minutes; 0: for ever. */
    int blank;
    /* That is the shortest there is to choose, or the longest. */
    bool blank_least, blank_most;
    /* "About"'s lines, "" for none. */
    char about[MENU_ABOUT][MENU_LINE];
    /* Why the factory reset cannot be done now; "" when it can. */
    char reset_why[MENU_WHY];
    /* What is in the slot, for "Format Card": "FAT32, 145 books". */
    char card[MENU_CARD];
    /* Why it cannot be formatted now; "" when it can. */
    char format_why[MENU_WHY];
} menu_facts_t;

/* Where they are written: kept over menu_open. */
menu_facts_t *menu_facts(void);

/* Developer mode is on ("About", above). */
bool menu_developer(void);

/* Which license was touched, when menu_step answered MENU_LICENSE: its place
   in licenses.h's list. */
int menu_license(void);

/* Puts it on, at "Settings". Drawn whole by the next step. */
void menu_open(void);

/* Puts "Format Card" on BY ITSELF (delivery 123): a card nothing here reads was
   put in. The same page with words for who did not ask for it; "Cancel" gives
   MENU_BACK, and there is no "Device" behind it. Since delivery 124 it may come
   over a page of "Settings" itself: what that was is kept. */
void menu_open_format(void);

/* Takes it off again: the page it came over is as it was, drawn whole by the next
   step - when "Settings" was on at all (the home screen knows). */
void menu_close_format(void);

/* Another had the screen, or it was dark: drawn whole by the next step, the
   page it was at. */
void menu_redraw(void);

/* Each time round the main loop while it is on and lit. down: the panel is
   touched (and the touch is not the one that lit the screen or opened this),
   at x, y of the picture. */
menu_want_t menu_step(bool down, int x, int y);

#endif
