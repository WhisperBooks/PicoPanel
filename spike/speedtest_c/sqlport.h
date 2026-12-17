/* sqlport.h - SQLite on the Presto: its files over FatFs, its memory in
   PSRAM, its own stack (sqlport.c; notes/spike.md 19, delivery 46). */

#ifndef SQLPORT_H
#define SQLPORT_H

#include <stdbool.h>

/* Starts SQLite once (core 0, after the card's lock exists - card_start).
   False when it could not start. */
bool sqlport_start(void);

/* True once SQLite has started. */
bool sqlport_ready(void);

/* Runs fn(arg) on SQLite's own stack and returns its value - EVERY call
   into SQLite goes through this (core 0's own stack is 2 KB). Calls made
   from inside fn go straight through. */
int sqlport_call(int (*fn)(void *), void *arg);

/* fn called at each of SQLite's reads and writes (main.c's watchdog
   feed: a long commit is not a stopped main loop). */
void sqlport_set_tick(void (*fn)(void));

#endif
