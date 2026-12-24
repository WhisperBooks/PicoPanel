/* factory.c - the factory reset (factory.h). NOT product code. */

#include <stdio.h>

#include "pico/stdlib.h"

#include "factory.h"
#include "card.h"
#include "count.h"
#include "link.h"
#include "screen.h"
#include "store.h"

/* The last word stays on the screen this long when the flash could not be
   written, in ms: the panel restarts after it all the same. */
#define SAID_MS 5000u

/* Why not (factory.h). */
const char *factory_refused(void) {
    if (card_stream_busy())              /* core 1 reads it: it must stand still for the flash */
        return "The card is busy: a book is being sent, or the card filled. Try again after";
    return NULL;
}

/* Does it (factory.h). ALL OF IT IS IN FLASH since delivery 117, no card is
   needed and none is touched. The id and pairings first: a panel stopped half way
   still joins its WiFi and is a new one to every reader. */
const char *factory_reset(void) {
    bool was_down = link_is_down();
    link_set_down(true);                 /* the readers told; nothing of theirs is open after */
    link_poll();
    screen_set_graph(NULL, NULL, 0, NULL, NULL);
    /* TEN SECONDS WITH "CANCEL" (count.h, delivery 105; five and "To stop it: pull
       the plug" before - the owner 2026-12-19 00:23, and 2026-12-20 21:10) */
    if (!count_run("Factory Reset", "The WiFi networks, the panel's name and its pairings go. The books stay.",
                   COUNT_SECONDS, factory_tick)) {
        const char *why = "Cancelled at the panel";
        printf("factory reset: STOPPED - %s; nothing was erased\n", why);
        link_set_down(was_down);
        return why;
    }
    store_clear();
    screen_show(SCREEN_OFF, NULL, 0);    /* dark: the flash is written (store.h) */
    bool forgot = link_erase_settings();
    printf(forgot ? "factory reset: the id, nick and pairings are out of the flash\n"
                  : "factory reset: THE ID AND PAIRINGS COULD NOT ALL BE ERASED\n");
    bool emptied = store_save(true);
    printf(emptied ? "factory reset: the networks and the time zone are out of the flash - restarting\n"
                   : "factory reset: THE FLASH COULD NOT BE WRITTEN - the networks may be there still; restarting\n");
    if (!forgot || !emptied)
        count_say("Factory Reset", "Not all done",   /* the count's page (108; the timings' lines before) */
                  "Not everything could be erased. Try it again.", SAID_MS, factory_tick);
    factory_restart();
}
