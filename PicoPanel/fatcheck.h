/* fatcheck.h - A FAT32 CARD CHECKED, NEVER WRITTEN TO (delivery 116; the
   owner 2026-12-21 21:45: "I'd like our own code to check the card before I
   change it in any way"). NOT product code.

   Our own, from Microsoft's FAT32 File System Specification 1.03. It knows
   nothing of FatFs, Windows or the panel: whoever calls it hands it a
   function that READS sectors, and there is none that writes. So the same
   file runs on the PC (tools/card_check.c) and, when "Eject Card" is made, in
   the firmware.

   THREE STEPS: the whole FAT read, its two copies held against each other;
   every folder and file from the top folder down, each one's chain followed
   and each cluster of it marked in a map of one bit a cluster (a cluster met
   twice is shared); the whole FAT again - what is in use there and not in the
   map belongs to nothing (lost).

   NOT LOOKED AT: what is in the files; two files of one name in a folder;
   dates; the boot sector's spare copy; pieces of a long name left without
   their file. */

#ifndef FATCHECK_H
#define FATCHECK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Bytes of a sector: the only size taken. */
#define FATCHECK_SECTOR 512u
/* Folders inside folders followed at most; deeper is said, not guessed. */
#define FATCHECK_DEPTH 48u
/* Bytes of a path told, its closing NUL included (longer is cut). */
#define FATCHECK_PATH 1024u
/* Lost clusters kept by number; the rest only counted. */
#define FATCHECK_LOST 64u

/* How a check ended. */
typedef enum {
    /* All three steps done: what was found is in the counts. */
    FATCHECK_DONE = 0,
    /* A sector could not be read (bad_sector says which). */
    FATCHECK_READ_ERROR,
    /* The first sector is not a FAT32 one of 512-byte sectors. */
    FATCHECK_NOT_FAT32,
    /* The map given is too small for this card (map_needed says the bytes). */
    FATCHECK_NO_ROOM,
    /* The caller's progress function said stop. */
    FATCHECK_STOPPED
} fatcheck_end_t;

/* What can be wrong with one file or folder. */
typedef enum {
    /* Its chain comes to a cluster already used by another, or by itself. */
    FATCHECK_SHARED = 0,
    /* Its chain comes to a free cluster, a bad one or a number that is none. */
    FATCHECK_BROKEN,
    /* Its chain has fewer clusters than its size needs. */
    FATCHECK_SHORT,
    /* Its chain has more clusters than its size needs. */
    FATCHECK_LONG,
    /* Its entry in the folder is not right (a folder's "." or "..", or size; a
       name none can have; the card's name out of its place). */
    FATCHECK_ENTRY,
    /* A folder deeper than FATCHECK_DEPTH: not looked into. */
    FATCHECK_DEEP,
    /* How many kinds there are. */
    FATCHECK_KINDS
} fatcheck_kind_t;

/* What the caller hands in. */
typedef struct {
    /* Reads count sectors from sector on (0: the volume's boot sector) into
       buf; false when it cannot. */
    bool (*read)(void *ctx, uint32_t sector, void *buf, uint32_t count);
    /* Told how far step (1 - 3) is, now and then; false stops the check. May
       be NULL. */
    bool (*progress)(void *ctx, int step, uint32_t done, uint32_t total);
    /* Told each fault of a file or folder as it is found; have and need are
       clusters, for FATCHECK_SHORT and FATCHECK_LONG. May be NULL. */
    void (*fault)(void *ctx, fatcheck_kind_t kind, const char *path, uint32_t have, uint32_t need);
    /* Given to all three. */
    void *ctx;
    /* The map: a bit a cluster. */
    uint8_t *map;
    /* Its bytes. */
    size_t map_bytes;
    /* Room to read the FAT in, 4-byte aligned. */
    uint8_t *room;
    /* Its sectors: 2 or more. */
    uint32_t room_sectors;
} fatcheck_ask_t;

/* A lost cluster. */
typedef struct {
    /* Its number. */
    uint32_t cluster;
    /* What the FAT says comes after it. */
    uint32_t next;
} fatcheck_lost_t;

/* What was found. */
typedef struct {
    /* The boot sector's own mark says dirty (byte 0x41, bit 0). */
    bool boot_dirty;
    /* FAT[1] says it was not closed properly (bit 27 is 0). */
    bool fat_dirty;
    /* FAT[1] says a read or write failed on it (bit 26 is 0). */
    bool fat_error;
    /* FAT[1] as it stands. */
    uint32_t fat1;
    /* The boot sector's byte 0x41. */
    uint8_t boot_flags;
    /* Sectors of a cluster. */
    uint32_t cluster_sectors;
    /* The sector cluster 2 starts at. */
    uint32_t data_sector;
    /* Clusters on the volume. */
    uint32_t clusters;
    /* Of them free, by the FAT. */
    uint32_t free;
    /* Of them marked bad: no fault, only out of use. */
    uint32_t bad;
    /* The FAT's copies compared (false: the card keeps one only). */
    bool compared;
    /* Entries that differ between the two copies. */
    uint32_t differ;
    /* The first cluster whose entry differs. */
    uint32_t differ_first;
    /* Entries whose value is no cluster, no end and no mark. */
    uint32_t nonsense;
    /* Files found. */
    uint32_t files;
    /* Folders found, the top one not counted. */
    uint32_t folders;
    /* Faults of files and folders, by kind. */
    uint32_t faults[FATCHECK_KINDS];
    /* Clusters in use that belong to nothing. */
    uint32_t lost;
    /* The chains they make. */
    uint32_t lost_chains;
    /* The first FATCHECK_LOST of them, in order. */
    fatcheck_lost_t lost_list[FATCHECK_LOST];
    /* The card's own count of free clusters is there (FSInfo), ... */
    bool hint_known;
    /* ... and is this. A wrong one is no fault: it is a hint, by the
       specification, and is not in fatcheck_right. */
    uint32_t hint_free;
    /* The FAT was not the same in step 3 as in step 1: something wrote to the
       card meanwhile, and nothing found is to be trusted. */
    bool changed;
    /* The sector that could not be read (FATCHECK_READ_ERROR). */
    uint32_t bad_sector;
    /* The map's bytes this card needs (FATCHECK_NO_ROOM). */
    size_t map_needed;
} fatcheck_found_t;

/* A folder being looked through. */
typedef struct {
    /* Its first cluster. */
    uint32_t first;
    /* The cluster being read. */
    uint32_t cluster;
    /* Clusters of it still to read, this one counted. */
    uint32_t left;
    /* The next entry in this cluster. */
    uint32_t entry;
    /* Entries read of it in all. */
    uint32_t seen;
    /* The path's length with this folder's name on it. */
    uint32_t path_len;
} fatcheck_level_t;

/* The check's own memory (some 4 KB): the caller's, not on a small stack. */
typedef struct {
    /* What was asked. */
    const fatcheck_ask_t *ask;
    /* What is found. */
    fatcheck_found_t *found;
    /* The FAT's first sector (the copy in use). */
    uint32_t fat_sector;
    /* Sectors of one copy. */
    uint32_t fat_sectors;
    /* The top folder's first cluster. */
    uint32_t root;
    /* The first of the FAT's sectors in the room; UINT32_MAX: none. */
    uint32_t room_first;
    /* How many of them are there. */
    uint32_t room_count;
    /* How the check ends, once something ends it. */
    fatcheck_end_t end;
    /* The folders open, one in the other. */
    fatcheck_level_t level[FATCHECK_DEPTH];
    /* The path of what is looked at, UTF-8. */
    char path[FATCHECK_PATH];
    /* A long name being put together, UTF-16. */
    uint16_t name[261];
    /* A folder's sector, 4-byte aligned. */
    uint32_t sector[FATCHECK_SECTOR / 4u];
} fatcheck_work_t;

/* Checks the volume. work's and found's contents before do not matter. */
fatcheck_end_t fatcheck_run(const fatcheck_ask_t *ask, fatcheck_work_t *work, fatcheck_found_t *found);

/* True when a check that ran to its end found nothing wrong: the only case in
   which a dirty mark may be made clean. */
bool fatcheck_right(fatcheck_end_t end, const fatcheck_found_t *found);

#endif
