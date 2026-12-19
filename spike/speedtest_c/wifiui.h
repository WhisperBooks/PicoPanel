/* wifiui.h - the WiFi set on the panel itself, with no phone (delivery 82; the
   owner 2026-12-19 16:41: "There should also be a manual fallback method";
   notes/spike.md 44, its limits: notes/wifi-network.md). NOT product code.

   The networks seen, to be touched; the password, on the keyboard (keys.h); a
   hidden network's name typed. What comes of it is the same as of the phone's
   page (portal_join_t) and is joined by the same code (setup.c). A network that
   is kept already is joined with the password it has.

   Nothing typed is printed, and all of it is wiped at the end. */

#ifndef WIFIUI_H
#define WIFIUI_H

#include "portal.h"

/* What wifiui_step wants of the setup. */
typedef enum {
    /* Nothing: call it again. */
    WIFIUI_GOING = 0,
    /* A new look around, then wifiui_nets. It may take some seconds: the screen
       says so already. */
    WIFIUI_SCAN,
    /* A network to be joined; not joined: wifiui_failed. */
    WIFIUI_JOIN,
    /* Back to the phone's code: touched, or nothing was for three minutes. */
    WIFIUI_CLOSED
} wifiui_t;

/* Shows the list. The panel is calibrated (touch_blind is false). */
void wifiui_open(const portal_nets_t *nets);

/* The networks seen anew. */
void wifiui_nets(const portal_nets_t *nets);

/* Each time round the loop. WIFIUI_JOIN: what to join in *out. */
wifiui_t wifiui_step(portal_join_t *out);

/* It was not joined: the password again, with why. */
void wifiui_failed(const char *why);

/* Ends: waits for the picture being drawn, and wipes what was typed. */
void wifiui_close(void);

#endif
