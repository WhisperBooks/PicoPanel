/* home.h - the panel's home screen (delivery 98; notes/spike.md 55): what the
   panel is and does, in plain words - its name, the time, its books, its WiFi,
   its readers, what is playing on which reader and what was played last -, and one long button,
   "Settings" (menu.c, since delivery 103): pairing (pairui.c, 100), the
   brightness and the spike's own screen ("Details" - the timings' lines and
   the speed graph, main.c's show_status) are in there. NOT product code.

   IT IS ALSO WHAT TURNS THE SCREEN OFF AND ON (the owner 2026-12-20 16:09 and
   16:30: "when listening it's fine to turn off the screen ... The screen can
   blank when CPU needed. When reader stops requesting bring it back for now -
   although we'll also time-out to no screen as well. The only thing that really
   needs watching is touch (which will put screen back on)"):
   - DARK WHILE A READER IS SENT ANYTHING - a book, a page of one, a sound; a
     player that stands paused too. The Presto's panel is then not fed at all
     (SCREEN_OFF: no PIO, no DMA beside the WiFi's), the ResTouch's keeps its
     picture unlit and nothing goes over the SPI its card is on;
   - BACK when no reader has been sent anything for HOME_LINGER_MS;
   - DARK AGAIN when nothing was touched and nothing sent for as long as "Screen
     Blank" in "Settings" says (home_blank; 2 minutes until it is set - for
     every panel until delivery 112);
   - A TOUCH LIGHTS IT, always, and does nothing else: for that long, or while
     a reader is sent something for HOME_SERVED_MS. On the home screen a touch
     from before the reader came does not count - dark at once, since 99. WITH
     A PAGE OPEN ("Settings" and all under it) IT DOES, since 112: who touched
     it is at the panel still (the owner 2026-12-21 10:20, "I could swear it
     turned off just after I interacted with it by touch ... touch should
     reset timeout" - /log 10:01:29 "paired with ...", 10:01:33 "dark - a
     reader is sent something": the reader he had just paired began to look
     through the library, four seconds after his last digit);
   - NEVER DARK when "Screen Blank" is at "Never": not by the time, not for a
     reader either;
   - LIT, whatever else, while a code is to be read off it, and through a
     timing of port 8000's (whose screen mode is what it measures).
   Dark, the panel is read for a touch and nothing more: no picture is drawn,
   the radio is not asked for its signal.

   The pattern is wifiui.c's: what is to be shown (`now`), a copy core 1 draws
   from (`shown`), changed only while screen_ready(). Core 0, the main loop. */

#ifndef HOME_H
#define HOME_H

#include <stdbool.h>
#include <stdint.h>

#include "link.h"
#include "screen.h"

/* How long a touch lights it while a reader is sent something, in ms. */
#define HOME_SERVED_MS 20000u
/* No reader sent anything for this long: lit again, in ms - a reader that
   turns pages asks block after block, and a player that seeks leaves one
   connection for the next. */
#define HOME_LINGER_MS 3000u

/* What the home screen says. Filled by the main loop (home_facts), every byte
   of it: it is compared whole. */
typedef struct {
    /* The link's part: the name, the books, the readers, who is sent what. */
    link_home_t link;
    /* The time, "16:17"; "" when it is not known. */
    char clock[8];
    /* The panel's address on the WiFi. */
    char wifi[20];
    /* How strong the WiFi is, 1 to 4 bars; 0: not known. */
    int bars;
    /* What the panel does beside sending ("listing books... 120"); "": nothing. */
    char doing[SCREEN_LINE_LEN];
    /* A code to be read off the screen ("" : none) - a reader's pairing, or
       one of port 8000's. FOR THE SCREEN ONLY: never printed. */
    char code[8];
    /* What it is for ("Type this on SHIELD"). */
    char code_what[40];
    /* It is a reader's (6a): "Refuse" under it takes it away. */
    bool code_refuse;
    /* How bright the screen is, 1 to 100. */
    int bright;
    /* The touch panel wants a calibration and has none: nothing can be touched
       but to light the screen. */
    bool blind;
} home_facts_t;

/* What home_step wants of the main loop. */
typedef enum {
    /* Nothing. */
    HOME_NOTHING = 0,
    /* The brightness a step down ... */
    HOME_DIMMER,
    /* ... or up. */
    HOME_BRIGHTER,
    /* The spike's own screen is to be drawn now (show_status): "Details" was
       touched, or the screen is lit again with it on. */
    HOME_DETAILS,
    /* "Refuse" was touched: the reader's code is to go (link_pair_refuse). */
    HOME_REFUSE,
    /* "Reset" under "Factory Reset" was touched (menu.c, delivery 103): the
       factory reset is to be done (factory.h). */
    HOME_FACTORY,
    /* "Format" under "Format Card" was touched (delivery 122): the card is to
       be erased and made FAT32. */
    HOME_FORMAT,
    /* "Screen Blank" a step sooner ... */
    HOME_SOONER,
    /* ... or later (delivery 112): the main loop keeps it (store.h) and says
       it back (home_blank). */
    HOME_LATER
} home_want_t;

/* Starts it: the touch chip looked for, the home screen lit. Once, when the
   screen runs and the WiFi is joined. */
void home_start(void);

/* Where the main loop writes what is to be said: emptied (memset), then filled. */
home_facts_t *home_facts(void);

/* Each time round the main loop, unless another has the screen (the touch
   test): the panel read, the screen turned off and on, the picture kept up.
   served: a reader is sent something now (link_serving), or plays
   (link_playing). hold: lit whatever else - a code is on it, or a timing runs. */
home_want_t home_step(bool served, bool hold);

/* The screen is dark, by this. */
bool home_dark(void);

/* It is dark by the time alone: no reader is sent anything, none was in the
   last HOME_LINGER_MS - so it is not about to be lit again. When the brightness
   is written to flash (delivery 99). */
bool home_resting(void);

/* The home screen is what is lit, or would be: its facts are wanted. */
bool home_front(void);

/* The spike's own screen is on and lit: show_status and post_status draw. */
bool home_details(void);

/* The spike's own screen, lit: a timing begins. */
void home_to_details(void);

/* Another had the screen (a splash, the touch test, the flash written with it
   dark): the picture is drawn again - or the screen made dark again. */
void home_redraw(void);

/* Something is to be seen: lit as after HOME_LINGER_MS, for as long as
   untouched - not while a reader is sent something. touched: as a touch does,
   then too. */
void home_wake(bool touched);

/* How long the screen stays lit untouched, in minutes; 0: it is never made
   dark. 2 until this says otherwise. The main loop's, with the facts. */
void home_blank(int minutes);

/* A CARD PUT IN COMES BEFORE ANYTHING ELSE ON THE SCREEN (delivery 124; the owner
   2027-01-02 10:36: it "should have immediately switched to the "bad card" format
   page regardless of the currently displaying page"; 10:41: "inserting a card is
   a high-priority event that should be handled accordingly"). Both light a dark
   screen, and for a while though a reader is sent something. A CODE TO BE READ
   OFF THE SCREEN is the one thing they wait for: somebody is typing it.

   A CARD THAT NOTHING HERE READS (since delivery 123): card, its number
   (card_offer), 0 for none; called each time round, its facts filled before the
   first time. Each number has the page "Format Card" put on by itself ONCE, over
   whatever page is on. "Cancel", or the card taken out, leads back to that page;
   it is not asked again until the card is put in again. Left alone until the
   screen goes dark it was not answered: it is there at the next light. "Format"
   leads to the home screen. */
void home_offer(unsigned card);

/* ANY OTHER CARD WAS PUT IN (not what was in at the start): whatever page is on
   goes, the home screen is there at once - and the card's books (library.c) as
   soon as there is one, unless the panel was touched before; "Back" there leads
   to the home screen. A card with no books stays at the home screen. The facts
   are the new card's when this is called. */
void home_card_in(void);

/* NEW FIRMWARE HAS PROVED ITSELF (delivery 112; the owner 2026-12-21 10:20:
   "After an update make the message more detailed "updated" is a little
   minimal - we could make it something like ... updated system to PicoPanel v
   x.x.x / [What is new - scrollable if needed]"): the page of text with the
   version and whatsnew.h's words is put on, over whatever was. "Back" leaves
   it for the home screen; "System", "What's New" has it again. */
void home_updated(void);

#endif
