/* card_check.c - A FAT32 CARD CHECKED ON THE PC BY THE PANEL'S OWN CODE
   (PicoPanel/fatcheck.c, delivery 116), and NOTHING WRITTEN TO IT: the card is
   opened for reading alone, so Windows itself would refuse a write. NOT
   product code.

     card_check F:               the card in drive F (as administrator)
     card_check card.img         a card's image, with or without partitions

   Says the marks, what is wrong with which file, and what kind of thing each
   lost chain begins with - the kind only, never what is in it: it may be the
   link's keys. Exit code 0: nothing wrong; 1: something is; 2: not checked.

   Built (here, from Linux, for Windows), in tools/:
     x86_64-w64-mingw32-gcc -O2 -std=c11 -Wall -Wextra -static -o card_check.exe card_check.c ../PicoPanel/fatcheck.c */

#define __USE_MINGW_ANSI_STDIO 1   /* MinGW: C99's printf (%llu) */
#define _FILE_OFFSET_BITS 64       /* elsewhere: images past 2 GB */
#define _POSIX_C_SOURCE 200809L    /* elsewhere: fseeko under -std=c11 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

#include "../PicoPanel/fatcheck.h"

/* Sectors of the FAT read at a time. */
#define ROOM_SECTORS 2048u
/* Faults told in full; the rest only counted. */
#define TELL_MAX 50u

/* The card, or its image. */
typedef struct {
#ifdef _WIN32
    /* Opened for reading alone. */
    HANDLE h;
#else
    /* Opened for reading alone. */
    FILE *h;
#endif
    /* The sector its FAT32 volume starts at (a card's image has partitions). */
    uint32_t start;
    /* Faults told. */
    unsigned told;
    /* The step last shown, and its percentage. */
    int step, percent;
} card_t;

/* What is wrong, in words, by fatcheck_kind_t. */
static const char *const kinds[FATCHECK_KINDS] = {
    "shares clusters with something else, or runs in a circle",
    "its chain is broken",
    "shorter on the card than its size",
    "longer on the card than its size",
    "its folder entry is not right",
    "a folder too deep to look into",
};

/* Reads sectors of the volume (fatcheck.h's read). */
static bool card_read(void *ctx, uint32_t sector, void *buf, uint32_t count) {
    card_t *c = ctx;
    uint64_t at = ((uint64_t)c->start + sector) * FATCHECK_SECTOR;
#ifdef _WIN32
    LARGE_INTEGER to = {.QuadPart = (LONGLONG)at};
    DWORD got = 0;
    return SetFilePointerEx(c->h, to, NULL, FILE_BEGIN) && ReadFile(c->h, buf, count * FATCHECK_SECTOR, &got, NULL) &&
           got == count * FATCHECK_SECTOR;
#else
    return fseeko(c->h, (off_t)at, SEEK_SET) == 0 && fread(buf, FATCHECK_SECTOR, count, c->h) == count;
#endif
}

/* Shows how far it is, on the error output: not in a report sent to a file. */
static bool card_progress(void *ctx, int step, uint32_t done, uint32_t total) {
    static const char *const names[] = {"", "reading the FAT", "following files and folders", "looking for lost clusters"};
    card_t *c = ctx;
    int percent = total ? (int)((uint64_t)done * 100u / total) : 0;
    if (step == c->step && percent == c->percent)
        return true;
    c->step = step;
    c->percent = percent;
    fprintf(stderr, "\r%d of 3: %-28s %3d%%", step, names[step], percent);
    if (step == 3 && percent == 100)
        fprintf(stderr, "\r%60s\r", "");
    fflush(stderr);
    return true;
}

/* Tells a file's or folder's fault. */
static void card_fault(void *ctx, fatcheck_kind_t kind, const char *path, uint32_t have, uint32_t need) {
    card_t *c = ctx;
    if (c->told++ >= TELL_MAX)
        return;
    fprintf(stderr, "\r%60s\r", "");
    printf("  WRONG: %s - %s", path, kinds[kind]);
    if (kind == FATCHECK_SHORT || kind == FATCHECK_LONG)
        printf(" (%lu clusters, its size needs %lu)", (unsigned long)have, (unsigned long)need);
    printf("\n");
}

/* Opens the card or image named; false when it cannot be. */
static bool card_open(card_t *c, const char *name) {
#ifdef _WIN32
    char path[16];
    size_t n = strlen(name);
    if (isalpha((unsigned char)name[0]) && (n == 1 || (name[1] == ':' && (n == 2 || (n == 3 && name[2] == '\\'))))) {
        snprintf(path, sizeof path, "\\\\.\\%c:", name[0]);
        name = path;
    }
    c->h = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (c->h != INVALID_HANDLE_VALUE)
        return true;
    DWORD why = GetLastError();
    printf("Cannot open %s (Windows error %lu)%s\n", name, (unsigned long)why,
           why == ERROR_ACCESS_DENIED ? " - run this as administrator" : "");
    return false;
#else
    c->h = fopen(name, "rb");
    if (!c->h)
        printf("Cannot open %s\n", name);
    return c->h != NULL;
#endif
}

/* An image of a whole card begins with its partitions: finds the first FAT32
   one. A volume, or anything else, is left at sector 0. */
static void card_find_start(card_t *c, uint8_t *b) {
    if (!card_read(c, 0, b, 1) || b[510] != 0x55 || b[511] != 0xaa || memcmp(b + 82, "FAT32", 5) == 0)
        return;
    for (int i = 0; i < 4; i++) {
        const uint8_t *p = b + 446 + i * 16;
        if (p[4] == 0x0b || p[4] == 0x0c) {
            c->start = (uint32_t)p[8] | (uint32_t)p[9] << 8 | (uint32_t)p[10] << 16 | (uint32_t)p[11] << 24;
            return;
        }
    }
}

/* What a cluster beginning with these bytes looks like: the kind, no more. */
static const char *kind_of(const uint8_t *b) {
    static const uint8_t journal[8] = {0xd9, 0xd5, 0x05, 0xf9, 0x20, 0xa1, 0x63, 0xd7};
    bool same = true, text = true;
    for (unsigned i = 1; i < FATCHECK_SECTOR; i++)
        same = same && b[i] == b[0];
    if (same)
        return b[0] == 0 ? "zeros" : b[0] == 0xff ? "all FF (never written)" : "one byte repeated";
    if (memcmp(b, "SQLite format 3", 16) == 0)
        return "the start of a SQLite database (the panel's catalogue is one)";
    if (memcmp(b, journal, 8) == 0)
        return "the start of a SQLite journal (the panel's catalogue makes them)";
    if (memcmp(b, "PK\3\4", 4) == 0)
        return "the start of a zip or .epub";
    if (memcmp(b + 4, "ftyp", 4) == 0)
        return "the start of an .m4b or .m4a";
    if (memcmp(b, "ID3", 3) == 0)
        return "the start of an .mp3";
    if (memcmp(b, ".          ", 11) == 0 && memcmp(b + 32, "..         ", 11) == 0)
        return "a folder";
    for (unsigned i = 0; i < 64; i++)
        text = text && ((b[i] >= 0x20 && b[i] < 0x7f) || b[i] == '\r' || b[i] == '\n' || b[i] == '\t');
    return text ? "text" : "data of no kind known here";
}

/* Tells the lost chains, each by its first cluster and what that looks like. */
static void tell_lost(card_t *c, const fatcheck_found_t *f, uint8_t *b) {
    uint32_t have = f->lost < FATCHECK_LOST ? f->lost : FATCHECK_LOST;
    for (uint32_t i = 0; i < have; i++) {
        bool first = true;
        for (uint32_t j = 0; j < have; j++)
            first = first && f->lost_list[j].next != f->lost_list[i].cluster;
        if (!first)
            continue;
        uint32_t length = 0, at = f->lost_list[i].cluster;
        for (uint32_t j = 0; j < have && length < have; j++)      /* in order nearly always; else again */
            if (f->lost_list[j].cluster == at) {
                length++;
                at = f->lost_list[j].next;
                j = UINT32_MAX;
            }
        printf("    from cluster %lu, %lu long: ", (unsigned long)f->lost_list[i].cluster, (unsigned long)length);
        if (card_read(c, f->data_sector + (f->lost_list[i].cluster - 2u) * f->cluster_sectors, b, 1))
            printf("%s\n", kind_of(b));
        else
            printf("could not be read\n");
    }
    if (f->lost > have)
        printf("    (the first %lu clusters only)\n", (unsigned long)have);
}

/* The check's memory: too big for a stack. */
static fatcheck_work_t work;
/* What it found. */
static fatcheck_found_t found;

int main(int argc, char **argv) {
    if (argc != 2) {
        printf("card_check F:         checks the FAT32 card in drive F, and writes nothing to it\n"
               "card_check card.img   checks a card's image\n");
        return 2;
    }
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    card_t card = {.percent = -1};
    if (!card_open(&card, argv[1]))
        return 2;
    /* a bit for each cluster FAT32 can have: 32 MB, touched only as needed */
    size_t map_bytes = (size_t)1 << 25;
    fatcheck_ask_t ask = {.read = card_read, .progress = card_progress, .fault = card_fault, .ctx = &card,
                          .map = calloc(map_bytes, 1), .map_bytes = map_bytes,
                          .room = malloc(ROOM_SECTORS * FATCHECK_SECTOR), .room_sectors = ROOM_SECTORS};
    if (!ask.map || !ask.room) {
        printf("No memory\n");
        return 2;
    }
    card_find_start(&card, ask.room);
    printf("card_check (PicoPanel's fatcheck): %s, opened for reading only\n", argv[1]);
    fatcheck_end_t end = fatcheck_run(&ask, &work, &found);
    const fatcheck_found_t *f = &found;
    if (end == FATCHECK_NOT_FAT32) {
        printf("NOT CHECKED: this is not a FAT32 card\n");
        return 2;
    }
    if (end != FATCHECK_DONE) {
        fprintf(stderr, "\n");
        if (end == FATCHECK_READ_ERROR)
            printf("NOT CHECKED TO THE END: sector %lu could not be read\n", (unsigned long)f->bad_sector);
        else
            printf("NOT CHECKED TO THE END (%d)\n", (int)end);
        return 2;
    }
    if (card.told > TELL_MAX)
        printf("  ... and %u more\n", card.told - TELL_MAX);
    printf("Marks: %s (FAT[1] 0x%08lx: %s%s; boot sector 0x%02x: %s)\n",
           f->boot_dirty || f->fat_dirty || f->fat_error ? "DIRTY" : "clean", (unsigned long)f->fat1,
           f->fat_dirty ? "dirty" : "clean", f->fat_error ? ", A READ OR WRITE FAILED" : "", f->boot_flags,
           f->boot_dirty ? "dirty" : "clean");
    printf("Files: %lu, folders: %lu\n", (unsigned long)f->files, (unsigned long)f->folders);
    printf("Clusters: %lu of %lu sectors, %lu free, %lu marked bad\n", (unsigned long)f->clusters,
           (unsigned long)f->cluster_sectors, (unsigned long)f->free, (unsigned long)f->bad);
    if (f->hint_known && f->hint_free != f->free)
        printf("The card's own count of free clusters says %lu (a hint, no fault)\n", (unsigned long)f->hint_free);
    if (!f->compared)
        printf("The two FATs: not compared, the card uses one\n");
    else if (f->differ)
        printf("The two FATs: WRONG, %lu entries differ, the first at cluster %lu\n", (unsigned long)f->differ,
               (unsigned long)f->differ_first);
    else
        printf("The two FATs: the same\n");
    if (f->nonsense)
        printf("Entries in the FAT that mean nothing: %lu\n", (unsigned long)f->nonsense);
    for (int i = 0; i < FATCHECK_KINDS; i++)
        if (f->faults[i])
            printf("Files or folders, %s: %lu\n", kinds[i], (unsigned long)f->faults[i]);
    printf("Lost clusters: %lu in %lu chains (%llu KB)\n", (unsigned long)f->lost, (unsigned long)f->lost_chains,
           (unsigned long long)f->lost * f->cluster_sectors / 2u);
    if (f->lost)
        tell_lost(&card, f, ask.room);
    if (f->changed) {
        printf("NOT TO BE TRUSTED: something wrote to the card meanwhile - run it again\n");
        return 2;
    }
    bool right = fatcheck_right(end, f);
    printf("RESULT: %s\n", right ? "nothing wrong" : "SOMETHING IS WRONG - nothing was changed");
    return right ? 0 : 1;
}
