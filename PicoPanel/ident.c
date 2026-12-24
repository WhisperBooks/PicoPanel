/* ident.c - who the panel is, in the board's flash (ident.h). NOT product
   code. */

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ident.h"
#include "sha256.h"

/* Bytes of a flash sector: what is erased at once. */
#define SECTOR_BYTES 4096u
/* Bytes of a flash page: what is written at once. */
#define PAGE_BYTES 256u
/* The sectors used, in turn. */
#define SECTORS 2
/* The first word of an image. */
#define IMAGE_MAGIC 0x544E4449u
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
    /* Who. */
    ident_t who;
    /* SHA-256 of all before it: a save cut short is seen. */
    uint8_t sum[SHA256_BYTES];
} image_t;

/* Bytes written: whole pages. */
#define IMAGE_BYTES ((sizeof(image_t) + PAGE_BYTES - 1u) / PAGE_BYTES * PAGE_BYTES)

_Static_assert(IMAGE_BYTES <= SECTOR_BYTES, "more than a sector");

/* ---- the flash ------------------------------------------------------------ */

#ifdef IDENT_ON_PC
/* The PC's test gives the two sectors itself. */
const uint8_t *ident_flash_at(int sector);
/* ... and erases, then (data) writes n bytes of them. */
bool ident_flash_put(int sector, const uint8_t *data, size_t n);
#else

#include "pico.h"
#include "pico/flash.h"
#include "hardware/flash.h"
#include "hardware/regs/addressmap.h"

/* Where the first of the two is: the fifth from the end, below store.c's two
   and the very last, which a .uf2 writes. */
#define IDENT_OFFSET (PICO_FLASH_SIZE_BYTES - 5u * SECTOR_BYTES)
/* How long core 1 may take to stand still, in ms. */
#define STILL_MS 1000u

/* The program's end in flash (the linker's). */
extern char __flash_binary_end;

/* A sector's bytes, read from the flash itself (store.c's flash_at). */
static const uint8_t *ident_flash_at(int sector) {
    return (const uint8_t *)(XIP_NOCACHE_NOALLOC_NOTRANSLATE_BASE + IDENT_OFFSET + (uint32_t)sector * SECTOR_BYTES);
}

/* What write_sector is to do. */
typedef struct {
    /* Where in flash. */
    uint32_t offset;
    /* What to write - in SRAM: flash and PSRAM are away; NULL: erased only. */
    const uint8_t *data;
    /* Its bytes: whole pages. */
    size_t n;
} write_t;

/* Erases a sector and writes it, core 1 still and core 0's interrupts off. */
static void write_sector(void *arg) {
    const write_t *w = arg;
    flash_range_erase(w->offset, SECTOR_BYTES);
    if (w->data)
        flash_range_program(w->offset, w->data, w->n);
}

/* Erases a sector, writes data when there is any, and reads it back. */
static bool ident_flash_put(int sector, const uint8_t *data, size_t n) {
    write_t w = {IDENT_OFFSET + (uint32_t)sector * SECTOR_BYTES, data, n};
    if ((uint32_t)&__flash_binary_end - XIP_BASE > IDENT_OFFSET) {
        printf("ident: the program reaches into what the board keeps - not written\n");
        return false;
    }
    int rc = flash_safe_execute(write_sector, &w, STILL_MS);
    if (rc != PICO_OK) {
        printf("ident: core 1 did not stand still (%d) - not written\n", rc);
        return false;
    }
    const uint8_t *is = ident_flash_at(sector);
    if (data)
        return memcmp(is, data, n) == 0;
    for (size_t i = 0; i < SECTOR_BYTES; i++)
        if (is[i] != 0xFF)
            return false;
    return true;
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

/* Whether a sector holds a whole image of this layout, its texts closed. */
static bool image_good(const image_t *im) {
    if (im->magic != IMAGE_MAGIC || im->version != IMAGE_VERSION || im->who.count > IDENT_PAIRS)
        return false;
    uint8_t sum[SHA256_BYTES];
    image_sum(im, sum);
    if (memcmp(sum, im->sum, sizeof sum) != 0)
        return false;
    if (im->who.id[IDENT_ID_LEN - 1] || im->who.nick[IDENT_NICK_LEN - 1])
        return false;
    for (uint32_t i = 0; i < im->who.count; i++) {
        const ident_pair_t *p = &im->who.pairs[i];
        if (p->id[IDENT_ID_LEN - 1] || p->token[IDENT_TOKEN_LEN - 1] || p->name[IDENT_NAME_LEN - 1])
            return false;
    }
    return true;
}

/* The sector with the newer whole image; -1 when there is none. */
static int newest(void) {
    int at = -1;
    uint32_t best = 0;
    for (int s = 0; s < SECTORS; s++) {
        const image_t *im = (const image_t *)ident_flash_at(s);
        if (image_good(im) && (at < 0 || (int32_t)(im->seq - best) > 0)) {
            at = s;
            best = im->seq;
        }
    }
    return at;
}

/* What is kept (ident.h). */
const ident_t *ident_kept(void) {
    int at = newest();
    return at < 0 ? NULL : &((const image_t *)ident_flash_at(at))->who;
}

/* Writes it (ident.h). */
bool ident_save(const ident_t *who) {
    int at = newest();
    uint8_t *page = calloc(1, IMAGE_BYTES);   /* the heap: SRAM, as the write wants; not core 0's 4 KB stack */
    if (!page) {
        printf("ident: no memory to write from\n");
        return false;
    }
    image_t *im = (image_t *)page;
    im->magic = IMAGE_MAGIC;
    im->version = IMAGE_VERSION;
    im->seq = at < 0 ? 1u : ((const image_t *)ident_flash_at(at))->seq + 1u;
    im->who = *who;
    image_sum(im, im->sum);
    bool ok = ident_flash_put(at == 0 ? 1 : 0, page, IMAGE_BYTES);
    memset(page, 0, IMAGE_BYTES);        /* the tokens: not left in the heap */
    free(page);
    return ok;
}

/* Erases both (ident.h). */
bool ident_erase(void) {
    bool ok = true;
    for (int s = 0; s < SECTORS; s++)
        ok = ident_flash_put(s, NULL, 0) && ok;
    return ok;
}
