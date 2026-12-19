/* setup.h - the WiFi joined, and set from a phone (delivery 68;
   notes/spike.md 13). NOT product code.

   THE NETWORKS KNOWN are kept in the board's flash (store.h), several: those
   a scan sees are tried the strongest first, then those whose names were
   typed (they may be hidden), and last the one built in by wifi.cmake -
   kept for now, so that a fault in here locks nobody out.

   NONE OF THEM JOINED, or setup asked for (/setup): the panel makes a
   hotspot of its own, its password new each time, and shows a QR code that
   joins it. Once a phone has an address from it, a second code: the page,
   for a phone that does not open it by itself. The page (portal.h) takes the
   house's network and its password; they are kept when they have worked.
   While no phone is there the known networks are still looked for - a router
   that was only restarting is joined without anyone's doing.

   WITH NO PHONE (delivery 82): the screen touched while the codes are on it, the
   network is chosen and its password typed there (wifiui.h).

   THE FACTORY RESET is on the page too (factory.h): a panel on no network has
   no other place to ask it.

   A network's name and its password are never printed. */

#ifndef SETUP_H
#define SETUP_H

#include <stdbool.h>

/* Joins a network, however long it takes. again: the link was lost while
   running (the known ones are then given longer before the hotspot comes).
   ask: the setup first, whatever is known (/setup). Returns once the panel
   has an address. */
void setup_join(bool again, bool ask);

/* The hotspot's password or code is on the screen: no picture of it is given
   meanwhile (/grab). */
bool setup_shown(void);

/* The nick the page was given, escaped as link_nick_set takes it, and
   forgotten by this call; "" when none. */
const char *setup_take_nick(void);

/* main.c's: called often while a join or the setup goes on - the watchdog
   fed. */
void setup_tick(void);

/* main.c's: a line of text printed and shown under the splash. */
void setup_status(const char *text);

/* main.c's: the factory reset asked for on the page (delivery 77). Comes back
   only when it stopped: why. */
const char *setup_factory_reset(void);

/* main.c's: the zone kept (store_zone) taken up by the clock. */
void setup_zone_changed(void);

#endif
