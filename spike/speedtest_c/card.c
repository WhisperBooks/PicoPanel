/* card.c - the SD card for the timing test (card.h; notes/spike.md 9).
   NOT product code.

   THE PRESTO'S CARD, by SPI0 (as Pimoroni's MicroPython reads it): GPIO
   34 clock, 35 data out, 36 data in, 39 chip select - the Pico SDK's
   board header names them. SPI, not SDIO, for now: the vendored driver's
   SDIO keeps to PIO 0 and 1 below GPIO 32, and the card's pins are above
   it (spike.md 9). At 25 MHz - an SD card's top speed in SPI mode -
   about 3 MB/s is the most the wire carries.

   The driver asks the program for its cards (sd_get_num, sd_get_by_num -
   its hw_config.h): here, one. */

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "hardware/sync.h"
#include "ff.h"
#include "hw_config.h"
#include "sd_card.h"

#include "card.h"

#if FF_FS_EXFAT
#error "exFAT must be off (CLAUDE.md): spike/speedtest_c/ffconf.h was not the ffconf.h found"
#endif

/* The SPI the card is on. */
#define CARD_SPI spi0
/* The SPI clock. */
#define PIN_SCK PRESTO_SD_SCK_PIN
/* The SPI data out (to the card). */
#define PIN_MOSI PRESTO_SD_MOSI_PIN
/* The SPI data in (from the card). */
#define PIN_MISO PRESTO_SD_MISO_PIN
/* The card's chip select. */
#define PIN_CS PRESTO_SD_CS_PIN
/* The SPI speed once the card is up (it starts at 400 kHz): 25 MHz,
   150 / 6 exactly. */
#define CARD_SPI_HZ (25u * 1000u * 1000u)
/* How many folders deep the biggest file is looked for. */
#define MAX_DEPTH 3
/* Bytes of a path on the card, its closing NUL included. */
#define PATH_LEN 256

/* The card's SPI, as the driver wants it described. */
static spi_t card_spi = {
    .hw_inst = CARD_SPI,
    .miso_gpio = PIN_MISO,
    .mosi_gpio = PIN_MOSI,
    .sck_gpio = PIN_SCK,
    .baud_rate = CARD_SPI_HZ,
};

/* The card on that SPI, with its chip select. */
static sd_spi_if_t card_spi_if = {
    .spi = &card_spi,
    .ss_gpio = PIN_CS,
};

/* The card: SPI, no card-detect line (the Presto has none). */
static sd_card_t card = {
    .type = SD_IF_SPI,
    .spi_if_p = &card_spi_if,
    .use_card_detect = false,
};

/* The file system on the card. */
static FATFS fs;
/* The file being read. */
static FIL file;
/* The file is open. */
static bool file_open;
/* A file to time was found. */
static bool found;
/* The card is mounted. */
static bool mounted_ok;
/* The biggest file's path. */
static char best_path[PATH_LEN];
/* The biggest file's size in bytes. */
static uint64_t best_size;
/* The card's buffer for card_read (core 0's): each read lands here. */
static uint8_t chunk[CARD_CHUNK] __attribute__((aligned(4)));

/* The stream's ring: core 1 fills, core 0 empties. */
static uint8_t slots[CARD_SLOTS][CARD_SLOT_BYTES] __attribute__((aligned(4)));
/* Bytes in each slot once filled. */
static volatile int slot_len[CARD_SLOTS];
/* Slots filled so far (core 1 counts; slot = count % CARD_SLOTS). */
static volatile uint32_t filled;
/* Slots emptied so far (core 0 counts). */
static volatile uint32_t emptied;
/* Core 0's: buffers handed out by card_stream_get (emptied <= taken <=
   filled; those between emptied and taken are held - delivery 19). */
static uint32_t taken;
/* Core 0's: the stream's bytes in the buffers given back. */
static uint64_t released_bytes;
/* The stream is wanted: core 1 reads while it is set (core 0 sets it). */
static volatile bool streaming;
/* Core 1 is in the middle of a read (core 0 waits for it to clear). */
static volatile bool core1_reading;
/* The books listed (card.h). */
static card_book_t books[CARD_BOOKS_MAX];
/* How many of them. */
static int book_count;

/* Bytes core 1 still has to read for the stream. */
static volatile uint64_t stream_left;
/* Core 1 reached the end, or a read failed: no more slots will come. */
static volatile bool stream_done;
/* The stream's counts (card.h): the empty side is core 0's, the full
   and read sides core 1's - each written by one core only. */
static volatile card_stream_stats_t stats;
/* Core 0's: when it first found the ring empty in this wait (0: not
   waiting). */
static uint64_t empty_since;
/* Core 1's: when it first found the ring full in this wait (0: not
   waiting). */
static volatile uint64_t full_since;

/* The driver's: how many cards there are - one. */
size_t sd_get_num(void) {
    return 1;
}

/* The driver's: card num (0 only). */
sd_card_t *sd_get_by_num(size_t num) {
    return num == 0 ? &card : NULL;
}

/* True for names not to look in or time: hidden ones, and Windows's
   "System Volume Information". */
static bool skip_name(const char *name) {
    return name[0] == '.' || strcmp(name, "System Volume Information") == 0;
}

/* True for a name that ends in .epub (any case). */
static bool is_epub(const char *name) {
    size_t n = strlen(name);
    if (n < 5)
        return false;
    const char *e = name + n - 5;
    return e[0] == '.' && (e[1] | 0x20) == 'e' && (e[2] | 0x20) == 'p' &&
           (e[3] | 0x20) == 'u' && (e[4] | 0x20) == 'b';
}

/* Looks through the folder at path (len bytes of it used) and the
   folders in it, depth levels down at most, for the biggest file. */
static void scan(char *path, size_t len, int depth) {
    DIR dir;
    FILINFO info;
    if (f_opendir(&dir, path) != FR_OK)
        return;
    while (f_readdir(&dir, &info) == FR_OK && info.fname[0]) {
        if (skip_name(info.fname))
            continue;
        size_t name_len = strlen(info.fname);
        if (len + 1 + name_len + 1 > PATH_LEN)
            continue;                    /* too deep a path: left out */
        path[len] = '/';
        memcpy(path + len + 1, info.fname, name_len + 1);
        if (info.fattrib & AM_DIR) {
            if (depth > 0)
                scan(path, len + 1 + name_len, depth - 1);
        } else {
            if ((uint64_t)info.fsize > best_size) {
                best_size = (uint64_t)info.fsize;
                memcpy(best_path, path, len + 1 + name_len + 1);
            }
            if (is_epub(info.fname) && book_count < CARD_BOOKS_MAX &&
                len + 1 + name_len + 1 <= CARD_BOOK_PATH) {
                card_book_t *b = &books[book_count++];
                memcpy(b->path, path, len + 1 + name_len + 1);
                b->size = (uint64_t)info.fsize;
                snprintf(b->modified, sizeof b->modified, "%04u-%02u-%02uT%02u:%02u:%02u.000Z",
                         1980u + (info.fdate >> 9), (info.fdate >> 5) & 15u, info.fdate & 31u,
                         (unsigned)info.ftime >> 11, (info.ftime >> 5) & 63u, (info.ftime & 31u) * 2u);
            }
        }
        path[len] = '\0';
    }
    f_closedir(&dir);
}

/* Mounts the card and finds the file to time (card.h). */
bool card_start(void) {
    FRESULT r = f_mount(&fs, "0:", 1);
    if (r == FR_NOT_READY || r == FR_DISK_ERR) {
        printf("card: none found (FatFs %d)\n", r);
        return false;
    }
    if (r == FR_NO_FILESYSTEM) {
        printf("card: no FAT32 on it - exFAT is not read (CLAUDE.md): "
               "make it FAT32 (Rufus, notes/toolchain.md 7)\n");
        return false;
    }
    if (r != FR_OK) {
        printf("card: not mounted (FatFs %d)\n", r);
        return false;
    }
    mounted_ok = true;
    const char *kind = fs.fs_type == FS_FAT32 ? "FAT32"
                     : fs.fs_type == FS_FAT16 ? "FAT16"
                     : fs.fs_type == FS_FAT12 ? "FAT12" : "?";
    uint64_t bytes = (uint64_t)card.state.sectors * 512u;
    printf("card: %s, %lu MB, %s, SPI at %u MHz\n",
           card.state.card_type == SDCARD_V2HC ? "SDHC/SDXC" : "SD", (unsigned long)(bytes >> 20),
           kind, CARD_SPI_HZ / 1000000u);

    char path[PATH_LEN] = "";
    best_size = 0;
    book_count = 0;
    scan(path, 0, MAX_DEPTH);
    printf("card: %d book%s (.epub) listed for the link\n", book_count, book_count == 1 ? "" : "s");
    if (best_size == 0) {
        printf("card: no file on it to time\n");
        return false;
    }
    found = true;
    printf("card: the biggest file, timed: %s (%lu KB)\n", best_path,
           (unsigned long)(best_size >> 10));
    return true;
}

/* A file to time was found (card.h). */
bool card_ready(void) {
    return found;
}

/* The file's path (card.h). */
const char *card_file(void) {
    return best_path;
}

/* The file's size (card.h). */
uint64_t card_file_size(void) {
    return best_size;
}

/* Opens the file from its start (card.h). */
bool card_open(void) {
    if (!found)
        return false;
    if (file_open)
        card_close();
    FRESULT r = f_open(&file, best_path, FA_READ);
    if (r != FR_OK) {
        printf("card: %s not opened (FatFs %d)\n", best_path, r);
        return false;
    }
    file_open = true;
    return true;
}

/* Reads the next chunk (card.h). */
int card_read(const uint8_t **data) {
    UINT got = 0;
    if (!file_open)
        return -1;
    FRESULT r = f_read(&file, chunk, sizeof chunk, &got);
    if (r != FR_OK) {
        printf("card: read failed (FatFs %d)\n", r);
        return -1;
    }
    *data = chunk;
    return (int)got;
}

/* Closes the file (card.h). */
void card_close(void) {
    if (file_open)
        f_close(&file);
    file_open = false;
}

/* Starts a stream (card.h): the file opened here on core 0, then core 1
   woken to read ahead. */
bool card_stream_start(uint64_t total) {
    return card_stream_start_at(best_path, 0, total);
}

/* Starts a stream of the file at path from offset (card.h). */
bool card_stream_start_at(const char *path, uint64_t offset, uint64_t total) {
    card_stream_stop();
    if (!mounted_ok)
        return false;
    FRESULT r = f_open(&file, path, FA_READ);
    if (r != FR_OK) {
        printf("card: %s not opened (FatFs %d)\n", path, r);
        return false;
    }
    file_open = true;
    if (offset > 0 && f_lseek(&file, (FSIZE_t)offset) != FR_OK) {
        card_close();
        return false;
    }
    filled = 0;
    emptied = 0;
    taken = 0;
    released_bytes = 0;
    stream_left = total;
    stream_done = false;
    memset((void *)&stats, 0, sizeof stats);
    empty_since = 0;
    full_since = 0;
    __dmb();
    streaming = true;
    __sev();
    return true;
}

/* The next full slot, or 0 / -1 (card.h). */
int card_stream_get(const uint8_t **data) {
    bool done = stream_done;             /* first: set only after the last slot */
    __dmb();
    if (taken == filled) {
        if (!done && empty_since == 0) {   /* a wait for the card begins */
            empty_since = time_us_64();
            stats.empty_count = stats.empty_count + 1u;
        }
        return done ? -1 : 0;
    }
    if (empty_since != 0) {              /* the wait is over */
        stats.empty_us = stats.empty_us + (time_us_64() - empty_since);
        empty_since = 0;
    }
    __dmb();
    uint32_t slot = taken % CARD_SLOTS;
    taken++;
    *data = slots[slot];
    return slot_len[slot];
}

/* The oldest slot handed out goes back to core 1 (card.h). */
void card_stream_release(void) {
    if (emptied != taken) {
        released_bytes += (uint64_t)slot_len[emptied % CARD_SLOTS];
        __dmb();
        emptied = emptied + 1u;
        __sev();                         /* core 1 may be waiting for room */
    }
}

/* The slots handed out whose bytes are all acknowledged go back
   (card.h). */
void card_stream_acked(uint64_t bytes) {
    while (emptied != taken && bytes >= released_bytes + (uint64_t)slot_len[emptied % CARD_SLOTS])
        card_stream_release();
}

/* Stops the stream once core 1's read is done, and closes the file
   (card.h). */
void card_stream_stop(void) {
    streaming = false;
    __dmb();
    while (core1_reading)
        tight_loop_contents();
    card_close();
}

/* Core 1: one read into the ring when the stream wants it and there is
   room (card.h). */
bool card_core1_step(void) {
    if (!streaming || stream_done)
        return false;
    if (filled - emptied >= CARD_SLOTS) {
        if (full_since == 0) {           /* a wait for the WiFi begins */
            full_since = time_us_64();
            stats.full_count = stats.full_count + 1u;
        }
        return false;
    }
    if (full_since != 0) {               /* room again */
        stats.full_us = stats.full_us + (time_us_64() - full_since);
        full_since = 0;
    }
    core1_reading = true;
    __dmb();
    if (!streaming) {                    /* stopped meanwhile */
        core1_reading = false;
        return false;
    }
    uint32_t slot = filled % CARD_SLOTS;
    UINT want = stream_left < CARD_SLOT_BYTES ? (UINT)stream_left : CARD_SLOT_BYTES;
    UINT got = 0;
    uint64_t t0 = time_us_64();
    FRESULT r = want ? f_read(&file, slots[slot], want, &got) : FR_OK;
    stats.read_us = stats.read_us + (time_us_64() - t0);
    if (r != FR_OK || got == 0) {
        stream_done = true;              /* the end, or a failed read */
    } else {
        stats.reads = stats.reads + 1u;
        stats.bytes = stats.bytes + got;
        slot_len[slot] = (int)got;
        stream_left -= got;
        __dmb();
        filled = filled + 1u;
        if (stream_left == 0)
            stream_done = true;
    }
    __dmb();
    core1_reading = false;
    return true;
}

/* The last stream's counts (card.h). */
void card_stream_stats(card_stream_stats_t *out) {
    __dmb();
    memcpy(out, (const void *)&stats, sizeof *out);
}

/* True while a stream is going (card.h). */
bool card_stream_busy(void) {
    return streaming;
}

/* Lists the books again (card.h). */
void card_scan_books(void) {
    if (!mounted_ok || streaming || file_open)
        return;
    char path[PATH_LEN] = "";
    book_count = 0;
    best_size = 0;
    scan(path, 0, MAX_DEPTH);
    found = best_size > 0;
}

/* How many books (card.h). */
int card_book_count(void) {
    return book_count;
}

/* Book i (card.h). */
const card_book_t *card_book(int i) {
    return (i >= 0 && i < book_count) ? &books[i] : NULL;
}

/* The book at path, or -1 (card.h). */
int card_find_book(const char *path) {
    for (int i = 0; i < book_count; i++)
        if (strcmp(books[i].path, path) == 0)
            return i;
    return -1;
}

/* Reads a text file (card.h). */
bool card_read_text(const char *path, char *buf, size_t cap) {
    FIL f;
    UINT got = 0;
    if (!mounted_ok || streaming || cap == 0 || f_open(&f, path, FA_READ) != FR_OK)
        return false;
    FRESULT r = f_read(&f, buf, (UINT)(cap - 1), &got);
    f_close(&f);
    buf[got] = '\0';
    return r == FR_OK;
}

/* Writes a text file (card.h). */
bool card_write_text(const char *path, const char *text) {
    FIL f;
    UINT put = 0;
    size_t len = strlen(text);
    if (!mounted_ok || streaming || f_open(&f, path, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK)
        return false;
    FRESULT r = f_write(&f, text, (UINT)len, &put);
    FRESULT c = f_close(&f);
    return r == FR_OK && c == FR_OK && put == len;
}

/* The card is mounted (card.h). */
bool card_mounted(void) {
    return mounted_ok;
}

