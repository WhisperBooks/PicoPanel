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

/* Buffers in the stream's ring. */
#define CARD_SLOTS 4
/* Bytes of each (one f_read each): 32 KB since delivery 16 - at 16 KB a
   real book went at 1.33 MB/s, the card's command time paid twice as
   often (spike.md 10). */
#define CARD_SLOT_BYTES (32 * 1024)

/* Core 0: opens the file from its start and has core 1 read up to total
   bytes of it ahead into the ring. Returns false when it cannot. */
bool card_stream_start(uint64_t total);

/* Core 0: the same for the file at path, from byte offset (the link's
   /book, delivery 15). Returns false when it cannot be opened or sought. */
bool card_stream_start_at(const char *path, uint64_t offset, uint64_t total);

/* True while a stream is going (one at a time: the link's /book and
   /N/card share the ring). */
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

/* THE BOOKS (delivery 15, the link's /books): every .epub on the card,
   three folders deep, listed at card_start and again by card_scan_books -
   kept here, because FatFs cannot be asked by core 0 while core 1 reads. */

/* The most books listed. */
#define CARD_BOOKS_MAX 64
/* Bytes of a book's path on the card, its closing NUL included. */
#define CARD_BOOK_PATH 200

/* A book on the card. */
typedef struct {
    /* Its path from the card's top ("/Harry Potter/Book 1.epub"), UTF-8. */
    char path[CARD_BOOK_PATH];
    /* Its size in bytes. */
    uint64_t size;
    /* When it was last changed, as the link writes it
       ("2026-12-16T10:00:00.000Z" - the card's local time). */
    char modified[25];
} card_book_t;

/* Lists the card's books again (core 0; not while a stream is going -
   then it does nothing). */
void card_scan_books(void);

/* How many books are listed. */
int card_book_count(void);

/* Book i of the list (0 - card_book_count() - 1). */
const card_book_t *card_book(int i);

/* The index of the book whose path is path, or -1: only a listed book
   is ever served. */
int card_find_book(const char *path);

/* Reads the text file at path (up to cap - 1 bytes) into buf, closed
   with a NUL. Returns false when there is none. Core 0, no stream going. */
bool card_read_text(const char *path, char *buf, size_t cap);

/* Writes text as the whole of the file at path (made or replaced).
   Returns false when it could not. Core 0, no stream going. */
bool card_write_text(const char *path, const char *text);

/* Core 1: reads the stream's next buffer when there is room in the ring.
   Returns true when it read (call again soon), false when it had nothing
   to do. Called from core 1's loop (presto_screen.c). */
bool card_core1_step(void);

#endif
