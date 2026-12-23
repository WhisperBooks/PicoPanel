/* fatcheck.c - A FAT32 card checked, never written to: see fatcheck.h.
   NOT product code. */

#include "fatcheck.h"

#include <string.h>

/* What of a FAT entry is the number: the top four bits are not ours. */
#define ENTRY_MASK 0x0fffffffu
/* From here on an entry ends a chain. */
#define ENTRY_END 0x0ffffff8u
/* A cluster marked bad. */
#define ENTRY_BAD 0x0ffffff7u
/* FAT entries in a sector. */
#define ENTRIES (FATCHECK_SECTOR / 4u)
/* Bytes of an entry in a folder. */
#define SLOT 32u
/* Entries a folder may have, by the specification. */
#define SLOTS_MAX 65536u
/* An entry's attributes: a folder, the card's name, a piece of a long name. */
#define ATTR_FOLDER 0x10u
/* The card's name. */
#define ATTR_LABEL 0x08u
/* A piece of a long name. */
#define ATTR_LONG 0x0fu
/* Long-name characters in one entry. */
#define LONG_CHARS 13u

/* Two bytes, the low one first. */
static uint32_t le16(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8;
}

/* Four bytes, the low one first. */
static uint32_t le32(const uint8_t *p) {
    return le16(p) | le16(p + 2) << 16;
}

/* Reads sectors; false, and the check ended, when they cannot be. */
static bool get(fatcheck_work_t *w, uint32_t sector, void *buf, uint32_t count) {
    if (w->ask->read(w->ask->ctx, sector, buf, count))
        return true;
    w->end = FATCHECK_READ_ERROR;
    w->found->bad_sector = sector;
    return false;
}

/* Says how far a step is; false, and the check ended, when told to stop. */
static bool tell(fatcheck_work_t *w, int step, uint32_t done, uint32_t total) {
    if (!w->ask->progress || w->ask->progress(w->ask->ctx, step, done, total))
        return true;
    w->end = FATCHECK_STOPPED;
    return false;
}

/* Counts a fault of the file or folder at w->path, and tells it. */
static void fault(fatcheck_work_t *w, fatcheck_kind_t kind, uint32_t have, uint32_t need) {
    w->found->faults[kind]++;
    if (w->ask->fault)
        w->ask->fault(w->ask->ctx, kind, w->path, have, need);
}

/* True when c is the number of a cluster here. */
static bool is_cluster(const fatcheck_work_t *w, uint32_t c) {
    return c >= 2 && c - 2 < w->found->clusters;
}

/* True when the map has cluster c. */
static bool marked(const fatcheck_work_t *w, uint32_t c) {
    return (w->ask->map[(c - 2) >> 3] >> ((c - 2) & 7u)) & 1u;
}

/* Puts cluster c in the map. */
static void mark(fatcheck_work_t *w, uint32_t c) {
    w->ask->map[(c - 2) >> 3] |= (uint8_t)(1u << ((c - 2) & 7u));
}

/* What the FAT says comes after cluster c; false when it cannot be read. */
static bool next_of(fatcheck_work_t *w, uint32_t c, uint32_t *next) {
    uint32_t s = c / ENTRIES;
    if (w->room_first == UINT32_MAX || s < w->room_first || s - w->room_first >= w->room_count) {
        uint32_t n = w->fat_sectors - s;
        if (n > w->ask->room_sectors)
            n = w->ask->room_sectors;
        w->room_first = UINT32_MAX;
        if (!get(w, w->fat_sector + s, w->ask->room, n))
            return false;
        w->room_first = s;
        w->room_count = n;
    }
    *next = le32(w->ask->room + (s - w->room_first) * FATCHECK_SECTOR + (c % ENTRIES) * 4u) & ENTRY_MASK;
    return true;
}

/* The boot sector and FSInfo read; false when it is not a FAT32 this can
   check, or the map is too small. mirror: the FAT's second copy's distance
   from the first in sectors, 0 when there is none to compare. */
static bool read_boot(fatcheck_work_t *w, uint32_t *mirror) {
    fatcheck_found_t *f = w->found;
    uint8_t *b = (uint8_t *)w->sector;
    if (!get(w, 0, b, 1))
        return false;
    w->end = FATCHECK_NOT_FAT32;
    uint32_t per = b[13], reserved = le16(b + 14), fats = b[16], total = le32(b + 32);
    if (b[510] != 0x55 || b[511] != 0xaa || le16(b + 11) != FATCHECK_SECTOR || per == 0 || (per & (per - 1)) ||
        reserved == 0 || fats == 0 || fats > 2 || le16(b + 17) != 0 || le16(b + 19) != 0 || le16(b + 22) != 0 ||
        le16(b + 42) != 0)
        return false;
    w->fat_sectors = le32(b + 36);
    uint64_t data = reserved + (uint64_t)fats * w->fat_sectors;
    if (w->fat_sectors == 0 || data >= total)
        return false;
    f->cluster_sectors = per;
    f->data_sector = (uint32_t)data;
    f->clusters = (total - (uint32_t)data) / per;
    w->root = le32(b + 44) & ENTRY_MASK;
    if (f->clusters < 65525u || f->clusters > 0x0ffffff5u ||
        ((uint64_t)f->clusters + 2 + ENTRIES - 1) / ENTRIES > w->fat_sectors || !is_cluster(w, w->root))
        return false;
    f->boot_flags = b[0x41];
    f->boot_dirty = b[0x41] & 1u;
    uint32_t flags = le16(b + 40), info = le16(b + 48);
    uint32_t active = (flags & 0x80u) ? (flags & 0x0fu) : 0;
    if (active >= fats)
        return false;
    w->fat_sector = reserved + active * w->fat_sectors;
    *mirror = fats == 2 && !(flags & 0x80u) ? w->fat_sectors : 0;
    f->compared = *mirror != 0;
    f->map_needed = ((size_t)f->clusters + 7u) / 8u;
    w->end = FATCHECK_NO_ROOM;
    if (w->ask->map_bytes < f->map_needed || w->ask->room_sectors < 2)
        return false;
    w->end = FATCHECK_DONE;
    if (info != 0 && info != 0xffffu && info < reserved) {
        if (!get(w, info, b, 1))
            return false;
        if (le32(b) == 0x41615252u && le32(b + 484) == 0x61417272u && le32(b + 488) != UINT32_MAX) {
            f->hint_known = true;
            f->hint_free = le32(b + 488);
        }
    }
    return true;
}

/* Step 1: the whole FAT, its copies held against each other (mirror: as
   read_boot's), free, bad and nonsense counted. sum: what step 3 must find
   again. */
static bool read_fat(fatcheck_work_t *w, uint32_t mirror, uint32_t *sum) {
    fatcheck_found_t *f = w->found;
    uint32_t most = mirror ? w->ask->room_sectors / 2u : w->ask->room_sectors;
    uint32_t last = f->clusters + 1u;             /* the last cluster's number */
    uint32_t sectors = last / ENTRIES + 1u;
    const uint8_t *a = w->ask->room, *b = w->ask->room + most * FATCHECK_SECTOR;
    for (uint32_t s = 0; s < sectors;) {
        uint32_t n = sectors - s < most ? sectors - s : most;
        if (!tell(w, 1, s, sectors) || !get(w, w->fat_sector + s, w->ask->room, n) ||
            (mirror && !get(w, w->fat_sector + mirror + s, w->ask->room + most * FATCHECK_SECTOR, n)))
            return false;
        for (uint32_t i = 0; i < n * ENTRIES; i++) {
            uint32_t c = s * ENTRIES + i;
            if (c > last)
                break;
            uint32_t v = le32(a + i * 4u);
            *sum = (*sum ^ v) * 16777619u;
            if (c == 1) {
                f->fat1 = v;
                f->fat_dirty = !(v & 0x08000000u);
                f->fat_error = !(v & 0x04000000u);
            }
            if (c < 2)
                continue;                         /* the marks: a copy may lag, no fault */
            v &= ENTRY_MASK;
            if (mirror && (le32(b + i * 4u) & ENTRY_MASK) != v && f->differ++ == 0)
                f->differ_first = c;
            if (v == 0)
                f->free++;
            else if (v == ENTRY_BAD)
                f->bad++;
            else if (v < ENTRY_END && !is_cluster(w, v))
                f->nonsense++;
        }
        s += n;
    }
    return tell(w, 1, sectors, sectors);
}

/* Follows the chain from cluster c, each cluster put in the map; *count:
   how many were its own. A fault in it is told. False when the check ended. */
static bool follow(fatcheck_work_t *w, uint32_t c, uint32_t *count, bool *whole) {
    *count = 0;
    *whole = false;
    for (;;) {
        if (!is_cluster(w, c)) {
            fault(w, FATCHECK_BROKEN, 0, 0);
            return true;
        }
        if (marked(w, c)) {
            fault(w, FATCHECK_SHARED, 0, 0);
            return true;
        }
        uint32_t next;
        if (!next_of(w, c, &next))
            return false;
        if (next == 0 || next == ENTRY_BAD) {
            fault(w, FATCHECK_BROKEN, 0, 0);      /* the chain has a cluster the FAT gives to nobody */
            return true;
        }
        mark(w, c);
        ++*count;
        if ((*count & 0xffffu) == 0 && !tell(w, 2, w->found->files, 0))
            return false;
        if (next >= ENTRY_END) {
            *whole = true;
            return true;
        }
        c = next;
    }
}

/* Puts a character at the path's end, as UTF-8; what has no room is left out. */
static uint32_t put(char *path, uint32_t at, uint32_t c) {
    uint8_t out[4];
    uint32_t n = 0;
    if (c < 0x20u || c == 0x7fu)
        c = '?';                                  /* never a control character to a screen */
    if (c < 0x80u) {
        out[n++] = (uint8_t)c;
    } else if (c < 0x800u) {
        out[n++] = (uint8_t)(0xc0u | c >> 6);
    } else if (c < 0x10000u) {
        out[n++] = (uint8_t)(0xe0u | c >> 12);
        out[n++] = (uint8_t)(0x80u | (c >> 6 & 0x3fu));
    } else {
        out[n++] = (uint8_t)(0xf0u | c >> 18);
        out[n++] = (uint8_t)(0x80u | (c >> 12 & 0x3fu));
        out[n++] = (uint8_t)(0x80u | (c >> 6 & 0x3fu));
    }
    if (c >= 0x80u)
        out[n++] = (uint8_t)(0x80u | (c & 0x3fu));
    if (at + n < FATCHECK_PATH) {
        memcpy(path + at, out, n);
        at += n;
    }
    path[at] = '\0';
    return at;
}

/* The name of entry e put after the path's first at characters: the long one
   when long_ok, else the short. Returns the path's new length. */
static uint32_t put_name(fatcheck_work_t *w, uint32_t at, const uint8_t *e, bool long_ok) {
    at = put(w->path, at, '/');
    if (long_ok) {
        for (uint32_t i = 0; i < 260u && w->name[i] != 0; i++) {
            uint32_t c = w->name[i], d = w->name[i + 1];
            if (c >= 0xd800u && c < 0xdc00u && d >= 0xdc00u && d < 0xe000u) {
                c = 0x10000u + ((c - 0xd800u) << 10) + (d - 0xdc00u);
                i++;
            } else if (c >= 0xd800u && c < 0xe000u) {
                c = '?';
            }
            at = put(w->path, at, c);
        }
        return at;
    }
    for (uint32_t i = 0; i < 11u; i++) {
        if (e[i] == ' ')
            continue;
        if (i >= 8u && (i == 8u || e[i - 1] == ' '))
            at = put(w->path, at, '.');
        at = put(w->path, at, e[i] < 0x80u ? e[i] : '?');
    }
    return at;
}

/* A short name's sum, as each piece of its long name carries it. */
static uint8_t name_sum(const uint8_t *e) {
    uint8_t sum = 0;
    for (int i = 0; i < 11; i++)
        sum = (uint8_t)((sum << 7 | sum >> 1) + e[i]);
    return sum;
}

/* True when a short name can be one: no character that none may have. */
static bool name_right(const uint8_t *e) {
    if (e[0] == ' ')
        return false;
    for (int i = 0; i < 11; i++)
        if ((e[i] < 0x20u && !(i == 0 && e[i] == 0x05u)) || e[i] == 0x7fu ||
            (e[i] < 0x80u && strchr("\"*+,./:;<=>?[\\]|", e[i])))
            return false;
    return true;
}

/* Where a long name's 13 characters are in its entry. */
static const uint8_t long_at[LONG_CHARS] = {1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30};

/* Step 2: every folder and file from the top folder down. */
static bool read_tree(fatcheck_work_t *w) {
    fatcheck_found_t *f = w->found;
    uint32_t depth = 1, count;                    /* folders open; clusters of a chain */
    uint32_t want_piece = 0;                      /* the long name's next piece; 0: none, or all there */
    bool long_whole = false, whole;               /* a long name is put together; a chain has its end */
    uint8_t long_sum = 0;                         /* the sum its pieces carry */
    uint32_t in_cluster = f->cluster_sectors * FATCHECK_SECTOR / SLOT;
    const uint8_t *b = (const uint8_t *)w->sector;
    uint32_t sector_there = UINT32_MAX;           /* the sector in w->sector */

    strcpy(w->path, "/");
    if (!tell(w, 2, 0, 0) || !follow(w, w->root, &count, &whole))
        return false;
    w->level[0] = (fatcheck_level_t){.first = w->root, .cluster = w->root, .left = count};
    while (depth > 0) {
        fatcheck_level_t *l = &w->level[depth - 1];
        if (l->entry == in_cluster && l->left > 0) {
            uint32_t next = 0;
            if (--l->left > 0 && !next_of(w, l->cluster, &next))
                return false;
            l->cluster = next;
            l->entry = 0;
        }
        if (l->left == 0 || l->seen >= SLOTS_MAX) {
            if (l->left > 0) {                    /* more than a folder may have */
                w->path[l->path_len] = '\0';
                fault(w, FATCHECK_ENTRY, 0, 0);
            }
            depth--;
            long_whole = false;
            want_piece = 0;
            continue;
        }
        uint32_t s = f->data_sector + (l->cluster - 2u) * f->cluster_sectors + l->entry / (FATCHECK_SECTOR / SLOT);
        if (s != sector_there) {
            sector_there = UINT32_MAX;
            if (!get(w, s, w->sector, 1))
                return false;
            sector_there = s;
        }
        const uint8_t *e = b + l->entry % (FATCHECK_SECTOR / SLOT) * SLOT;
        l->entry++;
        uint32_t index = l->seen++;
        uint32_t attr = e[11] & 0x3fu;

        /* a folder's first two entries are itself and the one it is in */
        if (depth > 1 && index < 2) {
            uint32_t up = depth > 2 ? w->level[depth - 2].first : 0;
            uint32_t is = le16(e + 20) << 16 | le16(e + 26);
            if (memcmp(e, index == 0 ? ".          " : "..         ", 11) != 0 || !(attr & ATTR_FOLDER) ||
                is != (index == 0 ? l->first : up)) {
                w->path[l->path_len] = '\0';
                fault(w, FATCHECK_ENTRY, 0, 0);
            }
            if (e[0] == '.')
                continue;
        }
        if (e[0] == 0) {                          /* the folder's end */
            l->left = 0;
            continue;
        }
        if (e[0] == 0xe5u) {                      /* deleted */
            long_whole = false;
            want_piece = 0;
            continue;
        }
        if (attr == ATTR_LONG) {                  /* its last piece comes first */
            uint32_t piece = e[0] & 0x3fu;
            if ((e[0] & 0x40u) && piece >= 1 && piece <= 20u) {
                memset(w->name, 0, sizeof w->name);
                want_piece = piece;
                long_sum = e[13];
            }
            long_whole = false;
            if (piece == 0 || piece != want_piece || e[13] != long_sum) {
                want_piece = 0;
                continue;
            }
            for (uint32_t i = 0; i < LONG_CHARS; i++) {
                uint32_t c = le16(e + long_at[i]);
                w->name[(piece - 1u) * LONG_CHARS + i] = c == 0xffffu ? 0 : (uint16_t)c;
            }
            long_whole = --want_piece == 0;
            continue;
        }
        bool long_ok = long_whole && long_sum == name_sum(e);
        long_whole = false;
        want_piece = 0;
        uint32_t first = le16(e + 20) << 16 | le16(e + 26), size = le32(e + 28);
        uint32_t len = put_name(w, l->path_len, e, long_ok);
        if (attr & ATTR_LABEL) {                  /* the card's name: in the top folder, and nothing else */
            if (depth > 1 || (attr & ATTR_FOLDER) || first != 0 || size != 0)
                fault(w, FATCHECK_ENTRY, 0, 0);
            continue;
        }
        if (!name_right(e))
            fault(w, FATCHECK_ENTRY, 0, 0);
        if (!(attr & ATTR_FOLDER)) {
            f->files++;
            if (!tell(w, 2, f->files, 0))
                return false;
            uint32_t bytes = f->cluster_sectors * FATCHECK_SECTOR;
            uint32_t need = size / bytes + (size % bytes != 0);
            count = 0;
            whole = true;
            if (first != 0 && !follow(w, first, &count, &whole))
                return false;
            if (whole && count < need)
                fault(w, FATCHECK_SHORT, count, need);
            else if (whole && count > need)
                fault(w, FATCHECK_LONG, count, need);
            continue;
        }
        f->folders++;
        if (size != 0)
            fault(w, FATCHECK_ENTRY, 0, 0);
        if (!follow(w, first, &count, &whole))
            return false;
        if (count == 0)
            continue;                             /* nothing of it is its own: told, not entered */
        if (depth == FATCHECK_DEPTH) {
            fault(w, FATCHECK_DEEP, 0, 0);
            continue;
        }
        w->level[depth++] = (fatcheck_level_t){.first = first, .cluster = first, .left = count, .path_len = len};
    }
    return tell(w, 2, f->files, f->files);
}

/* Step 3: the FAT again - what is in use and in no chain. sum: step 1's. */
static bool find_lost(fatcheck_work_t *w, uint32_t sum) {
    fatcheck_found_t *f = w->found;
    uint32_t last = f->clusters + 1u, sectors = last / ENTRIES + 1u, now = 2166136261u;
    w->room_first = UINT32_MAX;                   /* read from the card anew */
    for (uint32_t s = 0; s < sectors;) {
        uint32_t n = sectors - s < w->ask->room_sectors ? sectors - s : w->ask->room_sectors;
        if (!tell(w, 3, s, sectors) || !get(w, w->fat_sector + s, w->ask->room, n))
            return false;
        for (uint32_t i = 0; i < n * ENTRIES; i++) {
            uint32_t c = s * ENTRIES + i;
            if (c > last)
                break;
            uint32_t v = le32(w->ask->room + i * 4u);
            now = (now ^ v) * 16777619u;
            v &= ENTRY_MASK;
            if (c < 2 || v == 0 || v == ENTRY_BAD || marked(w, c))
                continue;
            if (f->lost < FATCHECK_LOST)
                f->lost_list[f->lost] = (fatcheck_lost_t){.cluster = c, .next = v};
            f->lost++;
            if (!is_cluster(w, v) || marked(w, v))
                f->lost_chains++;                 /* a chain is counted at its end */
        }
        s += n;
    }
    f->changed = now != sum;
    return tell(w, 3, sectors, sectors);
}

fatcheck_end_t fatcheck_run(const fatcheck_ask_t *ask, fatcheck_work_t *work, fatcheck_found_t *found) {
    uint32_t mirror = 0, sum = 2166136261u;
    memset(work, 0, sizeof *work);
    memset(found, 0, sizeof *found);
    work->ask = ask;
    work->found = found;
    work->room_first = UINT32_MAX;
    if (!read_boot(work, &mirror))
        return work->end;
    memset(ask->map, 0, found->map_needed);
    if (read_fat(work, mirror, &sum) && read_tree(work))
        find_lost(work, sum);
    return work->end;
}

bool fatcheck_right(fatcheck_end_t end, const fatcheck_found_t *found) {
    if (end != FATCHECK_DONE || found->changed || found->differ || found->nonsense || found->lost || found->fat_error)
        return false;
    for (int i = 0; i < FATCHECK_KINDS; i++)
        if (found->faults[i])
            return false;
    return true;
}
