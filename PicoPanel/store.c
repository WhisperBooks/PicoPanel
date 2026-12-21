/* store.c - what the board keeps in its own flash (store.h). NOT product
   code. */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "store.h"
#include "sha256.h"

/* Bytes of a flash sector: what is erased at once. */
#define SECTOR_BYTES 4096u
/* Bytes written to a sector: whole pages of 256. */
#define IMAGE_BYTES 1024u
/* The sectors used, in turn. */
#define SECTORS 2
/* The first word of an image. */
#define IMAGE_MAGIC 0x574E5050u
/* The layout's number: another layout is not read. */
#define IMAGE_VERSION 1u

/* What a sector holds. */
typedef struct {
    /* IMAGE_MAGIC. */
    uint32_t magic;
    /* IMAGE_VERSION. */
    uint32_t version;
    /* Counts the saves: the higher of the two sectors is the newer. */
    uint32_t seq;
    /* The networks, the one added last first. */
    store_net_t nets[STORE_NETS];
    /* The time zone's rule. */
    char zone[STORE_ZONE_LEN];
    /* SHA-256 of all before it: a save cut short is seen. */
    uint8_t sum[SHA256_BYTES];
} image_t;

/* The touch panel's calibration, BEHIND the image (delivery 80) so that the
   image is as it was: firmware from before reads its networks, and this reads
   theirs (zeros here: no calibration). */
typedef struct {
    /* TOUCH_MAGIC. */
    uint32_t magic;
    /* The numbers (touch.c). */
    int32_t map[STORE_TOUCH];
    /* 1: nothing else was ever kept in this board (store_emptied). */
    uint32_t alone;
    /* All before it added up, and TOUCH_MAGIC again. */
    uint32_t sum;
} touch_kept_t;

/* The first word of a calibration. */
#define TOUCH_MAGIC 0x48435554u

/* The screen's brightness, behind the calibration (delivery 87): firmware from
   before does not read it, and this reads what that wrote (zeros: none). */
typedef struct {
    /* BRIGHT_MAGIC. */
    uint32_t magic;
    /* 1 to 100. */
    uint32_t percent;
    /* 1: nothing of the owner's networks or zone was ever kept (store_emptied). */
    uint32_t alone;
    /* All before it added up. */
    uint32_t sum;
} bright_kept_t;

/* The first word of a brightness. */
#define BRIGHT_MAGIC 0x54475242u

/* How long the screen stays lit untouched, behind the brightness (delivery
   112), as that is behind the calibration: firmware from before does not read
   it and writes it back as it found it. */
typedef struct {
    /* BLANK_MAGIC. */
    uint32_t magic;
    /* Minutes, 0 to STORE_BLANK_MAX; 0: for ever. */
    uint32_t minutes;
    /* 1: nothing of the owner's networks or zone was ever kept (store_emptied). */
    uint32_t alone;
    /* All before it added up. */
    uint32_t sum;
} blank_kept_t;

/* The first word of one. */
#define BLANK_MAGIC 0x4B4E4C42u
/* What it is when none is kept, in minutes. */
#define BLANK_DEFAULT 2

/* An image as it is written: whole flash pages. */
typedef union {
    /* What is in them. */
    struct {
        /* The image. */
        image_t image;
        /* The calibration. */
        touch_kept_t touch;
        /* The brightness. */
        bright_kept_t bright;
        /* The screen's time. */
        blank_kept_t blank;
    };
    /* Its bytes, with the rest of the last page. */
    uint8_t bytes[IMAGE_BYTES];
} pages_t;

_Static_assert(offsetof(pages_t, blank) + sizeof(blank_kept_t) <= IMAGE_BYTES, "more than what is written");

/* What is in memory. */
static pages_t kept;
/* The sector it was read from or last written to (-1: none yet). */
static int sector_now = -1;

/* ---- the flash ------------------------------------------------------------ */

#ifdef STORE_ON_PC
/* The PC's test gives the two sectors itself. */
const uint8_t *flash_at(int sector);
/* ... and writes them. */
bool flash_put(int sector, const uint8_t *data);
#else

#include "pico.h"
#include "pico/flash.h"
#include "hardware/flash.h"
#include "hardware/regs/addressmap.h"

/* Where the first of the two sectors is: the third from the end. */
#define STORE_OFFSET (PICO_FLASH_SIZE_BYTES - 3u * SECTOR_BYTES)
/* How long core 1 may take to stand still, in ms. */
#define STILL_MS 1000u

/* The program's end in flash (the linker's). */
extern char __flash_binary_end;

/* A sector's bytes, read from the flash itself: at XIP_BASE is the running
   firmware's copy and no more, once there are two (update.h, delivery 85). */
static const uint8_t *flash_at(int sector) {
    return (const uint8_t *)(XIP_NOCACHE_NOALLOC_NOTRANSLATE_BASE + STORE_OFFSET + (uint32_t)sector * SECTOR_BYTES);
}

/* What write_sector is to do. */
typedef struct {
    /* Where in flash. */
    uint32_t offset;
    /* IMAGE_BYTES to write - in SRAM: flash and PSRAM are away. */
    const uint8_t *data;
} write_t;

/* Erases a sector and writes it, with core 1 still and core 0's interrupts
   off (flash_safe_execute). */
static void write_sector(void *arg) {
    const write_t *w = arg;
    flash_range_erase(w->offset, SECTOR_BYTES);
    flash_range_program(w->offset, w->data, IMAGE_BYTES);
}

/* Writes a sector and reads it back. */
static bool flash_put(int sector, const uint8_t *data) {
    write_t w = {STORE_OFFSET + (uint32_t)sector * SECTOR_BYTES, data};
    if ((uint32_t)&__flash_binary_end - XIP_BASE > STORE_OFFSET) {
        printf("store: the program reaches into what the board keeps - not written\n");
        return false;
    }
    int rc = flash_safe_execute(write_sector, &w, STILL_MS);
    if (rc != PICO_OK) {
        printf("store: core 1 did not stand still (%d) - not written\n", rc);
        return false;
    }
    return memcmp(flash_at(sector), data, IMAGE_BYTES) == 0;
}
#endif

/* ---- the image ------------------------------------------------------------ */

/* An image's checksum into sum. */
static void image_sum(const image_t *im, uint8_t sum[SHA256_BYTES]) {
    sha256_t s;
    sha256_init(&s);
    sha256_add(&s, im, offsetof(image_t, sum));
    sha256_end(&s, sum);
}

/* Whether a sector holds a whole image of this layout. */
static bool image_good(const image_t *im) {
    if (im->magic != IMAGE_MAGIC || im->version != IMAGE_VERSION)
        return false;
    uint8_t sum[SHA256_BYTES];
    image_sum(im, sum);
    return memcmp(sum, im->sum, sizeof sum) == 0;
}

/* Reads what is kept (store.h). */
void store_load(void) {
    sector_now = -1;
    uint32_t best = 0;
    for (int s = 0; s < SECTORS; s++) {
        const image_t *im = (const image_t *)flash_at(s);
        if (image_good(im) && (sector_now < 0 || (int32_t)(im->seq - best) > 0)) {
            sector_now = s;
            best = im->seq;
        }
    }
    memset(&kept, 0, sizeof kept);
    if (sector_now >= 0)
        memcpy(&kept, flash_at(sector_now), sizeof kept);
    /* closed whatever was written: the checksum says it is what was meant */
    for (int i = 0; i < STORE_NETS; i++) {
        kept.image.nets[i].ssid[STORE_SSID_LEN - 1] = '\0';
        kept.image.nets[i].pass[STORE_PASS_LEN - 1] = '\0';
    }
    kept.image.zone[STORE_ZONE_LEN - 1] = '\0';
}

/* Writes it (store.h). */
bool store_save(bool wipe) {
    for (int n = 0; n < (wipe ? SECTORS : 1); n++) {
        int to = sector_now == 0 ? 1 : 0;
        kept.image.magic = IMAGE_MAGIC;
        kept.image.version = IMAGE_VERSION;
        kept.image.seq++;
        image_sum(&kept.image, kept.image.sum);
        if (!flash_put(to, kept.bytes))
            return false;
        sector_now = to;
    }
    return true;
}

/* ---- the calibration ------------------------------------------------------- */

/* A calibration's sum. */
static uint32_t touch_sum(void) {
    uint32_t sum = TOUCH_MAGIC + kept.touch.alone;
    for (int i = 0; i < STORE_TOUCH; i++)
        sum += (uint32_t)kept.touch.map[i];
    return sum;
}

/* A calibration is kept. */
static bool touch_good(void) {
    return kept.touch.magic == TOUCH_MAGIC && kept.touch.sum == touch_sum();
}

/* A brightness's sum. */
static uint32_t bright_sum(void) {
    return BRIGHT_MAGIC + kept.bright.percent + kept.bright.alone;
}

/* A brightness is kept. */
static bool bright_good(void) {
    return kept.bright.magic == BRIGHT_MAGIC && kept.bright.sum == bright_sum() && kept.bright.percent >= 1 &&
           kept.bright.percent <= 100;
}

/* The screen's time: its sum. */
static uint32_t blank_sum(void) {
    return BLANK_MAGIC + kept.blank.minutes + kept.blank.alone;
}

/* One is kept. */
static bool blank_good(void) {
    return kept.blank.magic == BLANK_MAGIC && kept.blank.sum == blank_sum() && kept.blank.minutes <= STORE_BLANK_MAX;
}

/* Nothing but a calibration, a brightness or the screen's time was ever kept
   in this board. */
static bool alone(void) {
    return store_count() == 0 && (sector_now < 0 || (touch_good() && kept.touch.alone) ||
                                  (bright_good() && kept.bright.alone) || (blank_good() && kept.blank.alone));
}

/* Something of the owner's is kept, or was and is taken out: the board is no
   longer one with a calibration, a brightness or the screen's time alone. */
static void not_alone(void) {
    if (touch_good() && kept.touch.alone) {
        kept.touch.alone = 0;
        kept.touch.sum = touch_sum();
    }
    if (bright_good() && kept.bright.alone) {
        kept.bright.alone = 0;
        kept.bright.sum = bright_sum();
    }
    if (blank_good() && kept.blank.alone) {
        kept.blank.alone = 0;
        kept.blank.sum = blank_sum();
    }
}

/* The calibration (store.h). */
bool store_touch(int32_t map[STORE_TOUCH]) {
    if (!touch_good())
        return false;
    memcpy(map, kept.touch.map, sizeof kept.touch.map);
    return true;
}

/* Sets it (store.h). */
void store_set_touch(const int32_t map[STORE_TOUCH]) {
    bool was = alone();
    memcpy(kept.touch.map, map, sizeof kept.touch.map);
    kept.touch.magic = TOUCH_MAGIC;
    kept.touch.alone = was;
    kept.touch.sum = touch_sum();
}

/* Takes it out (store.h). */
void store_no_touch(void) {
    memset(&kept.touch, 0, sizeof kept.touch);
}

/* ---- the brightness ------------------------------------------------------- */

/* How bright (store.h). */
int store_bright(void) {
    return bright_good() ? (int)kept.bright.percent : 100;
}

/* Sets it (store.h). */
void store_set_bright(int percent) {
    bool was = alone();
    kept.bright.magic = BRIGHT_MAGIC;
    kept.bright.percent = (uint32_t)percent;
    kept.bright.alone = was;
    kept.bright.sum = bright_sum();
}

/* ---- the screen's time ----------------------------------------------------- */

/* How long it stays lit (store.h). */
int store_blank(void) {
    return blank_good() ? (int)kept.blank.minutes : BLANK_DEFAULT;
}

/* Sets it (store.h). */
void store_set_blank(int minutes) {
    bool was = alone();
    kept.blank.magic = BLANK_MAGIC;
    kept.blank.minutes = (uint32_t)(minutes < 0 ? 0 : minutes > STORE_BLANK_MAX ? STORE_BLANK_MAX : minutes);
    kept.blank.alone = was;
    kept.blank.sum = blank_sum();
}

/* ---- the networks and the zone -------------------------------------------- */

/* How many are kept (store.h): they stand without gaps. */
int store_count(void) {
    int n = 0;
    while (n < STORE_NETS && kept.image.nets[n].ssid[0])
        n++;
    return n;
}

/* Emptied (store.h): an image is there, and no network in it. */
bool store_emptied(void) {
    return sector_now >= 0 && store_count() == 0 && !alone();
}

/* Everything out, in memory (store.h); the count of saves goes on, so that
   the sector written next is the newer. */
void store_clear(void) {
    not_alone();
    memset(&kept.bright, 0, sizeof kept.bright);
    memset(&kept.blank, 0, sizeof kept.blank);
    memset(kept.image.nets, 0, sizeof kept.image.nets);
    memset(kept.image.zone, 0, sizeof kept.image.zone);
}

/* Network i (store.h). */
const store_net_t *store_net(int i) {
    return &kept.image.nets[i];
}

/* Takes a network out (store.h). */
bool store_forget(const char *ssid) {
    store_net_t *nets = kept.image.nets;
    int n = store_count();
    for (int i = 0; i < n; i++) {
        if (strcmp(nets[i].ssid, ssid) != 0)
            continue;
        memmove(&nets[i], &nets[i + 1], (size_t)(STORE_NETS - 1 - i) * sizeof nets[0]);
        memset(&nets[STORE_NETS - 1], 0, sizeof nets[0]);
        return true;
    }
    return false;
}

/* Adds a network at the front (store.h). */
void store_add(const char *ssid, const char *pass, bool typed) {
    store_net_t net;                     /* first: ssid may be one of those moved */
    memset(&net, 0, sizeof net);
    snprintf(net.ssid, sizeof net.ssid, "%s", ssid);
    snprintf(net.pass, sizeof net.pass, "%s", pass);
    net.typed = typed ? 1 : 0;
    if (!net.ssid[0])
        return;
    not_alone();
    store_forget(net.ssid);
    memmove(&kept.image.nets[1], &kept.image.nets[0], (STORE_NETS - 1) * sizeof net);
    kept.image.nets[0] = net;
}

/* The zone's rule (store.h). */
const char *store_zone(void) {
    return kept.image.zone;
}

/* Sets it (store.h). */
void store_set_zone(const char *rule) {
    if (strlen(rule) >= STORE_ZONE_LEN)
        return;
    memset(kept.image.zone, 0, sizeof kept.image.zone);
    strcpy(kept.image.zone, rule);
}
