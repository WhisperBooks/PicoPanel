/* card.h - the SD card for the timing test (notes/spike.md 9). NOT
   product code.

   The card is read through the vendored no-OS-FatFS-SD-SDIO-SPI-RPi-Pico
   (lib/) - Carl Kugler's SPI driver and ChaN's FatFs, FAT32 only
   (ffconf.h: no exFAT, ever). At the start the card is mounted and the
   biggest file on it (looked for three folders deep) is chosen as the
   one to time: a book, on the owner's card.

   TWO WAYS TO READ (delivery 13). card_read: on core 0, the card alone
   (/N/read). The STREAM: core 1 reads ahead into a ring of CARD_SLOTS
   buffers while core 0 sends from it (/N/card) - read on core 0, each
   read stopped the WiFi for its 13 ms and card-to-WiFi fell to half
   (spike.md 9). Never both at once: a stream is started and stopped by
   core 0 only while nothing else reads. */

#ifndef CARD_H
#define CARD_H

#include <stdbool.h>
#include <stdint.h>

/* Bytes the card is read in at a time (one f_read, many sectors). */
#define CARD_CHUNK (32 * 1024)

/* Mounts the card and finds its biggest file; prints what it found (the
   card's size, FAT32 or why not, the file and its size). Returns false
   when there is no card, no FAT32 on it, or no file. */
bool card_start(void);

/* True once card_start has mounted the card (FAT32). */
bool card_mounted(void);

/* What is in the slot, in words (delivery 39): "FAT32", "no card",
   "exFAT - not read", "NTFS - not read", "blank - no file system", ... */
const char *card_state(void);

/* True when a card is in the slot, usable or not. */
bool card_in_slot(void);

/* THE CARD TO BE OFFERED A FORMAT UNASKED (delivery 123): a number of its own
   for each card put in that nothing here reads and that is plainly another
   system's - exFAT, NTFS, GPT, Linux - or blank; 0 for no such card. NOT for a
   damaged FAT32, an unreadable card, or one not known: books may be on it, and
   "Format Card" is there when it is meant. A format that failed leaves the
   number as it was. */
unsigned card_offer(void);

/* The change card_watch said last was A CARD PUT IN (delivery 124), readable or
   not - not one taken out, and not a card that failed one read and was there
   again at the same look. */
bool card_put_in(void);

/* Looks at the slot (delivery 39 - the Presto has no card-detect line):
   a card taken out, swapped, or put in - mounted and its books listed,
   or named when it cannot be read. Core 0, every few seconds, never while
   a stream or a file is open. Returns 1 when the slot changed, else 0. */
int card_watch(void);

/* Formats the card FAT32 (one partition, 32 KB clusters) and mounts it -
   ERASES EVERYTHING ON IT. Core 0, blocking (tens of seconds on a large
   card): the watchdog off meanwhile. False when it failed. */
bool card_format(void);

/* THE CARD FILLED to the brim with blocks each its own (delivery 43;
   fill_pattern.h; notes/spike.md 18): FILL0000.BIN ... and FILL.TXT,
   checked on Windows by tools/verify_fill. A fill begun before is
   resumed. 0 when started; -1 and why in msg when not. */
int card_fill_start(char *msg, size_t cap);

/* One chunk (32 KB) of the fill - core 0, each time round the main loop.
   0 going (or none), 1 ended (the card full, or no file could be made),
   -1 stopped by a refused write. */
int card_fill_step(void);

/* Stops the fill (/fill resumes it). */
void card_fill_stop(void);

/* The fill is going - the card is not read for books meanwhile
   (card_stream_busy says so). */
bool card_filling(void);

/* The fill's progress for the screen ("fill 12.3/119 GB 2.10MB/s"). */
void card_fill_progress(char *line, size_t cap);

/* True once card_start has found a file to time. */
bool card_ready(void);

/* The file's path on the card ("" before card_start). */
const char *card_file(void);

/* The file's size in bytes (0 before card_start). */
uint64_t card_file_size(void);

/* Opens the file from its start. Returns false when it cannot. */
bool card_open(void);

/* Reads the next CARD_CHUNK bytes (fewer at the file's end) into the
   card's own buffer and points data at them. Returns the bytes read: 0
   at the end, -1 on an error (printed). */
int card_read(const uint8_t **data);

/* Closes the file. */
void card_close(void);

#ifndef CARD_SLOTS
/* Buffers in the stream's ring: 4 (3 on the Pico 2 W, which has no
   PSRAM and less SRAM to spare - CMakeLists.txt, delivery 47). */
#define CARD_SLOTS 4
#endif
/* Bytes of each (one f_read each): 32 KB since delivery 16 - at 16 KB a
   real book went at 1.33 MB/s, the card's command time paid twice as
   often (spike.md 10). */
#define CARD_SLOT_BYTES (32 * 1024)

/* Core 0: opens the file from its start and has core 1 read up to total
   bytes of it ahead into the ring. Returns false when it cannot. */
bool card_stream_start(uint64_t total);

/* Core 0: the same for the file at path, from byte offset (the link's
   /book, delivery 15). Returns false when it cannot be opened or sought,
   or while core 0's own read has the file (delivery 51). */
bool card_stream_start_at(const char *path, uint64_t offset, uint64_t total);

/* True while the card's one file is in use: a stream (one at a time:
   the link's /book and /N/card share the ring), the fill, or core 0's
   own read (card_open ... card_close, /N/read - counted since delivery
   51). Asked BEFORE card_open or a stream's start, never after. */
bool card_stream_busy(void);

/* Core 0: the next full buffer of the stream - data points at it and
   its bytes are returned; 0 when none is ready yet (core 1 still
   reading); -1 at the end or after an error. A buffer is the caller's
   until it is given back (card_stream_release or card_stream_acked);
   since delivery 19 more than one may be held at once - lwIP sends
   straight from them, not from a copy. */
int card_stream_get(const uint8_t **data);

/* Core 0: gives the oldest buffer handed out back to core 1. */
void card_stream_release(void);

/* Core 0: gives back, oldest first, every buffer handed out whose bytes
   all lie in the stream's first `bytes` - those the reader has
   acknowledged (delivery 19: until then lwIP may still need them). */
void card_stream_acked(uint64_t bytes);

/* Core 0: stops the stream (core 1's read finished first) and closes the
   file. Harmless when none is going. */
void card_stream_stop(void);

/* What a stream's two sides waited for (delivery 17): which one holds a
   download back. Counted from card_stream_start to the stream's end;
   kept after it is stopped, until the next start. */
typedef struct {
    /* Times core 0 asked for a buffer and found none read - the WiFi
       waiting for the card. */
    uint32_t empty_count;
    /* How long, in all, core 0 found it empty until a buffer came. */
    uint64_t empty_us;
    /* Times core 1 had a buffer to read and found the ring full (each
       buffer read, or being sent and not yet acknowledged) - the card
       waiting for the WiFi. */
    uint32_t full_count;
    /* How long, in all, until core 1 had room again. */
    uint64_t full_us;
    /* Reads core 1 made (one buffer each). */
    uint32_t reads;
    /* How long core 1 spent in them. */
    uint64_t read_us;
    /* The bytes they brought. */
    uint64_t bytes;
} card_stream_stats_t;

/* Core 0: the last stream's counts, copied into out. */
void card_stream_stats(card_stream_stats_t *out);

/* THE BOOKS (delivery 15, the link's /books): every .epub on the card - and
   since delivery 73 every .m4b, .m4a and .mp3 (catalog_type) -, eight folders
   deep, since delivery 46 in the card's own SQLite
   catalogue (catalog.h), brought up to date after each mount; only a book
   in it is ever served. */

/* Bytes of a book's path on the card, its closing NUL included (200
   until delivery 46). */
#define CARD_BOOK_PATH 320

/* A book on the card. */
typedef struct {
    /* Its path from the card's top ("/Harry Potter/Book 1.epub"), UTF-8. */
    char path[CARD_BOOK_PATH];
    /* Its size in bytes. */
    uint64_t size;
    /* When it was last changed, as the link writes it
       ("2026-12-16T10:00:00.000Z" - the card's local time). */
    char modified[25];
    /* Its files: 1, or more for a folder of .mp3 files shown as one book -
       path is then the first of them, size and modified are of them all.
       Set by catalog_sorted alone (delivery 118). */
    int files;
} card_book_t;

/* Takes the card's lock - FatFs shared by core 0 (SQLite, the catalogue's
   walk) and core 1 (a stream's reads); delivery 46. Held only around a
   FatFs call or two. */
void card_lock(void);

/* Gives the card's lock back. */
void card_unlock(void);

/* A PART OF A BOOK READ BESIDE THE STREAM (delivery 62: a player's
   /slice): a file object of its own, read by core 0 a little at a time
   under the card's lock - so a sound can play, or stand paused, for
   hours without holding the one stream that books are sent by. */
typedef struct card_part card_part_t;

/* Opens the book at path for card_part_read; NULL when it cannot be
   opened or there is no memory. Core 0. */
card_part_t *card_part_open(const char *path);

/* Reads up to want bytes (at most CARD_PART_MAX) from offset on; data
   points to them, good until the next call of this, card_read or the
   fill. Returns how many - FEWER THAN WANTED where the piece read from the
   card ends (delivery 93: 8 KB at a time, whole sectors, given out until used
   up; ask again for the rest) -, 0 at the file's end, -1 when the read failed
   (the card taken out too - the part is then only to be closed). Core
   0. NOT WITH THE CARD'S LOCK HELD, nor in a call that keeps core 1 from its
   loop: it may wait for a piece core 1 is reading (delivery 96). */
int card_part_read(card_part_t *part, uint64_t offset, size_t want, const uint8_t **data);

/* READS AHEAD for a part that is being sent (delivery 94; BY CORE 1 since 96):
   this part's next pieces are wanted - the one with the byte at offset and up
   to more after it (three at the most). It asks core 1 for the first of them
   that is not there, one piece of 8 KB at a time, and comes back at once; true
   when it asked. FROM THEN ON card_part_read asks for the next one each time it
   gives some of this part out (delivery 97), until another part is named here
   or this one is closed. ONE PART AT A TIME. card_part_read gives out of what
   is there, waits the few ms core 1 still needs for a piece it is at, and
   reads itself what was not asked. Nothing is read but as this part's bytes
   are taken, so far and no further: a part nobody reads is read for no more.
   Core 0. */
bool card_part_ahead(card_part_t *part, uint64_t offset, unsigned more);

/* How many pieces core 1 has read ahead since the start, and how long it took,
   in us: for /log. Core 0. */
void card_part_ahead_stats(uint32_t *reads, uint64_t *us);

/* Closes it (NULL: nothing). */
void card_part_close(card_part_t *part);

/* The most card_part_read gives at once. What it reads from the card at once
   is 8 KB: some 4 ms. */
#define CARD_PART_MAX 12288u

/* Gives each of the panel's own files in the card's top folder (a name
   that begins "picopanel-") that has NO DATE the date and time of now,
   as its "modified" (FatFs cannot write "created"). Returns how many it
   dated; -1 when it could not look yet (no card, a stream going, or the
   time not known - asked again later). Core 0, no stream going, no
   catalogue scan going. */
int card_date_files(void);

/* Reads the text file at path into buf, closed with a NUL, and TELLS "NOT THERE"
   FROM "COULD NOT BE READ" (delivery 117; until then both were false, and an id
   was written over what had only not been read): 1 read, whole, 0 there is no such file, -1 it could not be read - no
   card, a stream going, an error, or longer than cap - 1 bytes. A ".new" is not
   looked for. Core 0, no stream going. */
int card_text_get(const char *path, char *buf, size_t cap);

/* The card answers now: its top folder can be read. */
bool card_answers(void);

/* A text file renamed. False when it could not be. */
bool card_text_rename(const char *from, const char *to);

/* Writes text as the whole of the file at path (made or replaced) - to
   "<path>.new" first, then renamed over it, so a card pulled meanwhile keeps
   the old text or has the new, or the new under its ".new" alone (delivery 51).
   False when it could not: the old text is there still, or the new under
   ".new" - for want of room it is never emptied and written in place (117).
   Core 0, no stream going. */
bool card_write_new(const char *path, const char *text);

/* Erases the text file at path, and the "<path>.new" a write cut short may
   have left: written over with blanks, then
   deleted (delivery 77). A copy of it from before its last change may still
   be in the card's free space: only writing the whole card takes those away.
   True when neither is there after. Core 0, no stream going. */
bool card_erase_text(const char *path);

/* THE CARD'S SPI SHARED (delivery 47 - the ResTouch's: SPI1 with its
   LCD). card_bus_init makes the bus's mutex - before the screen starts
   (main.c). card_bus_take waits for the bus (the card's driver holds it
   for each command or block it moves) and keeps the card's clock; the
   taker may then set its own clock and select its own chip, and must
   leave its chip deselected and the receive FIFO empty before
   card_bus_give, which puts the card's clock back. Not to be nested, and
   the card's lock (card_lock) never taken while the bus is held - the
   driver takes the bus inside that lock. */
void card_bus_init(void);

/* Takes the card's SPI (above). */
void card_bus_take(void);

/* Gives the card's SPI back, its clock as the card had it (above). */
void card_bus_give(void);

/* Core 1: reads the stream's next buffer when there is room in the ring.
   Returns true when it read (call again soon), false when it had nothing
   to do. Called from core 1's loop (presto_screen.c, restouch_screen.c). */
bool card_core1_step(void);

#endif
