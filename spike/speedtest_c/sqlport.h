/* sqlport.h - SQLite on the boards: its files over FatFs, its memory in
   PSRAM (in SRAM on the Pico 2 W), its own stack (sqlport.c;
   notes/spike.md 19, deliveries 46, 47). */

#ifndef SQLPORT_H
#define SQLPORT_H

#include <stdbool.h>

#ifndef SQL_PSRAM
/* 1 when SQLite's memory is in PSRAM (the Presto, the Plus 2 W -
   CMakeLists.txt); 0: in SRAM (the Pico 2 W has no PSRAM, delivery
   47). */
#define SQL_PSRAM 1
#endif

/* Starts SQLite once (core 0, after the card's lock exists - card_start).
   False when it could not start. */
bool sqlport_start(void);

/* The page cache's size in KB for this board's memory (catalog.c's
   PRAGMA cache_size). */
int sqlport_cache_kb(void);

/* The biggest page a catalogue may have on this board, in bytes: 1024
   on the Pico 2 W (its memory - sqlport.c), else 65536. */
int sqlport_page_max(void);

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
