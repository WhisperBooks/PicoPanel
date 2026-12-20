/* portal.h - what a phone on the panel's own hotspot is given (delivery 68;
   notes/spike.md 13): an address (DHCP), one answer to every name (DNS) and
   the setup's page (HTTP, port 80). NOT product code.

   Every name is this board, so the address each phone or computer asks for
   by plain HTTP to see whether it is online brings a redirect here - and the
   device opens the page by itself. Only on the hotspot's interface: nothing
   here answers on the house's network.

   Nothing here touches the radio, the flash or the screen: setup.c asks what
   the page wants done (portal_take_...) and says what came of it
   (portal_say). Nor the SDK: run on the PC with lwIP and a browser.

   A network's name and its password are never printed. */

#ifndef PORTAL_H
#define PORTAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "lwip/netif.h"

#include "store.h"

/* The panel's address on its hotspot: the SDK's driver gives it
   (CYW43_DEFAULT_IP_AP_ADDRESS). */
#define PORTAL_ADDRESS "192.168.4.1"
/* How the name of every panel's hotspot begins; its tag follows. */
#define PORTAL_SSID_HEAD "PicoPanel-setup-"
/* Bytes of a panel's tag (four hex digits), its closing NUL included. */
#define PORTAL_TAG_LEN 5
/* Networks shown on the page at most, the strongest. */
#define PORTAL_NETS 16
/* Bytes of the panel's nick as the page sends it (%XX for a byte), its
   closing NUL included. */
#define PORTAL_NICK_LEN 100

/* A network seen by a scan. */
typedef struct {
    /* Its name. */
    char ssid[STORE_SSID_LEN];
    /* Its signal, in dBm. */
    int8_t rssi;
    /* It asks for a password. */
    bool locked;
} portal_net_t;

/* What a scan saw, the strongest first. */
typedef struct {
    /* The networks. */
    portal_net_t net[PORTAL_NETS];
    /* How many. */
    int n;
} portal_nets_t;

/* Where the setup is, for the page. */
typedef enum {
    /* Waiting for a network to be chosen. */
    PORTAL_WAITING = 0,
    /* Joining the one chosen. */
    PORTAL_JOINING,
    /* Joined: the hotspot ends in a moment. */
    PORTAL_JOINED,
    /* It did not join: why is said, and another may be tried. */
    PORTAL_FAILED,
    /* The factory reset asked for is being done; PORTAL_STOPPED: it was not -
       why is said (delivery 77). */
    PORTAL_RESETTING,
    /* As said. */
    PORTAL_STOPPED
} portal_state_t;

/* What the page asks for when "Join" is pressed. */
typedef struct {
    /* The network's name. */
    char ssid[STORE_SSID_LEN];
    /* Its password ("" : none). */
    char pass[STORE_PASS_LEN];
    /* Its name was typed, not picked. */
    bool typed;
    /* The phone's time zone as a POSIX rule ("" : not sent). */
    char zone[STORE_ZONE_LEN];
    /* The panel's nick, escaped as link_nick_set takes it ("" : leave it). */
    char nick[PORTAL_NICK_LEN];
} portal_join_t;

/* Starts the three servers on the hotspot's interface. tag: this panel's.
   nets: what the scans see - read whenever the page asks, so changed only
   between lwIP's callbacks. False when there was no memory. */
bool portal_start(struct netif *ap, const char *tag, const portal_nets_t *nets);

/* Stops them and gives their memory back. */
void portal_stop(void);

/* Called each time round the loop: connections that stand still are given
   up, and what lwIP had no room for is sent. */
void portal_poll(void);

/* Says where the setup is. text: why it failed, or the address the panel has
   on the house's network once joined; else "". */
void portal_say(portal_state_t state, const char *text);

/* The page asked for a network to be joined: true, once, with what it sent. */
bool portal_take_join(portal_join_t *out);

/* The page asked for a new scan and waits: true until portal_scanned. */
bool portal_wants_scan(void);

/* The scan asked for is done. */
void portal_scanned(void);

/* The page asked for a kept network to be forgotten: true, once, with its
   name (STORE_SSID_LEN bytes). */
bool portal_take_forget(char *ssid);

/* The page waits for something portal_take_join, _forget or _reset gives:
   whoever does something else is to let them be asked (delivery 82). */
bool portal_asked(void);

/* The page asked for the factory reset, and it could be done then: true,
   once (delivery 77). */
bool portal_take_reset(void);

/* The device on the hotspot is an Android one, by the address it asks to see
   whether it is online (delivery 78): its browser may not reach the page. */
bool portal_android(void);

/* The device has gone: the next one is looked at, and said in the log, anew. */
void portal_gone(void);

/* How many times a device has been given an address since the start. */
unsigned portal_phones(void);

/* The page has been told that the panel joined. */
bool portal_told(void);

/* The board's count since power-on in ms (setup.c's; the PC's test has its
   own). */
uint32_t portal_now_ms(void);

#endif
