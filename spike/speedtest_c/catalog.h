/* catalog.h - the card's books in SQLite (catalog.c; notes/spike.md 19,
   delivery 46): /picopanel-books.db on each card, brought up to date with
   the card's folders after it is mounted, a few entries each time round
   the main loop. Core 0 only. */

#ifndef CATALOG_H
#define CATALOG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "card.h"

/* Opens (or makes) the mounted card's catalogue and starts its scan.
   False when it could not (said on the serial port). */
bool catalog_open(void);

/* Closes the catalogue (the card taken out, or about to be formatted); a
   scan going is dropped (its changes rolled back). */
void catalog_close(void);

/* The catalogue is open. */
bool catalog_ready(void);

/* A scan is going. */
bool catalog_scanning(void);

/* A few of the card's folder entries looked at: 0 going (or none), 1 the
   scan has just ended, -1 it failed (the catalogue closed). */
int catalog_step(void);

/* Folder entries looked at by the scan going (or the last). */
uint32_t catalog_looked(void);

/* Books in the catalogue. */
int catalog_count(void);

/* The book at path (as the link names it) into out; false when there is
   none. */
bool catalog_find(const char *path, card_book_t *out);

/* A walk through every book, in the catalogue's order: catalog_list_next
   fills out until false; catalog_list_close ends it (always). NULL when
   it could not begin. */
void *catalog_list_open(void);

/* The next book of the walk into out; false at the end. */
bool catalog_list_next(void *it, card_book_t *out);

/* Ends a walk. */
void catalog_list_close(void *it);

/* The biggest file the last scan saw, any kind (/N/card's timing): false
   when none. */
bool catalog_largest(char *path, size_t cap, uint64_t *size);

#endif
