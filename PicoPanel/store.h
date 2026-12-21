/* store.h - what the BOARD keeps, in its own flash (delivery 68;
   notes/spike.md 13): the WiFi networks it knows, with their passwords, and
   the time zone. Not on the card (the owner 2026-12-19 00:23): there with no
   card in, not lost by a format, and the house's password not on a card
   anyone can take out. NOT product code.

   WHERE: two sectors of 4 KB near the flash's end, written in turn, so a
   save cut short leaves the one before. Not the very last sector: a .uf2
   for an RP2350 writes a block there (the chip's erratum E10), and only
   there and at the start - so new firmware leaves these two alone.

   The passwords are kept as they are (to be sealed with the OTP key one
   day, spike.md 11). NEVER PRINTED, nor the networks' names. */

#ifndef STORE_H
#define STORE_H

#include <stdbool.h>
#include <stdint.h>

/* Networks kept at most. */
#define STORE_NETS 8
/* Bytes of a network's name, its closing NUL included. */
#define STORE_SSID_LEN 33
/* Bytes of a password, its closing NUL included. */
#define STORE_PASS_LEN 64
/* Bytes of the time zone's rule, its closing NUL included. */
#define STORE_ZONE_LEN 56

/* A network kept. */
typedef struct {
    /* Its name ("" : an empty place). */
    char ssid[STORE_SSID_LEN];
    /* Its password ("" : an open network). */
    char pass[STORE_PASS_LEN];
    /* 1: its name was typed, not picked from those seen - it may be a
       hidden one, and is tried even when a scan does not show it. */
    char typed;
} store_net_t;

/* Reads what is kept into memory. Nothing kept, or damaged: no networks, no
   zone. Called once at the start. */
void store_load(void);

/* How many networks are kept. */
int store_count(void);

/* Network i (0 to store_count() - 1), the one added last first. */
const store_net_t *store_net(int i);

/* Adds a network at the front, in memory; one of the same name is replaced.
   When there is no room, the one added longest ago goes. */
void store_add(const char *ssid, const char *pass, bool typed);

/* Takes a network out, in memory. False when there is none of that name. */
bool store_forget(const char *ssid);

/* Something was kept once and no network is now: the board after a factory
   reset (delivery 77), or with its last network forgotten - the setup comes
   first. Never true of a board nothing but a calibration, the brightness or
   the screen's time was ever kept in. */
bool store_emptied(void);

/* Takes every network and the zone out, in memory (the factory reset). */
void store_clear(void);

/* Numbers of the touch panel's calibration (delivery 80; touch.c). */
#define STORE_TOUCH 7
/* The calibration kept, STORE_TOUCH numbers into map; false: none. Not gone
   with a factory reset: it is the glass's, not the owner's. */
bool store_touch(int32_t map[STORE_TOUCH]);
/* Sets it, in memory. */
void store_set_touch(const int32_t map[STORE_TOUCH]);
/* Takes it out, in memory: one that was not proved. */
void store_no_touch(void);

/* How bright the screen is, 1 to 100; 100 when nothing is kept (delivery 87).
   A factory reset forgets it. */
int store_bright(void);
/* Sets it, in memory. */
void store_set_bright(int percent);

/* How long the screen stays lit untouched, in minutes; 0: for ever. 2 when
   nothing is kept (delivery 112: "Screen Blank" in "Settings"; two minutes for
   every panel before). A factory reset forgets it. */
int store_blank(void);
/* Sets it, in memory: 0 to STORE_BLANK_MAX. */
void store_set_blank(int minutes);
/* The longest that is kept, in minutes. */
#define STORE_BLANK_MAX 240

/* The time zone's rule ("" : none set). */
const char *store_zone(void);

/* Sets the zone's rule, in memory. One too long is not taken. */
void store_set_zone(const char *rule);

/* Writes what is in memory to flash. THE SCREEN MUST BE OFF: for a tenth of
   a second or so (0.4 s at the worst) neither core can read flash or PSRAM,
   core 1 stands still and the Presto's panel gets no picture. wipe: both
   sectors are written, so nothing forgotten stays in the other. Returns
   false when it could not - what was kept before then is as it was. */
bool store_save(bool wipe);

#endif
