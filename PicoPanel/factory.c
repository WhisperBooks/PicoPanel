/* factory.c - the factory reset (factory.h). NOT product code. */

#include <stdio.h>

#include "pico/stdlib.h"

#include "factory.h"
#include "card.h"
#include "catalog.h"
#include "count.h"
#include "link.h"
#include "screen.h"
#include "store.h"

/* The last word stays on the screen this long when the flash could not be
   written, in ms: the panel restarts after it all the same. */
#define SAID_MS 5000u

/* Why not (factory.h). */
const char *factory_refused(void) {
    if (!card_mounted())                 /* the id and pairings on it would come back with it */
        return "No card the panel can read: its name and pairings are on the card. Put it in first";
    if (card_stream_busy())
        return "The card is busy: a book is being sent, or the card filled. Try again after";
    return NULL;
}

/* Runs the least of the main loop for ms milliseconds. */
static void wait_for(uint32_t ms) {
    absolute_time_t until = make_timeout_time_ms(ms);
    while (!time_reached(until))
        factory_tick();
}

/* Does it (factory.h). THE CARD FIRST: it can be gone, or refuse - then
   nothing of the flash is touched, and a panel stopped half way is one that
   still joins its WiFi. */
const char *factory_reset(void) {
    bool was_down = link_is_down();
    link_set_down(true);                 /* the readers told; nothing of theirs is open after */
    link_poll();
    screen_set_graph(NULL, NULL, 0, NULL, NULL);
    /* TEN SECONDS WITH "CANCEL" (count.h, delivery 105; five and "To stop it: pull
       the plug" before - the owner 2026-12-19 00:23, and 2026-12-20 21:10) */
    const char *why = NULL;
    if (!count_run("Factory Reset", "The WiFi networks, the panel's name and its pairings go. The books stay.",
                   COUNT_SECONDS, factory_tick))
        why = "Cancelled at the panel";
    else if (card_watch() || !card_mounted())   /* another may be there now, or none */
        why = "The card was taken out";
    else if (!link_erase_settings())
        why = "The card could not be written";
    if (why) {
        printf("factory reset: STOPPED - %s; nothing was erased\n", why);
        link_set_down(was_down);
        return why;
    }
    printf("factory reset: the id, nick and pairings are off the card\n");
    if (!catalog_erase())                /* a list of what is there, made again by any start */
        printf("factory reset: the catalogue could not be deleted - it is brought up to date at the start\n");
    store_clear();
    screen_show(SCREEN_OFF, NULL, 0);    /* dark: the flash is written (store.h) */
    if (store_save(true)) {
        printf("factory reset: the networks and the time zone are out of the flash - restarting\n");
    } else {
        static const char lines[][SCREEN_LINE_LEN] = {"", "The WiFi networks could", "NOT be erased.", "",
                                                      "Try it again."};
        printf("factory reset: THE FLASH COULD NOT BE WRITTEN - the networks may be there still; restarting\n");
        screen_show(SCREEN_STILL, lines, (int)(sizeof lines / sizeof lines[0]));
        wait_for(SAID_MS);
    }
    factory_restart();
}
