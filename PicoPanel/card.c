/* card.c - the SD card for the timing test (card.h; notes/spike.md 9).
   NOT product code.

   THE PRESTO'S CARD, by SPI0 (as Pimoroni's MicroPython reads it): GPIO
   34 clock, 35 data out, 36 data in, 39 chip select - the Pico SDK's
   board header names them. SPI, not SDIO, for now: the vendored driver's
   SDIO keeps to PIO 0 and 1 below GPIO 32, and the card's pins are above
   it (spike.md 9). At 25 MHz - an SD card's top speed in SPI mode -
   about 3 MB/s is the most the wire carries.

   THE RESTOUCH'S CARD (delivery 47): on the LCD's SPI1 - below, at
   CARD_SPI.

   The driver asks the program for its cards (sd_get_num, sd_get_by_num -
   its hw_config.h): here, one. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pico/stdlib.h"
#include "hardware/sync.h"
#include "hardware/spi.h"
#include "ff.h"
#include "diskio.h"
#include "hw_config.h"
#include "sd_card.h"
#include "sd_timeouts.h"
#include "pico/rand.h"
#include "pico/mutex.h"
#include "fill_pattern.h"
#include "catalog.h"
#include "sqlport.h"

#include "card.h"

#if FF_FS_EXFAT
#error "exFAT must be off (CLAUDE.md): PicoPanel/ffconf.h was not the ffconf.h found"
#endif

#if SCREEN_RESTOUCH
/* THE RESTOUCH 3.5'S CARD (delivery 47): Waveshare's slot is wired by
   six 3-way pads (H1 - H6 on their schematic) to SDIO or to the LCD's
   SPI; their own demo reads the card by SPI, so SPI1 it is - shared
   with the LCD (restouch_screen.c takes it by card_bus_take for each
   strip it sends). GPIO 10 clock, 11 data out, 12 data in, 22 chip
   select (SD_CS/D3). SDIO is no choice here: its clock is GPIO 5, and
   the vendored driver wants it beside the data pins (19 - 22). */
/* The SPI the card is on. */
#define CARD_SPI spi1
/* The SPI clock. */
#define PIN_SCK 10
/* The SPI data out (to the card). */
#define PIN_MOSI 11
/* The SPI data in (from the card). */
#define PIN_MISO 12
/* The card's chip select. */
#define PIN_CS 22
#else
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
#endif
/* The SPI speed once the card is up (it starts at 400 kHz): 25 MHz,
   150 / 6 exactly. */
#define CARD_SPI_HZ (25u * 1000u * 1000u)
/* How long the driver waits for a busy card while formatting, in ms
   (its own 2 s otherwise). */
#define FORMAT_WAIT_MS 10000u
/* Bytes of a path on the card, its closing NUL included. */
#define PATH_LEN 512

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
/* Forgets what chunk[] holds of a part's bytes (below, with card_part_read):
   called by whatever takes chunk[] whole. */
static void part_windows_drop(const card_part_t *part);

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
/* What is in the slot (delivery 39): the card watched, swapped, formatted. */
typedef enum {
    /* Nothing answers. */
    SLOT_EMPTY,
    /* A card with FAT32 (or FAT16/12), mounted. */
    SLOT_MOUNTED,
    /* A card, but nothing here reads it (exFAT, NTFS, blank, ...): left
       alone until it is taken out (or formatted). */
    SLOT_UNUSABLE
} slot_t;
/* The slot now. */
static slot_t slot = SLOT_EMPTY;
/* The slot in words, for the screen and /log (card_state). */
static char slot_text[48] = "no card";
/* The card in the slot when a format of it is to be offered unasked, 0 when not
   (card_offer; delivery 123), and the last number given. */
static unsigned offer, offers;
/* As card_put_in says it. */
static bool put_in;
/* The mounted volume's serial number (its boot sector), to tell a card
   swapped between two looks. */
static uint32_t volume_serial;
/* Tries to start a card that answers but will not set up (half in, or
   still waking - the owner 15:31: "Timeout waiting for card"); then left
   until it is taken out. */
static int start_tries;
/* Times tried before giving up on such a card. */
#define START_TRIES_MAX 6
/* A sector, read to see what is on a card (core 0's). */
static uint8_t sector[512] __attribute__((aligned(4)));
/* The card is being filled (card_fill_start, delivery 43). */
static bool filling;
/* THE CARD'S LOCK (delivery 46): core 0's FatFs calls (SQLite's,
   catalog.c's walk) and core 1's stream reads share the card - FatFs is
   not reentrant and keeps one window for the volume. A Pico SDK mutex:
   both cores. */
auto_init_mutex(card_mx);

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

/* THE DRIVER'S MESSAGES (delivery 40, the owner 2026-12-17 14:44: a
   format failed with FatFs's bare "1", a disk error, and nothing else):
   without USE_PRINTF the vendored driver hands its error and info
   messages to these, whose own versions (weak, my_debug.c) drop them -
   here they go to the serial port and the log. */
void put_out_error_message(const char *s) {
    printf("card driver: %s", s);
}

/* The driver's info messages, as its errors. */
void put_out_info_message(const char *s) {
    printf("card driver: %s", s);
}

/* THE BUS SHARED (delivery 47): the driver takes card_spi's mutex around
   each thing it does on the bus, and leaves its clock set; the
   ResTouch's LCD takes the same mutex for each strip, with its own clock
   and the card's put back after (card_bus_take / card_bus_give). */
/* The card's clock, kept while the bus is lent: SSPCPSR. */
static uint32_t bus_cpsr;
/* The card's clock, kept while the bus is lent: SSPCR0 (SCR and the
   format). */
static uint32_t bus_cr0;

/* The bus's mutex made (card.h). */
void card_bus_init(void) {
    if (!mutex_is_initialized(&card_spi.mutex))
        mutex_init(&card_spi.mutex);
}

/* The bus taken, the card's clock kept (card.h). */
void card_bus_take(void) {
    mutex_enter_blocking(&card_spi.mutex);
    bus_cpsr = spi_get_hw(CARD_SPI)->cpsr;
    bus_cr0 = spi_get_hw(CARD_SPI)->cr0;
}

/* The card's clock put back, the bus given back (card.h). */
void card_bus_give(void) {
    spi_hw_t *hw = spi_get_hw(CARD_SPI);
    uint32_t enabled = hw->cr1 & SPI_SSPCR1_SSE_BITS;
    hw_clear_bits(&hw->cr1, SPI_SSPCR1_SSE_BITS);
    hw->cpsr = bus_cpsr;
    hw->cr0 = bus_cr0;
    hw_set_bits(&hw->cr1, enabled);
    mutex_exit(&card_spi.mutex);
}

/* The driver's: how many cards there are - one. */
size_t sd_get_num(void) {
    return 1;
}

/* The driver's: card num (0 only). */
sd_card_t *sd_get_by_num(size_t num) {
    return num == 0 ? &card : NULL;
}

/* Little-endian 32 bits at p. */
static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* True when the 8 bytes at p are the file system name n (8 characters,
   padded with spaces, as boot sectors keep it). */
static bool fs_name(const uint8_t *p, const char *n) {
    return memcmp(p, n, 8) == 0;
}

/* This card is another system's, or blank: a format of it is offered. */
static void offer_it(void) {
    if (++offers == 0)                   /* (0 is for none) */
        offers = 1;
    offer = offers;
}

/* A boot sector's file system in words into out (cap bytes); false when
   it is none that this knows. */
static bool name_boot_sector(const uint8_t *b, char *out, size_t cap) {
    if (fs_name(b + 3, "EXFAT   ")) {
        snprintf(out, cap, "exFAT - not read");
        offer_it();
    } else if (fs_name(b + 3, "NTFS    ")) {
        snprintf(out, cap, "NTFS - not read");
        offer_it();
    } else if (fs_name(b + 0x52, "FAT32   "))
        snprintf(out, cap, "FAT32 - damaged");
    else
        return false;
    return true;
}

/* WHAT IS ON A CARD that FatFs did not mount (delivery 39, the owner
   2026-12-17 13:36: "detect non-Fat32 media being inserted"): its first
   sector, and the first partition's, read and named into slot_text -
   exFAT, NTFS, GPT, Linux, blank, or the partition's type number. */
static void name_card(void) {
    if (disk_read(0, sector, 0, 1) != RES_OK) {
        snprintf(slot_text, sizeof slot_text, "unreadable");
        return;
    }
    bool blank = true;
    for (size_t i = 0; i < sizeof sector && blank; i++)
        blank = sector[i] == 0;
    if (blank) {
        snprintf(slot_text, sizeof slot_text, "blank - no file system");
        offer_it();
        return;
    }
    if (sector[510] != 0x55 || sector[511] != 0xAA) {
        snprintf(slot_text, sizeof slot_text, "no file system known");
        return;
    }
    if (name_boot_sector(sector, slot_text, sizeof slot_text))
        return;                          /* a file system with no partition table */
    uint8_t type = sector[0x1BE + 4];    /* the first partition */
    uint32_t start = le32(sector + 0x1BE + 8);
    if (type == 0xEE) {
        snprintf(slot_text, sizeof slot_text, "GPT - not read");
        offer_it();
        return;
    }
    if (type == 0x83) {
        snprintf(slot_text, sizeof slot_text, "Linux - not read");
        offer_it();
        return;
    }
    if (type != 0 && start != 0 && disk_read(0, sector, start, 1) == RES_OK &&
        name_boot_sector(sector, slot_text, sizeof slot_text))
        return;
    snprintf(slot_text, sizeof slot_text, "partition type 0x%02x - not read", type);
}

/* Mounts what is in the slot: lists its books and finds the file to
   time, or names what is there. Returns true when mounted. */
static bool mount_card(void) {
    FRESULT r = f_mount(&fs, "0:", 1);
    if (r == FR_NOT_READY || r == FR_DISK_ERR) {
        slot = SLOT_EMPTY;
        snprintf(slot_text, sizeof slot_text, "no card");
        printf("card: none found (FatFs %d)\n", r);
        return false;
    }
    if (r != FR_OK) {
        f_mount(NULL, "0:", 0);
        slot = SLOT_UNUSABLE;
        offer = 0;                       /* name_card says whether one is to be offered */
        if (r == FR_NO_FILESYSTEM)
            name_card();
        else
            snprintf(slot_text, sizeof slot_text, "not mounted (FatFs %d)", r);
        printf("card: %s - it can be made FAT32 by /format (erases it)\n", slot_text);
        return false;
    }
    mounted_ok = true;
    slot = SLOT_MOUNTED;
    const char *kind = fs.fs_type == FS_FAT32 ? "FAT32"
                     : fs.fs_type == FS_FAT16 ? "FAT16"
                     : fs.fs_type == FS_FAT12 ? "FAT12" : "?";
    snprintf(slot_text, sizeof slot_text, "%s", kind);
    volume_serial = 0;
    uint8_t nt_flags = 0;
    if (disk_read(0, sector, fs.volbase, 1) == RES_OK) {
        volume_serial = le32(sector + (fs.fs_type == FS_FAT32 ? 0x43 : 0x27));
        nt_flags = sector[fs.fs_type == FS_FAT32 ? 0x41 : 0x25];
    }
    uint64_t bytes = (uint64_t)card.state.sectors * 512u;
    printf("card: %s, %lu MB, %s, SPI at %u MHz\n",
           card.state.card_type == SDCARD_V2HC ? "SDHC/SDXC" : "SD", (unsigned long)(bytes >> 20),
           kind, CARD_SPI_HZ / 1000000u);
    /* THE DIRTY MARKERS (delivery 44, the owner 2026-12-17 15:42: a card
       formatted here, put in Windows - "scan and fix?", fsutil: dirty):
       FAT32 keeps two - FAT[1]'s bit 27 (1: shut down clean) and bit 26
       (1: no disk error), and the boot sector's byte 0x41 bit 0 (Windows
       NT's: 1 dirty). Read and said, never changed - so a card's state
       as the panel leaves it, and as a computer left it, is in /log. */
    if (fs.fs_type == FS_FAT32 && disk_read(0, sector, fs.fatbase, 1) == RES_OK) {
        uint32_t fat1 = le32(sector + 4);
        bool clean = (fat1 & 0x08000000u) && (fat1 & 0x04000000u) && !(nt_flags & 1u);
        if (clean)
            printf("card: FAT32 marked clean\n");
        else
            printf("card: marked DIRTY (FAT[1] 0x%08lx, boot sector flags 0x%02x) - not ejected cleanly from a "
                   "computer?\n", (unsigned long)fat1, nt_flags);
    }

    /* the books: the card's catalogue opened and its scan begun - the
       main loop walks it (delivery 46, catalog.c); the file to time is
       the biggest the scan sees */
    found = false;
    best_size = 0;
    catalog_open();
    return true;
}

/* Lets go of the card (taken out, swapped, or to be formatted). */
static void unmount_card(void) {
    catalog_close();                     /* before FatFs lets go */
    card_close();
    f_mount(NULL, "0:", 0);
    mounted_ok = false;
    found = false;
    best_size = 0;
}

/* Mounts the card and opens its catalogue (card.h). */
bool card_start(void) {
    sqlport_start();                     /* the catalogue's SQLite (delivery 46) */
    mount_card();
    return mounted_ok;
}

/* Takes the card's lock (card.h). */
void card_lock(void) {
    mutex_enter_blocking(&card_mx);
}

/* Gives the card's lock back (card.h). */
void card_unlock(void) {
    mutex_exit(&card_mx);
}

/* What is in the slot, in words (card.h). */
const char *card_state(void) {
    return slot_text;
}

/* A card is in the slot, usable or not (card.h). */
bool card_in_slot(void) {
    return slot != SLOT_EMPTY;
}

/* The card to be offered a format (card.h). */
unsigned card_offer(void) {
    return slot == SLOT_UNUSABLE ? offer : 0u;
}

/* The last change was a card put in (card.h). */
bool card_put_in(void) {
    return put_in;
}

/* THE SLOT WATCHED (delivery 39): the Presto has no card-detect line,
   so the card is asked - the driver's own test (sd_test_com: quick when
   the slot is empty, its MISO pulled up), and when mounted its volume's
   boot sector read again (a card swapped between two looks has another
   serial). Never while core 1 streams or a file is open (card.h). */
int card_watch(void) {
    if (streaming || file_open)
        return 0;
    if (slot == SLOT_MOUNTED) {
        if (disk_read(0, sector, fs.volbase, 1) == RES_OK &&
            le32(sector + (fs.fs_type == FS_FAT32 ? 0x43 : 0x27)) == volume_serial)
            return 0;                    /* the same card, still there */
        printf("card: taken out (or another put in)\n");
        uint32_t before = volume_serial;
        unmount_card();
        slot = SLOT_EMPTY;
        snprintf(slot_text, sizeof slot_text, "no card");
        card.state.m_Status |= STA_NOINIT;   /* the next card set up from the start */
        if (card.sd_test_com && card.sd_test_com(&card))
            mount_card();                /* another card there already */
        put_in = slot == SLOT_UNUSABLE || (slot == SLOT_MOUNTED && volume_serial != before);
        return 1;
    }
    bool there = card.sd_test_com && card.sd_test_com(&card);
    if (slot == SLOT_UNUSABLE) {
        if (there)
            return 0;                    /* the same unusable card: left alone */
        printf("card: taken out\n");
        slot = SLOT_EMPTY;
        put_in = false;
        snprintf(slot_text, sizeof slot_text, "no card");
        return 1;
    }
    if (!there) {
        start_tries = 0;                 /* nothing there: the next card tried afresh */
        return 0;                        /* still empty */
    }
    if (start_tries >= START_TRIES_MAX)
        return 0;                        /* a card that will not start: left until taken out */
    if (start_tries == 0)
        printf("card: put in\n");
    card.state.m_Status |= STA_NOINIT;   /* set up from the start each try */
    mount_card();
    if (slot == SLOT_EMPTY) {            /* it answered but would not start */
        start_tries++;
        if (start_tries >= START_TRIES_MAX)
            printf("card: it answers but will not start (%d tries) - take it out and put it in again\n",
                   START_TRIES_MAX);
        return 0;
    }
    start_tries = 0;
    put_in = true;
    return 1;
}

/* THE FORMAT'S WRITES WATCHED (delivery 41, the owner 2026-12-17
   14:53: build 40's format failed twice, 22.8 s each, the driver saying
   nothing - about 13 s of writing on every card, then a card that does
   not come back within even 10 s). The driver keeps one multi-block
   write open while the writes run on (ongoing_mlt_blk_wrt), and f_mkfs
   zeroes both FATs in one run - some 31 MB in one open CMD25 on 128 GB.
   While formatting, card.write_blocks (the driver's own function
   pointer, in our card struct) is this: the driver's write, then after
   every format_sync_sectors the driver's sync, which closes the run; each
   write timed, the progress said each 8 MB, and a refused write said
   with the driver's error, where and when.
   FOUND (the owner 15:03, build 41): every write went through - the
   FATs were all written in some 13 s - and the format failed at its
   last step: f_mkfs's create_partition asks the card's size
   (GET_SECTOR_COUNT), which the driver answers with a CMD9 (sd_spi_
   sectors) WITHOUT closing an open multi-block write first (its reads
   and writes do close it); the card does not answer, the size is 0, a
   disk error. With the run closed after every write (build 41's try
   2) it formatted. So delivery 42: closed after every write, always. */

/* The driver's block write, while format_write stands in its place. */
static block_dev_err_t (*driver_write)(sd_card_t *sd_card_p, const uint8_t *buffer, uint32_t sector,
                                       uint32_t count);
/* Sectors written by this format try. */
static uint32_t format_written;
/* Sectors since the run was last closed. */
static uint32_t format_run;
/* The run closed after this many sectors (0: never - the driver's way). */
static uint32_t format_sync_sectors;
/* The try's start, in us. */
static uint64_t format_t0;
/* The slowest write of the try, in us. */
static uint32_t format_slowest_us;

/* The driver's error in words. */
static const char *driver_error(block_dev_err_t e) {
    switch (e) {
    case SD_BLOCK_DEVICE_ERROR_NO_RESPONSE: return "no response";
    case SD_BLOCK_DEVICE_ERROR_WRITE: return "write not accepted";
    case SD_BLOCK_DEVICE_ERROR_CRC: return "CRC";
    case SD_BLOCK_DEVICE_ERROR_NO_INIT: return "not set up";
    case SD_BLOCK_DEVICE_ERROR_NO_DEVICE: return "no device";
    case SD_BLOCK_DEVICE_ERROR_WRITE_PROTECTED: return "write protected";
    case SD_BLOCK_DEVICE_ERROR_UNUSABLE: return "unusable";
    case SD_BLOCK_DEVICE_ERROR_PARAMETER: return "parameter";
    case SD_BLOCK_DEVICE_ERROR_ERASE: return "erase";
    default: return "other";
    }
}

/* card.write_blocks while formatting (above). */
static block_dev_err_t format_write(sd_card_t *sd_card_p, const uint8_t *buffer, uint32_t sector,
                                    uint32_t count) {
    uint64_t t = time_us_64();
    block_dev_err_t e = driver_write(sd_card_p, buffer, sector, count);
    uint32_t us = (uint32_t)(time_us_64() - t);
    double secs = (double)(time_us_64() - format_t0) / 1e6;
    if (e != SD_BLOCK_DEVICE_ERROR_NONE) {
        printf("card: format - %lu sector(s) at %lu refused: driver error %d (%s), %lu ms; "
               "%.1f MB written in %.1f s, the slowest write before %lu ms\n",
               (unsigned long)count, (unsigned long)sector, (int)e, driver_error(e), (unsigned long)(us / 1000u),
               (double)format_written / 2048.0, secs, (unsigned long)(format_slowest_us / 1000u));
        return e;
    }
    if (us > format_slowest_us)
        format_slowest_us = us;
    uint32_t before = format_written;
    format_written += count;
    format_run += count;
    if (format_written / 16384u != before / 16384u)   /* each 8 MB */
        printf("card: format - %.0f MB written, %.1f s, the slowest write %lu ms\n",
               (double)format_written / 2048.0, secs, (unsigned long)(format_slowest_us / 1000u));
    if (format_sync_sectors && format_run >= format_sync_sectors) {
        format_run = 0;
        e = sd_card_p->sync(sd_card_p);  /* the open multi-block write closed */
        if (e != SD_BLOCK_DEVICE_ERROR_NONE)
            printf("card: format - closing the run at %lu refused: driver error %d (%s)\n",
                   (unsigned long)sector, (int)e, driver_error(e));
    }
    return e;
}

/* THE CARD MADE FAT32 (delivery 39; CLAUDE.md: no exFAT, ever - an
   exFAT card "may be formatted FAT32 (asked first - it erases the
   card)"). One partition over the whole card, FAT32, 32 KB clusters (a
   book is a big file), two FATs as Windows makes them; then mounted.
   Core 0, blocking - on a 128 GB card some 30 MB of FAT written; the
   caller keeps the watchdog off meanwhile. Erases everything on the
   card. */
bool card_format(void) {
    if (streaming)
        return false;
    unsigned offered = card_offer();     /* before this: not asked again when it fails (delivery 123) */
    unmount_card();
    card.state.m_Status |= STA_NOINIT;   /* set up from the start */
    if (disk_initialize(0) & STA_NOINIT) {
        slot = SLOT_EMPTY;
        snprintf(slot_text, sizeof slot_text, "no card");
        printf("card: format - no card answers\n");
        return false;
    }
    /* 32 KB clusters from 8 GB up; below, FatFs's own choice (a small
       card with 32 KB clusters has too few for FAT32) */
    MKFS_PARM opt = {FM_FAT32, 2, 0, 0, card.state.sectors >= 16777216u ? 32768u : 0u};
    /* a card busy longer than the driver's 2 s after a block (delivery
       40: 128 GB cards tidying up after another file system may be) - the
       watchdog is off here, so the wait may be long */
    uint32_t wait_was = sd_timeouts.sd_command;
    sd_timeouts.sd_command = FORMAT_WAIT_MS;
    uint64_t t0 = time_us_64();
    FRESULT r = FR_DISK_ERR;
    driver_write = card.write_blocks;    /* the format's writes watched (above) */
    card.write_blocks = format_write;
    for (int attempt = 1; attempt <= 2 && r != FR_OK; attempt++) {
        /* every write's run closed (delivery 42: the driver asks the
           card's size with no open write closed first - above) */
        format_sync_sectors = 1u;
        format_written = format_run = format_slowest_us = 0;
        format_t0 = time_us_64();
        printf("card: format try %d\n", attempt);
        part_windows_drop(NULL);         /* chunk[] whole */
        r = f_mkfs("0:", &opt, chunk, sizeof chunk);   /* chunk: core 0's, free */
        if (r == FR_OK)
            card.sync(&card);            /* the last run closed */
        if (r != FR_OK) {
            printf("card: format try %d failed after %.1f s (FatFs %d%s)\n", attempt,
                   (double)(time_us_64() - t0) / 1e6, r, r == FR_DISK_ERR ? ": the card refused a read or write" : "");
            card.state.m_Status |= STA_NOINIT;   /* set up again for the next try */
            disk_initialize(0);
        }
    }
    card.write_blocks = driver_write;
    sd_timeouts.sd_command = wait_was;
    if (r != FR_OK) {
        if (disk_read(0, sector, 0, 1) == RES_OK)   /* what it left: its first sector */
            printf("card: after the failed format the first partition's type is 0x%02x (0x0c: FatFs's)\n",
                   sector[0x1BE + 4]);
        mount_card();
        offer = offered;
        return false;
    }
    printf("card: formatted FAT32 in %.1f s\n", (double)(time_us_64() - t0) / 1e6);
    return mount_card();
}

/* A file to time was found (card.h): the biggest the catalogue's last
   scan saw. */
bool card_ready(void) {
    if (!found && mounted_ok && catalog_largest(best_path, sizeof best_path, &best_size))
        found = best_size > 0;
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
    if (!card_ready())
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
    part_windows_drop(NULL);             /* chunk[] whole */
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

/* A book's part being read beside the stream (card.h). */
struct card_part {
    /* Its file. */
    FIL file;
    /* Its bytes: nothing is read from there on. */
    uint64_t size;
};

/* WHAT chunk[] HOLDS OF THE PARTS (delivery 93). Until then card_part_read read
   from the card just what was asked - and a sound is asked as its player
   acknowledges, two or three segments at a time, 2920 bytes that end in the
   middle of a sector: a card command or three for each.
   NOW A PART IS READ PART_WINDOW BYTES AT A TIME, whole sectors, into one of the
   pieces of chunk[], and given out of it until it is used up. No new memory:
   chunk[] is core 0's and was there.
   THAT ALONE CHANGED NOTHING (the Presto 2026-12-20 15:03, build 93: a sound
   alone at 0.63 - 0.67 MB/s, as before): it is not the commands, it is that
   core 0 reads the card AND sends, one after the other - the card gives some 2
   MB/s, so a MB of sound costs it half a second in which nothing is sent or
   acknowledged; the stream's card is read by core 1 meanwhile.
   SO A SOUND'S NEXT PIECES ARE READ AHEAD (card_part_ahead): by core 0 while it
   waited for acknowledgements in delivery 94, BY CORE 1 SINCE 96, as the
   stream's - core 0 only sends.
   NOTHING GOES ON BY ITSELF (the owner 14:40: "if reader goes to library stop -
   this was an issue before"): one piece is read when card_part_ahead asks for
   it, for the part it asks for, no further than it says; a part closed is
   forgotten, and what core 1 is reading for it is waited for and thrown away. A
   player that stops leaves three pieces, 24 KB, read for nothing at the most. */
#define PART_WINDOW 8192u
/* How many pieces. */
#define PART_WINDOWS (CARD_CHUNK / PART_WINDOW)

/* One piece. CORE 0'S: core 1 writes the bytes of the one piece it was asked to
   read, and nothing here. */
typedef struct {
    /* Whose bytes; NULL: nobody's. */
    const card_part_t *part;
    /* Where in its file they begin: a whole sector. */
    uint64_t at;
    /* How many: PART_WINDOW but at the file's end. */
    uint32_t len;
    /* When it was last read or given out of: a count that grows. */
    uint32_t used;
} part_window_t;

/* The pieces: piece i is chunk[i * PART_WINDOW] on. */
static part_window_t part_windows[PART_WINDOWS];
/* The count for "used". */
static uint32_t part_used;

/* THE ONE PIECE CORE 1 IS ASKED TO READ (delivery 96), and how far it is with
   it. All of it under ahead_mx; core 0 asks (IDLE to ASKED) and takes in (DONE
   to IDLE), core 1 reads (ASKED to READING to DONE). */
typedef enum {
    /* Nothing asked. */
    AHEAD_IDLE = 0,
    /* Asked, not begun: core 0 may take it back. */
    AHEAD_ASKED,
    /* Core 1 is reading: the part's file and the piece's bytes are its own
       until it is done - core 0 waits before it closes the part or takes
       chunk[]. */
    AHEAD_READING,
    /* Read: len says how it went. */
    AHEAD_DONE
} ahead_state_t;

/* As said. */
static struct {
    /* How far. */
    ahead_state_t state;
    /* Whose bytes, from where, into which piece. */
    card_part_t *part;
    /* As said. */
    uint64_t at;
    /* As said. */
    unsigned window;
    /* With DONE: how many bytes came, -1 when the card could not be read. */
    int len;
    /* Core 0 wants it no more (the part closed, chunk[] taken): thrown away
       when done. */
    bool drop;
    /* Pieces core 1 has read since the start, and how long it took, in us:
       for /log. */
    uint32_t reads;
    /* As said. */
    uint64_t us;
} ahead;
/* Its lock: both cores, for a few instructions each time. Never held with the
   card's. */
auto_init_mutex(ahead_mx);
/* WHOSE NEXT PIECES ARE WANTED, and how many beyond the one being given out
   (delivery 97): said by card_part_ahead, and asked of core 1 from then on
   EACH TIME card_part_read gives some of that part out - not once a round of
   the main loop, which left core 0 reading three pieces of five itself (the
   Presto, build 96, 2026-12-20 16:02: 1561 by core 1, 2370 by core 0). Still
   only as its bytes are taken: a player that stops is read for no more.
   Core 0's. */
static const card_part_t *ahead_wish;
/* As said. */
static unsigned ahead_wish_more;
/* CORE 0'S OWN COPY of what is asked and not taken in yet: the piece is kept
   out of every other use meanwhile. */
static bool ahead_out;
/* As said. */
static const card_part_t *ahead_out_part;
/* As said. */
static uint64_t ahead_out_at;
/* As said. */
static unsigned ahead_out_window;

/* Core 0: takes in what core 1 has read - the piece is the part's from then on
   (or nobody's: nothing came, or it is wanted no more). With now, what core 1
   has not begun is taken back and what it is reading is waited for (some 4 ms):
   nothing is asked of it after. */
static void ahead_take(bool now) {
    while (ahead_out) {
        mutex_enter_blocking(&ahead_mx);
        ahead_state_t state = ahead.state;
        if (state == AHEAD_ASKED && now)
            ahead.state = state = AHEAD_IDLE;
        if (state == AHEAD_DONE) {
            if (!ahead.drop && ahead.len > 0) {
                part_window_t *w = &part_windows[ahead.window];
                w->part = ahead.part;
                w->at = ahead.at;
                w->len = (uint32_t)ahead.len;
                w->used = ++part_used;
            }
            ahead.state = state = AHEAD_IDLE;
        }
        mutex_exit(&ahead_mx);
        if (state == AHEAD_IDLE)
            ahead_out = false;
        else if (!now)
            return;                      /* core 1 has it still */
        else
            tight_loop_contents();
    }
}

/* Forgets what chunk[] holds of part - of all parts when NULL: chunk[] is
   wanted whole (card_read, the fill, the format), or the part is closed and
   its address may be the next one's. What core 1 was asked to read of it is
   taken back, or waited for and thrown away. Core 0. */
static void part_windows_drop(const card_part_t *part) {
    if (!part || ahead_wish == part)
        ahead_wish = NULL;
    if (ahead_out && (!part || ahead_out_part == part)) {
        mutex_enter_blocking(&ahead_mx);
        ahead.drop = true;
        mutex_exit(&ahead_mx);
        ahead_take(true);
    }
    for (unsigned i = 0; i < PART_WINDOWS; i++)
        if (!part || part_windows[i].part == part)
            part_windows[i].part = NULL;
}

/* The piece that has the byte at offset of part; NULL: none. Core 0. */
static part_window_t *part_window_at(const card_part_t *part, uint64_t offset) {
    for (unsigned i = 0; i < PART_WINDOWS; i++) {
        part_window_t *x = &part_windows[i];
        if (x->part == part && offset >= x->at && offset < x->at + x->len)
            return x;
    }
    return NULL;
}

/* The piece to read more of part into: one that is nobody's, before one of
   part's own with nothing of from .. to in it (behind where it is sent, or
   left by a seek), before another part's used longest ago. Never one of
   part's own that has some of from .. to: that is still to be sent. Never the
   one core 1 is reading into. NULL: none (cannot be, of four). Core 0. */
static part_window_t *part_window_free(const card_part_t *part, uint64_t from, uint64_t to) {
    part_window_t *best = NULL;
    int best_rank = 3;
    for (unsigned i = 0; i < PART_WINDOWS; i++) {
        part_window_t *x = &part_windows[i];
        int rank = !x->part ? 0 : x->part != part ? 2 : 1;
        if (ahead_out && i == ahead_out_window)
            continue;
        if (rank == 1 && x->at < to && x->at + x->len > from)
            continue;
        if (rank < best_rank || (rank == best_rank && (int32_t)(x->used - best->used) < 0)) {
            best = x;
            best_rank = rank;
        }
    }
    return best;
}

/* Reads the PART_WINDOW bytes of part from at on - at a whole sector: one card
   command, no half sector at either end - to where to points. Returns how
   many came, -1 when the card could not be read. EITHER CORE: the card's lock
   is held around the seek and the read, so the two never move one file's
   place under one another. */
static int part_piece_read(card_part_t *part, uint64_t at, uint8_t *to) {
    UINT got = 0;
    card_lock();
    FRESULT r = FR_OK;
    if (f_tell(&part->file) != (FSIZE_t)at)
        r = f_lseek(&part->file, (FSIZE_t)at);
    if (r == FR_OK)
        r = f_read(&part->file, to, PART_WINDOW, &got);
    card_unlock();
    return r == FR_OK ? (int)got : -1;
}

/* CORE 1: reads the piece asked, if one is (card_core1_step). True when it
   read. */
static bool part_core1_step(void) {
    mutex_enter_blocking(&ahead_mx);
    bool asked = ahead.state == AHEAD_ASKED;
    card_part_t *part = ahead.part;
    uint64_t at = ahead.at;
    unsigned window = ahead.window;
    if (asked)
        ahead.state = AHEAD_READING;
    mutex_exit(&ahead_mx);
    if (!asked)
        return false;
    uint64_t t0 = time_us_64();
    int len = part_piece_read(part, at, chunk + (size_t)window * PART_WINDOW);
    mutex_enter_blocking(&ahead_mx);
    ahead.len = len;
    ahead.reads++;
    ahead.us += time_us_64() - t0;
    ahead.state = AHEAD_DONE;
    mutex_exit(&ahead_mx);
    return true;
}

/* Asks core 1 for the first piece of part that is not there, of the one with
   the byte at offset and more after it. True when it asked. Nothing while a
   piece is asked and not taken in: one at a time. Core 0. */
static bool part_ahead_ask(card_part_t *part, uint64_t offset, unsigned more) {
    if (ahead_out)
        return false;
    uint64_t at = offset & ~(uint64_t)511u, from = at;
    for (unsigned k = 0; k <= more && at < part->size; k++) {
        part_window_t *w = part_window_at(part, at);
        if (!w) {
            w = part_window_free(part, from, at + PART_WINDOW);
            if (!w)
                return false;
            w->part = NULL;              /* core 1's until it is taken in */
            ahead_out = true;
            ahead_out_part = part;
            ahead_out_at = at;
            ahead_out_window = (unsigned)(w - part_windows);
            mutex_enter_blocking(&ahead_mx);
            ahead.part = part;
            ahead.at = at;
            ahead.window = ahead_out_window;
            ahead.drop = false;
            ahead.state = AHEAD_ASKED;
            mutex_exit(&ahead_mx);
            __sev();                     /* an idle core 1 woken */
            return true;
        }
        if (k == 0)
            from = w->at;
        at = w->at + w->len;             /* the next one begins where this ends */
    }
    return false;
}

/* Opens a part (card.h). */
card_part_t *card_part_open(const char *path) {
    if (!mounted_ok)
        return NULL;
    card_part_t *p = malloc(sizeof *p);
    if (!p)
        return NULL;
    card_lock();                         /* core 1 may be streaming a book */
    FRESULT r = f_open(&p->file, path, FA_READ);
    card_unlock();
    if (r != FR_OK) {
        printf("card: %s not opened for its sound (FatFs %d)\n", path, r);
        free(p);
        return NULL;
    }
    p->size = (uint64_t)f_size(&p->file);
    part_windows_drop(p);                /* nothing of one that had this address */
    return p;
}

/* Reads a part (card.h): out of the piece of core 0's chunk[] that has it, read
   from the card when none has. */
int card_part_read(card_part_t *part, uint64_t offset, size_t want, const uint8_t **data) {
    if (want > CARD_PART_MAX)
        want = CARD_PART_MAX;
    if (offset >= part->size)
        return 0;                        /* the file's end */
    ahead_take(false);
    part_window_t *w = part_window_at(part, offset);
    if (!w && ahead_out && ahead_out_part == part && offset >= ahead_out_at && offset < ahead_out_at + PART_WINDOW) {
        ahead_take(true);                /* core 1 has it, or was about to: waited for, or read here */
        w = part_window_at(part, offset);
    }
    if (!w) {
        uint64_t at = offset & ~(uint64_t)511u;
        w = part_window_free(part, at, at + PART_WINDOW);
        if (!w)
            return -1;                   /* cannot be: its own are not all of the 8 KB asked */
        w->part = NULL;
        int got = part_piece_read(part, at, chunk + (size_t)(w - part_windows) * PART_WINDOW);
        if (got < 0)
            return -1;
        if (at + (uint64_t)got <= offset)
            return 0;
        w->part = part;
        w->at = at;
        w->len = (uint32_t)got;
    }
    w->used = ++part_used;
    if (part == ahead_wish)              /* its next pieces: asked as these are given out */
        (void)part_ahead_ask(part, offset, ahead_wish_more);
    uint64_t have = w->at + w->len - offset;
    *data = chunk + (size_t)(w - part_windows) * PART_WINDOW + (size_t)(offset - w->at);
    return (int)(want < have ? want : have);
}

/* Reads ahead (card.h): this part's next pieces are wanted from now on. */
bool card_part_ahead(card_part_t *part, uint64_t offset, unsigned more) {
    ahead_wish = part;
    ahead_wish_more = more < PART_WINDOWS - 1u ? more : PART_WINDOWS - 1u;
    ahead_take(false);
    return part_ahead_ask(part, offset, ahead_wish_more);
}

/* What core 1 has read ahead (card.h). */
void card_part_ahead_stats(uint32_t *reads, uint64_t *us) {
    mutex_enter_blocking(&ahead_mx);
    *reads = ahead.reads;
    *us = ahead.us;
    mutex_exit(&ahead_mx);
}

/* Closes a part (card.h). */
void card_part_close(card_part_t *part) {
    if (!part)
        return;
    part_windows_drop(part);
    card_lock();
    f_close(&part->file);                /* refused when its card is gone: nothing to do */
    card_unlock();
    free(part);
}

/* Starts a stream (card.h): the file opened here on core 0, then core 1
   woken to read ahead. */
bool card_stream_start(uint64_t total) {
    return card_stream_start_at(best_path, 0, total);
}

/* Starts a stream of the file at path from offset (card.h). */
bool card_stream_start_at(const char *path, uint64_t offset, uint64_t total) {
    if (file_open && !streaming) {       /* core 0's read has the file (delivery 51): not taken from it */
        printf("card: %s not streamed - the card's file is being read (/N/read)\n", path);
        return false;
    }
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
    bool read = part_core1_step();       /* a sound's piece first (delivery 96) */
    if (!streaming || stream_done)
        return read;
    if (filled - emptied >= CARD_SLOTS) {
        if (full_since == 0) {           /* a wait for the WiFi begins */
            full_since = time_us_64();
            stats.full_count = stats.full_count + 1u;
        }
        return read;
    }
    if (full_since != 0) {               /* room again */
        stats.full_us = stats.full_us + (time_us_64() - full_since);
        full_since = 0;
    }
    core1_reading = true;
    __dmb();
    if (!streaming) {                    /* stopped meanwhile */
        core1_reading = false;
        return read;
    }
    uint32_t slot = filled % CARD_SLOTS;
    UINT want = stream_left < CARD_SLOT_BYTES ? (UINT)stream_left : CARD_SLOT_BYTES;
    UINT got = 0;
    uint64_t t0 = time_us_64();
    card_lock();                         /* core 0's SQLite shares the card (delivery 46) */
    FRESULT r = want ? f_read(&file, slots[slot], want, &got) : FR_OK;
    card_unlock();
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

/* True while the card's one file is in use (card.h): a stream, the
   fill (delivery 43), or core 0's own read (/N/read - delivery 51: it
   was not counted, so a link book could start over it - the read's file
   closed under it, then one FIL read by both cores at once). */
bool card_stream_busy(void) {
    return streaming || filling || file_open;
}

/* A TEXT FILE WRITTEN WHOLE OR NOT AT ALL (delivery 51, the code
   review): card_write_text emptied the file and then wrote it, so a card
   pulled (or the power gone) between the two left it empty - for
   /picopanel-link.txt the panel's id and every pairing. Now the text is
   written to "<path>.new" and closed, then the old file is deleted and
   the new one given its name; a card pulled between those two last
   steps has only the .new, which card_read_text takes. A card with no
   room for the second copy is written the old way. */

/* Bytes of a text file's path with ".new" after it, the NUL included. */
#define TEXT_PATH 64

/* path with ".new" after it into out (TEXT_PATH bytes); false when it
   does not fit. */
static bool new_name(const char *path, char *out) {
    int n = snprintf(out, TEXT_PATH, "%s.new", path);
    return n > 0 && n < TEXT_PATH;
}

/* Writes text as the whole of the file at path, emptied first. */
static bool write_whole(const char *path, const char *text) {
    FIL f;
    UINT put = 0;
    size_t len = strlen(text);
    if (f_open(&f, path, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK)
        return false;
    FRESULT r = f_write(&f, text, (UINT)len, &put);
    FRESULT c = f_close(&f);
    return r == FR_OK && c == FR_OK && put == len;
}

/* THE PANEL'S OWN FILES DATED AFTERWARDS (delivery 57, the owner
   2026-12-18 09:14: "it's why DB is undated obviously"). 51 gave FatFs
   the time from NTP - but at a power-on the card is mounted and the
   catalogue made or brought up to date some seconds BEFORE the WiFi is
   joined and NTP answers, so what was written then had the date 0
   (Windows shows none), as had every file of a build before 51. Once
   the time is known, each file in the top folder whose name begins with
   OWN_PREFIX and whose date is 0 is given now's (f_utime: "modified"
   only - FatFs has no call for "created", which stays empty). A file
   SQLite has open is dated the same: f_utime writes the folder's entry,
   which an open file reads again when it is next written. */

/* What the names of the panel's own files begin with. */
#define OWN_PREFIX "picopanel-"

/* True when name begins with OWN_PREFIX, any case. */
static bool is_own(const char *name) {
    const char *p = OWN_PREFIX;
    for (; *p; p++, name++)
        if ((*name | 0x20) != *p)
            return false;
    return true;
}

/* Dates the panel's undated files (card.h; above). */
int card_date_files(void) {
    DIR dir;
    FILINFO info, when;
    DWORD now = get_fattime();           /* 0 until NTP has answered (main.c's card_clock_set) */
    if (!mounted_ok || streaming || now == 0)
        return -1;
    if (f_opendir(&dir, "/") != FR_OK)
        return 0;
    memset(&when, 0, sizeof when);
    when.fdate = (WORD)(now >> 16);
    when.ftime = (WORD)now;
    int dated = 0;
    while (f_readdir(&dir, &info) == FR_OK && info.fname[0]) {
        char path[TEXT_PATH];
        if ((info.fattrib & AM_DIR) || info.fdate != 0 || !is_own(info.fname))
            continue;
        int n = snprintf(path, sizeof path, "/%s", info.fname);
        if (n > 0 && n < (int)sizeof path && f_utime(path, &when) == FR_OK) {
            dated++;
            printf("card: %s had no date - dated now\n", path);
        }
    }
    f_closedir(&dir);
    return dated;
}

/* Reads one, "not there" told apart (card.h). */
int card_text_get(const char *path, char *buf, size_t cap) {
    FIL f;
    UINT got = 0;
    if (!mounted_ok || streaming || cap < 2)
        return -1;
    FRESULT o = f_open(&f, path, FA_READ);
    if (o != FR_OK)
        return o == FR_NO_FILE ? 0 : -1;
    FRESULT r = f_read(&f, buf, (UINT)(cap - 1), &got);
    bool whole = f_size(&f) == got;
    f_close(&f);
    buf[got] = '\0';
    return r == FR_OK && whole ? 1 : -1;
}

/* The card answers (card.h): its boot sector read from it, not from memory. */
bool card_answers(void) {
    return mounted_ok && !streaming && disk_read(0, sector, fs.volbase, 1) == RES_OK &&
           le32(sector + (fs.fs_type == FS_FAT32 ? 0x43 : 0x27)) == volume_serial;
}

/* Renames one (card.h). */
bool card_text_rename(const char *from, const char *to) {
    return mounted_ok && !streaming && f_rename(from, to) == FR_OK;
}

/* Writes one beside itself, then in its place (card.h). */
bool card_write_new(const char *path, const char *text) {
    char fresh[TEXT_PATH];
    if (!mounted_ok || streaming || !new_name(path, fresh))
        return false;
    if (!write_whole(fresh, text)) {     /* no room for a second copy: the old one untouched */
        f_unlink(fresh);
        return false;
    }
    FRESULT u = f_unlink(path);
    if (u != FR_OK && u != FR_NO_FILE) {
        f_unlink(fresh);
        return false;
    }
    /* from here on the .new is the only one: never deleted, taken by who reads next */
    return f_rename(fresh, path) == FR_OK;
}

/* Writes over a file with blanks and deletes it; true when it is not there
   after. One that cannot be written over is deleted all the same. */
static bool erase_file(const char *path) {
    static const char blanks[65] = "                                                                ";
    FIL f;
    FRESULT o = f_open(&f, path, FA_WRITE | FA_OPEN_EXISTING);
    if (o == FR_NO_FILE)
        return true;
    if (o == FR_OK) {
        UINT put = 1;
        for (FSIZE_t left = f_size(&f); left > 0 && put > 0; left -= put) {
            UINT want = left < sizeof blanks - 1 ? (UINT)left : (UINT)(sizeof blanks - 1);
            if (f_write(&f, blanks, want, &put) != FR_OK)
                break;
        }
        f_close(&f);
    }
    return f_unlink(path) == FR_OK;
}

/* Erases a text file and its .new (card.h) - the .new FIRST: with the file
   gone and the power cut before the .new is, the next read takes the .new. */
bool card_erase_text(const char *path) {
    char fresh[TEXT_PATH];
    if (!mounted_ok || streaming || !new_name(path, fresh))
        return false;
    card_lock();
    bool gone = erase_file(fresh) && erase_file(path);
    card_unlock();
    return gone;
}

/* The card is mounted (card.h). */
bool card_mounted(void) {
    return mounted_ok;
}

/* THE CARD FILLED (delivery 43, the owner 2026-12-17 15:16: "write the
   blank card with a max capacity file with some known semi-random
   content ... a fake card [returning] a sector that didn't actually
   exist ... must not be allowed"; checked on Windows by tools/
   verify_fill). FAT32 takes a file of 4 GB less one at most, so the
   fill is FILL0000.BIN, FILL0001.BIN, ... of FILL_FILE_BYTES each, the
   last cut where the card is full, and FILL.TXT with the run's seed;
   every 512-byte block its own (fill_pattern.h). Core 0, a chunk (32
   KB) each time round the main loop - the WiFi, /log and the watchdog
   go on. Stopped, it resumes from where its files end. */

/* The fill's file open. */
static FIL fill_file;
/* fill_file is open. */
static bool fill_open;
/* The run's seed. */
static uint64_t fill_seed;
/* The file being written (FILLnnnn.BIN). */
static uint32_t fill_index;
/* Bytes in it so far. */
static uint64_t fill_pos;
/* Bytes of the whole fill when this start began (a resumed fill's
   earlier part), and when the last progress line was said. */
static uint64_t fill_from, fill_said;
/* Bytes since the last f_sync. */
static uint64_t fill_unsynced;
/* When this start began, in us. */
static uint64_t fill_t0;
/* The data area's bytes - the most a fill can be. */
static uint64_t fill_room;

/* Bytes written between two f_syncs (the files' sizes kept on the card). */
#define FILL_SYNC_BYTES (256ull * 1024u * 1024u)
/* A progress line each this many bytes. */
#define FILL_SAY_BYTES (1024ull * 1024u * 1024u)
/* Fill files looked for at most. */
#define FILL_FILES_MAX 1000u

/* The fill's bytes so far, all files. */
static uint64_t fill_total(void) {
    return (uint64_t)fill_index * FILL_FILE_BYTES + fill_pos;
}

/* File n's name into out. */
static void fill_name(uint32_t n, char *out, size_t cap) {
    snprintf(out, cap, "/FILL%04lu.BIN", (unsigned long)n);
}

/* The fill in words for the screen (card.h). */
void card_fill_progress(char *line, size_t cap) {
    double secs = (double)(time_us_64() - fill_t0) / 1e6;
    double rate = secs > 0 ? (double)(fill_total() - fill_from) / secs / 1e6 : 0;
    snprintf(line, cap, "fill %.1f/%.0f GB %.2fMB/s", (double)fill_total() / 1e9, (double)fill_room / 1e9, rate);
}

/* Starts or resumes the fill (card.h). */
int card_fill_start(char *msg, size_t cap) {
    static char text[256];
    if (filling) {
        snprintf(msg, cap, "the fill is going - /log for its progress, /fill/stop to stop it");
        return -1;
    }
    if (!mounted_ok || streaming || file_open) {
        snprintf(msg, cap, "no FAT32 card mounted, or the card is in use");
        return -1;
    }
    fill_room = (uint64_t)(fs.n_fatent - 2u) * fs.csize * 512u;
    fill_index = 0;
    fill_pos = 0;
    if (card_text_get("/" FILL_MANIFEST, text, sizeof text) == 1) {   /* a fill begun before */
        const char *s = strstr(text, "seed ");
        if (!s || sscanf(s + 5, "%16llx", (unsigned long long *)&fill_seed) != 1) {
            snprintf(msg, cap, FILL_MANIFEST " has no seed - delete FILL* to begin again");
            return -1;
        }
        if (strstr(text, "complete")) {
            snprintf(msg, cap, "the card is full of the fill already - check it on the PC (verify_fill); "
                               "delete FILL* to fill again");
            return -1;
        }
        char name[24];
        FILINFO info;
        for (uint32_t n = 0; n < FILL_FILES_MAX; n++) {   /* the last file there */
            fill_name(n, name, sizeof name);
            if (f_stat(name, &info) != FR_OK)
                break;
            fill_index = n;
            fill_pos = (uint64_t)info.fsize / FILL_BLOCK * FILL_BLOCK;   /* a cut block dropped */
        }
        if (fill_pos >= FILL_FILE_BYTES) {
            fill_index++;
            fill_pos = 0;
        }
        printf("fill: resumed - seed %016llx, from file %lu at %llu bytes\n", (unsigned long long)fill_seed,
               (unsigned long)fill_index, (unsigned long long)fill_pos);
    } else {
        fill_seed = get_rand_64();
        snprintf(text, sizeof text, "PicoPanel card fill 1 (notes/spike.md 18)\nseed %016llx\nfile_bytes %llu\n"
                                    "block %u\n", (unsigned long long)fill_seed, (unsigned long long)FILL_FILE_BYTES,
                 FILL_BLOCK);
        if (!card_write_new("/" FILL_MANIFEST, text)) {
            snprintf(msg, cap, FILL_MANIFEST " could not be written");
            return -1;
        }
        printf("fill: begun - seed %016llx, %llu MB of room\n", (unsigned long long)fill_seed,
               (unsigned long long)(fill_room >> 20));
    }
    char name[24];
    fill_name(fill_index, name, sizeof name);
    FRESULT r = f_open(&fill_file, name, FA_WRITE | FA_OPEN_ALWAYS);
    if (r == FR_OK && (f_lseek(&fill_file, (FSIZE_t)fill_pos) != FR_OK || f_truncate(&fill_file) != FR_OK))
        r = FR_DISK_ERR;
    if (r != FR_OK) {
        snprintf(msg, cap, "%s could not be opened (FatFs %d)", name, r);
        return -1;
    }
    fill_open = true;
    filling = true;
    fill_from = fill_said = fill_total();
    fill_unsynced = 0;
    fill_t0 = time_us_64();
    snprintf(msg, cap, "filling the card from %.1f GB of about %.0f - about 2 MB/s; /log for progress, /fill/stop to stop",
             (double)fill_total() / 1e9, (double)fill_room / 1e9);
    return 0;
}

/* Ends the fill: the file closed, and FILL.TXT told when complete. */
static void fill_end(const char *why, bool complete) {
    if (fill_open)
        f_close(&fill_file);
    fill_open = false;
    filling = false;
    double secs = (double)(time_us_64() - fill_t0) / 1e6;
    printf("fill: %s at %llu bytes (%.1f GB, file %lu) - %.0f s this time, %.2f MB/s\n", why,
           (unsigned long long)fill_total(), (double)fill_total() / 1e9, (unsigned long)fill_index, secs,
           secs > 0 ? (double)(fill_total() - fill_from) / secs / 1e6 : 0.0);
    if (complete) {
        FIL f;
        UINT put = 0;
        char line[64];
        int n = snprintf(line, sizeof line, "complete %llu\n", (unsigned long long)fill_total());
        if (f_open(&f, "/" FILL_MANIFEST, FA_WRITE | FA_OPEN_APPEND) == FR_OK) {
            f_write(&f, line, (UINT)n, &put);
            f_close(&f);
        }
        printf("fill: COMPLETE - check it on the PC: verify_fill <the card's drive>\n");
    }
}

/* Stops the fill (card.h). */
void card_fill_stop(void) {
    if (filling)
        fill_end("stopped - /fill resumes", false);
}

/* The fill going (card.h). */
bool card_filling(void) {
    return filling;
}

/* One chunk of the fill (card.h). */
int card_fill_step(void) {
    if (!filling)
        return 0;
    if (!fill_open) {                    /* the next file */
        char name[24];
        fill_name(fill_index, name, sizeof name);
        FRESULT r = f_open(&fill_file, name, FA_WRITE | FA_CREATE_ALWAYS);
        if (r != FR_OK) {
            fill_end(r == FR_DENIED ? "ended - the card is full" : "STOPPED - a file could not be made", r == FR_DENIED);
            return 1;
        }
        fill_open = true;
    }
    uint64_t left = FILL_FILE_BYTES - fill_pos;
    UINT want = left < CARD_CHUNK ? (UINT)left : (UINT)CARD_CHUNK;
    uint64_t block = fill_total() / FILL_BLOCK;
    part_windows_drop(NULL);             /* chunk[] whole */
    for (UINT i = 0; i < want; i += FILL_BLOCK)
        fill_block(chunk + i, fill_seed, block + i / FILL_BLOCK, fill_index);
    UINT put = 0;
    FRESULT r = f_write(&fill_file, chunk, want, &put);
    if (r != FR_OK) {
        printf("fill: a write failed (FatFs %d)\n", r);
        fill_end("STOPPED - the card refused a write", false);
        return -1;
    }
    fill_pos += put;
    fill_unsynced += put;
    if (put < want) {                    /* no room left: the card is full */
        fill_end("ended - the card is full", true);
        return 1;
    }
    if (fill_pos >= FILL_FILE_BYTES) {   /* this file done: the next one */
        f_close(&fill_file);
        fill_open = false;
        fill_index++;
        fill_pos = 0;
        fill_unsynced = 0;
    } else if (fill_unsynced >= FILL_SYNC_BYTES) {
        f_sync(&fill_file);              /* the size kept on the card, for a resume */
        fill_unsynced = 0;
    }
    if (fill_total() - fill_said >= FILL_SAY_BYTES) {
        fill_said = fill_total();
        double secs = (double)(time_us_64() - fill_t0) / 1e6;
        double rate = secs > 0 ? (double)(fill_total() - fill_from) / secs : 0;
        double left_s = rate > 0 && fill_room > fill_total() ? (double)(fill_room - fill_total()) / rate : 0;
        printf("fill: %.1f of %.1f GB, %.2f MB/s, about %.1f h left\n", (double)fill_total() / 1e9,
               (double)fill_room / 1e9, rate / 1e6, left_s / 3600.0);
    }
    return 0;
}
