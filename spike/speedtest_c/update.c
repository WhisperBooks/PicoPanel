/* update.c - new firmware over the WiFi (update.h). NOT product code. */

#include <stdio.h>
#include <string.h>

#include "update.h"
#include "version.h"

/* Bytes of a flash sector: the least that is erased. */
#define SECTOR 4096u
/* Bytes of a flash block: erased at once, sooner than its sectors. */
#define BLOCK 65536u
/* Bytes of a flash page: the least that is written. */
#define PAGE 256u
/* Where copy A begins in flash: past the firmware a .uf2 puts at the start of
   a board with no table. */
#define COPY_A 0x400000u
/* Bytes of each copy's room. tools/partitions.json has the same: NEVER CHANGED
   - the table in a board is not written again. */
#define COPY_ROOM 0x300000u
/* Where copy B begins. */
#define COPY_B (COPY_A + COPY_ROOM)

/* The table: what "picotool partition create --singleton tools/partitions.json
   pt.bin" (2.3.1) makes, word for word. It ends in its own SHA-256, which the
   boot ROM checks. */
static const uint32_t table[] = {
    0xffffded3, 0x8200100a, 0xfc008000, 0xfcdfe400, 0xfc021001, 0x00000000, 0x00000000, 0x6369500b, 0x6e61506f,
    0x41206c65, 0xfd3fe700, 0xfc021003, 0x00000001, 0x00000000, 0x6369500b, 0x6e61506f, 0x42206c65, 0x00000248,
    0x00010000, 0x01000247, 0x00000015, 0x0000094b, 0xc0007155, 0xdef04fff, 0x34ce14fc, 0xccec8cf0, 0x58ddd542,
    0x0df5544e, 0x27fcef29, 0x7a02b456, 0x00001dff, 0x00000000, 0xab123579};

/* What every firmware from 85 on has once in its image, so that another can
   tell what it is. */
typedef struct {
    /* As mark's own below. */
    uint32_t magic[4];
    /* The board it is built for. */
    char board[40];
    /* Its build's number. */
    uint32_t build;
    /* The end of its image in flash. */
    const char *end;
} mark_t;

/* ---- the chip ------------------------------------------------------------- */

#ifdef UPDATE_ON_PC
/* The PC's test has a flash of its own. */
const uint8_t *flash_look(uint32_t at);
/* Where in flash the running copy begins. */
uint32_t flash_mine(void);
/* Erases or (data) writes n bytes. */
bool flash_do(uint32_t at, const uint8_t *data, uint32_t n);
/* The table written over the flash's start, and the restart. */
void flash_table(uint32_t *words, uint32_t start);
/* The restart into the copy at start. */
void flash_restart(uint32_t start);
/* The trial's time. */
void flash_trial(void);
/* The image's room. */
extern uint8_t room[UPDATE_MAX];
/* The running image. */
extern const uint8_t *my_image;
/* Its end. */
extern char __flash_binary_end;
#define PSRAM_HERE true
#else

#include "pico.h"
#include "pico/bootrom.h"
#include "boot/picoboot_constants.h"
#include "pico/flash.h"
#include "hardware/flash.h"
#include "hardware/psram.h"
#include "hardware/structs/qmi.h"
#include "hardware/watchdog.h"
#include "hardware/regs/addressmap.h"

_Static_assert(COPY_B + COPY_ROOM <= PICO_FLASH_SIZE_BYTES - 16u * SECTOR, "the copies reach what the board keeps");

/* How long core 1 may take to stand still, in ms. */
#define STILL_MS 1000u
/* The trial's start may take this long, in ms: after it main.c's own
   watchdog has the board. */
#define TRIAL_START_MS 16000u
/* The PSRAM is there. */
#define PSRAM_HERE psram_is_available()

/* The program's end in flash (the linker's). */
extern char __flash_binary_end;
/* The image as it comes in. */
static uint8_t room[UPDATE_MAX] __attribute__((section(".psram_uninitialised.update"), aligned(8)));
/* The running image: its own copy, wherever that is in flash. */
static const uint8_t *const my_image = (const uint8_t *)XIP_BASE;

/* The flash itself at an offset, past the cache and past the window the boot
   ROM has laid over the running copy. */
static const uint8_t *flash_look(uint32_t at) {
    return (const uint8_t *)(XIP_NOCACHE_NOALLOC_NOTRANSLATE_BASE + at);
}

/* Where in flash the running copy begins: the window's first sector. 0: no
   table, the firmware is at the flash's start. */
static uint32_t flash_mine(void) {
    return ((qmi_hw->atrans[0] & QMI_ATRANS0_BASE_BITS) >> QMI_ATRANS0_BASE_LSB) * SECTOR;
}

/* What part is to do. */
typedef struct {
    /* Where in flash. */
    uint32_t at;
    /* What to write, in SRAM; NULL: erase. */
    const uint8_t *data;
    /* Bytes. */
    uint32_t n;
} part_t;

/* Erases or writes, core 1 still and the interrupts off. */
static void part(void *arg) {
    const part_t *p = arg;
    if (p->data)
        flash_range_program(p->at, p->data, p->n);
    else
        flash_range_erase(p->at, p->n);
}

/* The same from outside. */
static bool flash_do(uint32_t at, const uint8_t *data, uint32_t n) {
    part_t p = {at, data, n};
    return flash_safe_execute(part, &p, STILL_MS) == PICO_OK;
}

/* Restarts into the copy at start, as the boot ROM does after a .uf2: that
   copy is taken, though it is on trial. */
static void flash_restart(uint32_t start) {
    rom_reboot(REBOOT2_FLAG_REBOOT_TYPE_FLASH_UPDATE | REBOOT2_FLAG_NO_RETURN_ON_SUCCESS, 1, XIP_BASE + start, 0);
}

/* What last is to do. */
typedef struct {
    /* A page with the table, in SRAM. */
    const uint32_t *words;
    /* The copy restarted into. */
    uint32_t start;
} last_t;

/* The first update's last step, IN SRAM: the table goes over the running
   firmware's own first sector, so nothing of it in flash may run after. */
static void __no_inline_not_in_flash_func(last)(void *arg) {
    const last_t *l = arg;
    for (int tries = 0; tries < 3; tries++) {
        flash_range_erase(0, SECTOR);
        flash_range_program(0, (const uint8_t *)l->words, PAGE);
        const volatile uint32_t *now = (const volatile uint32_t *)XIP_NOCACHE_NOALLOC_NOTRANSLATE_BASE;
        uint32_t i = 0;
        while (i < PAGE / 4u && now[i] == l->words[i])
            i++;
        if (i == PAGE / 4u)
            break;
    }
    rom_reboot_fn reboot = (rom_reboot_fn)rom_func_lookup_inline(ROM_FUNC_REBOOT);
    reboot(REBOOT2_FLAG_REBOOT_TYPE_FLASH_UPDATE | REBOOT2_FLAG_NO_RETURN_ON_SUCCESS, 1, XIP_BASE + l->start, 0);
    for (;;)
        tight_loop_contents();
}

/* The same from outside. Back only when core 1 did not stand still: nothing
   was written then. */
static void flash_table(uint32_t *words, uint32_t start) {
    last_t l = {words, start};
    flash_safe_execute(last, &l, STILL_MS);
}

/* The boot ROM gives a trial 16.7 s from the restart on: begun anew here. */
static void flash_trial(void) {
    watchdog_enable(TRIAL_START_MS, true);
}
#endif

/* ---- an image's header ------------------------------------------------------ */

/* This firmware's. */
static const mark_t mark __attribute__((used, aligned(4))) = {
    {0x6f636950u, 0x656e6150u, 0x7075206cu, 0xb5a3c41eu}, BOARD_NAME, PICOPANEL_BUILD, &__flash_binary_end};

/* The header's first word: a block of the boot ROM's. */
#define HEAD_MAGIC 0xffffded3u
/* Its second: an image, a word long; the flags are above. */
#define HEAD_IMAGE 0x0142u
/* Its third: a version, two words long (CMakeLists.txt asks for it). */
#define HEAD_VERSION 0x0248u
/* The trial's mark in the second word. */
#define HEAD_TRIAL 0x80000000u

/* Finds an image's header in its first sector: the index of its second word,
   the version two after; -1: none such. */
static int head_find(const uint32_t *w) {
    for (int i = 0; i < (int)(SECTOR / 4u) - 3; i++)
        if (w[i] == HEAD_MAGIC && (w[i + 1] & 0xFFFFu) == HEAD_IMAGE && (w[i + 2] & 0xFFFFu) == HEAD_VERSION)
            return i + 1;
    return -1;
}

/* An image's mark in its len bytes; NULL: none, or not whole. */
static const mark_t *mark_find(const uint8_t *image, uint32_t len) {
    const uint32_t *w = (const uint32_t *)(const void *)image;
    for (uint32_t i = 0; i + sizeof(mark_t) / 4u <= len / 4u; i++)
        if (w[i] == mark.magic[0] && memcmp(&w[i], mark.magic, sizeof mark.magic) == 0)
            return (const mark_t *)(const void *)&w[i];
    return NULL;
}

/* The running image's bytes. */
static uint32_t my_len(void) {
    return (uint32_t)(&__flash_binary_end - (const char *)my_image);
}

/* ---- what runs -------------------------------------------------------------- */

/* Where the running copy begins in flash; 0: no table yet. */
static uint32_t mine;
/* On trial. */
static bool trial;
/* The other copy's build; 0: none there. */
static uint32_t other_build;
/* The other copy was started once and did not stay. */
static bool other_failed;
/* The length of the image looked at last; 0: none good. */
static uint32_t checked;

/* A copy's letter. */
static char letter(uint32_t start) {
    return start == COPY_A ? 'A' : start == COPY_B ? 'B' : '?';
}

/* Looks at what runs (update.h). */
void update_start(void) {
    mine = flash_mine();
    int h = head_find((const uint32_t *)(const void *)my_image);
    trial = h >= 0 && (((const uint32_t *)(const void *)my_image)[h] & HEAD_TRIAL) != 0;
    if (trial)
        flash_trial();
    if (mine == COPY_A || mine == COPY_B) {
        const uint8_t *other = flash_look(mine == COPY_A ? COPY_B : COPY_A);
        h = head_find((const uint32_t *)(const void *)other);
        const mark_t *m = h >= 0 ? mark_find(other, UPDATE_MAX) : NULL;
        other_build = m ? m->build : 0;
        other_failed = m && (((const uint32_t *)(const void *)other)[h] & HEAD_TRIAL) != 0;
    }
}

/* On trial (update.h). */
bool update_trial(void) {
    return trial;
}

/* It stays (update.h): the mark is one bit, set, and flash is written from
   set to not set with nothing erased - cut short, the trial just goes on. */
bool update_confirm(void) {
    uint32_t page[PAGE / 4u];            /* on the stack: called from the main loop itself */
    const uint32_t *image = (const uint32_t *)(const void *)my_image;
    int h = head_find(image);
    if (!trial || h < 0)
        return !trial;
    uint32_t from = (uint32_t)h & ~(PAGE / 4u - 1u);
    memcpy(page, image + from, PAGE);
    page[(uint32_t)h - from] &= ~HEAD_TRIAL;
    if (!flash_do(mine + from * 4u, (const uint8_t *)page, PAGE) ||
        memcmp(flash_look(mine + from * 4u), page, PAGE) != 0)
        return false;
    trial = false;
    return true;
}

/* In words (update.h). */
void update_words(char *out, size_t cap) {
    int n = snprintf(out, cap, "build %d runs", PICOPANEL_BUILD);
    if (mine)
        n += snprintf(out + n, cap - (size_t)n, " from copy %c%s", letter(mine), trial ? ", ON TRIAL" : "");
    if (other_build && (size_t)n < cap)
        snprintf(out + n, cap - (size_t)n, "; the other copy is build %lu%s", (unsigned long)other_build,
                 other_failed ? ", tried and NOT kept" : "");
}

/* ---- a new one -------------------------------------------------------------- */

/* Why not (update.h). */
const char *update_refused(void) {
    if (!PSRAM_HERE)
        return "this board has no PSRAM to take it in";
    if (trial)
        return "this firmware is on trial itself - try again in half a minute";
    if (mine && mine != COPY_A && mine != COPY_B)
        return "the flash is divided in a way this firmware does not know";
    if (head_find((const uint32_t *)(const void *)my_image) < 0)
        return "this firmware's own header is not as it should be";
    return NULL;
}

/* The image's room (update.h). */
uint8_t *update_room(void) {
    checked = 0;
    return room;
}

/* Looks at it (update.h). */
const char *update_check(uint32_t len, int *build) {
    const uint32_t *w = (const uint32_t *)(const void *)room;
    checked = 0;
    if (len >= 4 && w[0] == 0x0A324655u)
        return "that is the .uf2 - send speedtest.bin, from the same folder";
    if (len < 2 * SECTOR || len > UPDATE_MAX || len % 4u)
        return "not a firmware of PicoPanel's";
    const mark_t *m = mark_find(room, len);
    if (head_find(w) < 0 || !m)
        return "not a firmware of PicoPanel's from 85 on";
    if (strncmp(m->board, mark.board, sizeof mark.board) != 0)
        return "that firmware is for ANOTHER BOARD";
    /* the end is an address, the image's start being where the running one's is */
    if ((uint32_t)(uintptr_t)m->end - (uint32_t)(uintptr_t)my_image != len)
        return "the file is not whole";
    *build = (int)m->build;
    checked = len;
    return NULL;
}

/* Writes len bytes of an image to the copy at to, its first sector LAST: a
   copy cut short has no header, and is none to the boot ROM. head: 0, or the
   header's version, the trial's mark put on too. */
static const char *copy_write(uint32_t to, const uint8_t *from, uint32_t len, uint32_t version, uint8_t *sram,
                              void (*tick)(void)) {
    uint32_t whole = (len + SECTOR - 1u) / SECTOR * SECTOR;
    for (uint32_t at = 0; at < whole; at += BLOCK) {
        tick();
        if (!flash_do(to + at, NULL, whole - at < BLOCK ? whole - at : BLOCK))
            return "core 1 did not stand still";
    }
    for (uint32_t at = whole; at > 0;) {
        at -= SECTOR;
        uint32_t n = len - at < SECTOR ? len - at : SECTOR;
        memset(sram, 0xFF, SECTOR);
        memcpy(sram, from + at, n);
        if (at == 0 && version) {
            uint32_t *w = (uint32_t *)(void *)sram;
            int h = head_find(w);
            if (h < 0)
                return "its header is gone";
            w[h] |= HEAD_TRIAL;
            w[h + 2] = version;
        }
        if (at % BLOCK == 0)
            tick();
        if (!flash_do(to + at, sram, SECTOR))
            return "core 1 did not stand still";
        if (memcmp(flash_look(to + at), sram, SECTOR) != 0)
            return "the flash did not take it";
    }
    return NULL;
}

/* Writes it and restarts (update.h). THE VERSION in the header is not the
   build's number but one more than the running copy's: the boot ROM starts
   the higher of the two, and an older build - or the same one - sent on
   purpose must stay too. */
const char *update_write(uint8_t *sram, void (*tick)(void)) {
    const uint32_t *me = (const uint32_t *)(const void *)my_image;
    int h = head_find(me);
    if (!checked || h < 0 || update_refused())
        return "nothing good to write";
    uint32_t version = me[h + 2] + 1u;
    uint32_t to = mine == COPY_B ? COPY_A : COPY_B;
    const char *why = NULL;
    other_build = 0;
    if (!mine)                           /* the first: what runs becomes copy A */
        why = copy_write(COPY_A, flash_look(0), my_len(), 0, sram, tick);
    if (!why)
        why = copy_write(to, room, checked, version, sram, tick);
    if (why)
        return why;
    if (!mine) {
        memset(sram, 0xFF, PAGE);
        memcpy(sram, table, sizeof table);
        flash_table((uint32_t *)(void *)sram, to);
    } else {
        flash_restart(to);
    }
    return "it did not restart";
}
