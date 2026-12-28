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

/* WHAT IS LISTED AND SERVED, by its name's end (any case): an .epub, and
   since delivery 73 a plain audiobook - .m4b, .mp3; .m4a since 74, as
   epubunum's IsAudioBookName - which the reader knows by its name (the owner 2026-12-19 14:27: "They should be listed and reader
   will deal with them"). Its type for HTTP, or NULL for any other file. The
   one place that chooses. */
const char *catalog_type(const char *name);

/* Opens (or makes) the mounted card's catalogue and starts its scan.
   False when it could not (said on the serial port). */
bool catalog_open(void);

/* Closes the catalogue (the card taken out, or about to be formatted); a
   scan going is dropped (its changes rolled back). */
void catalog_close(void);

/* Closes the catalogue and deletes it (the factory reset, delivery 77): the
   next mount makes it again. False when it is still there. */
bool catalog_erase(void);

/* The catalogue is open and can be read: false with no card, after a
   read of it failed, and while a damaged one is being made again
   (delivery 59) - "not now", never "no books". */
bool catalog_ready(void);

/* A read of the catalogue failed and it has not been opened again
   (delivery 59). */
bool catalog_failed(void);

/* Opens it again after a failed read, a few times at most (said in the
   log), and scans the card again; nothing to do when none failed. With
   the card in and no list going to a reader (link_listing). */
void catalog_again(void);

/* A scan is going. */
bool catalog_scanning(void);

/* A few of the card's folder entries looked at: 0 going (or none), 1 the
   scan has just ended, -1 it failed (the catalogue closed). */
int catalog_step(void);

/* Folder entries looked at by the scan going (or the last). */
uint32_t catalog_looked(void);

/* Books in the catalogue, AS THE PANEL COUNTS AND SHOWS THEM (delivery 118):
   the .mp3 files of one folder are one book, as bookmanagerd's Totals has it
   (the tags that would say better are not read here); one in the card's top
   folder is a book by itself. A reader is still given every file (/books):
   it puts them together itself, by their tags. */
int catalog_count(void);

/* A book's name as the panel shows it, into out: its file's, without the end
   that says what it is - or, for a folder of .mp3 files (b->files more than
   1), the folder's; a '_' as a blank. */
void catalog_name(const card_book_t *b, char *out, size_t cap);

/* The book at path (as the link names it) into out: 1 found, 0 no such
   book, -1 the catalogue could not be read (delivery 59). */
int catalog_find(const char *path, card_book_t *out);

/* A walk through every book, in the catalogue's order: catalog_list_next
   fills out while it answers 1; catalog_list_close ends it (always).
   NULL when it could not begin - the catalogue not read, not "no books". */
void *catalog_list_open(void);

/* The next book of the walk into out: 1 a book, 0 the end, -1 the
   catalogue could not be read (delivery 59). */
int catalog_list_next(void *it, card_book_t *out);

/* Ends a walk. */
void catalog_list_close(void *it);

/* BOOKS IN THE ORDER OF THEIR NAMES as the panel shows them (catalog_name),
   a folder of .mp3 files one book (catalog_count); any case; two of
   one name by their paths - the panel's "Library" (library.c, delivery 103): up to n of them
   into out, those AFTER the book at path `from` (forward; "" : from the first)
   or BEFORE it (not forward; "" : from the last). Forward, out[0] is the
   nearest; backward they are written from out's end, out[n - 1] the nearest -
   in their order either way when n came. How many came; -1 when the catalogue
   could not be asked (said in the log; the catalogue is kept as it is for the
   readers). Every book is looked at each time: no index of names is kept. */
int catalog_sorted(const char *from, bool forward, card_book_t *out, int n);

/* The biggest file the last scan saw, any kind (/N/card's timing): false
   when none. */
bool catalog_largest(char *path, size_t cap, uint64_t *size);

#endif
