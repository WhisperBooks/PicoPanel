/* catalog.c - the card's books in SQLite (catalog.h; notes/spike.md 19,
   delivery 46). NOT product code yet - its first form.

   THE OWNER (2026-12-17 16:04 - 16:14): 1024 books "a bit small as well
   - you could put a 1Tb card in the thing"; "use BSON or SQLite"; SQLite
   "production quality and highly maintained", "it grows ... You'd need to
   clean it when cards changed" - so each card has its own catalogue
   (/picopanel-books.db), and FULL auto_vacuum gives deleted rows' pages
   back. It is an index of the card: anything wrong with it and it is
   deleted and made again.

     books(id INTEGER PRIMARY KEY, path TEXT UNIQUE, size, mtime)
     mtime = FAT's date << 16 | time, as the card keeps them

   THE SCAN, after a mount: the folders walked without recursion (a
   stack of DIRs, CAT_DEPTH deep), CAT_STEP entries each time round the
   main loop - the WiFi and the watchdog go on; inside one transaction a
   book already there is only marked found (written when its size or
   time changed), a new one inserted; at the end the books not found are
   deleted and it is committed - a card pulled halfway rolls back.
   Every FatFs call under card_lock (core 1 may be streaming); every
   call into SQLite on its own stack (sqlport_call). */

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "ff.h"
#include "sqlite3.h"

#include "catalog.h"
#include "sqlport.h"

/* The catalogue's file, on the card's root. */
#define CAT_FILE "/picopanel-books.db"
/* Its journal, while a transaction is going. */
#define CAT_JOURNAL "/picopanel-books.db-journal"
/* Folders looked into, deep. */
#define CAT_DEPTH 8
/* Bytes of a path while walking. */
#define CAT_PATH 512
/* Folder entries looked at each step. */
#define CAT_STEP 32

/* The catalogue; NULL when closed. */
static sqlite3 *db;
/* Prepared: a book by path. */
static sqlite3_stmt *st_find;
/* Prepared: a book's size and time changed. */
static sqlite3_stmt *st_update;
/* Prepared: a new book. */
static sqlite3_stmt *st_insert;
/* Prepared: a book found by this scan. */
static sqlite3_stmt *st_found;
/* Books in the catalogue (after the last scan, or at the open). */
static int book_total;

/* The walk: a folder open at each level, -1 when no scan is going. */
static int level = -1;
/* The open folder of each level. */
static DIR dirs[CAT_DEPTH];
/* Where each level's path ends in path[]. */
static size_t path_end[CAT_DEPTH];
/* The path being walked. */
static char path[CAT_PATH];
/* The entry read. */
static FILINFO info;
/* This scan's counts. */
static uint32_t looked, added, changed, unchanged;
/* The biggest file seen, any kind (/N/card's). */
static char largest[CAT_PATH];
/* Its size. */
static uint64_t largest_size;
/* When the scan began, in us. */
static uint64_t scan_t0;

/* ---- on SQLite's stack ---------------------------------------------------- */

/* sql's statements run; SQLITE_OK or the first error. */
static int run(const char *sql) {
    char *err = NULL;
    int r = sqlite3_exec(db, sql, NULL, NULL, &err);
    if (r != SQLITE_OK)
        printf("catalog: %s - %s\n", sql, err ? err : sqlite3_errstr(r));
    sqlite3_free(err);
    return r;
}

/* The statements finalized and the catalogue closed. */
static int close_on_stack(void *arg) {
    (void)arg;
    sqlite3_stmt **all[] = {&st_find, &st_update, &st_insert, &st_found};
    for (unsigned i = 0; i < sizeof all / sizeof all[0]; i++) {
        sqlite3_finalize(*all[i]);
        *all[i] = NULL;
    }
    if (db)
        sqlite3_close_v2(db);
    db = NULL;
    return 0;
}

/* The count of books into book_total. */
static int count_on_stack(void *arg) {
    (void)arg;
    sqlite3_stmt *s = NULL;
    book_total = 0;
    if (sqlite3_prepare_v2(db, "SELECT count(*) FROM books", -1, &s, NULL) == SQLITE_OK &&
        sqlite3_step(s) == SQLITE_ROW)
        book_total = sqlite3_column_int(s, 0);
    sqlite3_finalize(s);
    return 0;
}

/* The catalogue opened (made when new), its tables and statements made
   and the scan's transaction begun. SQLITE_OK or the error. */
static int open_on_stack(void *arg) {
    (void)arg;
    int r = sqlite3_open_v2(CAT_FILE, &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, "picopanel");
    if (r != SQLITE_OK)
        return r;
    if ((r = run("PRAGMA journal_mode=DELETE; PRAGMA synchronous=FULL; PRAGMA cache_size=-1024;"
                 "PRAGMA temp_store=MEMORY;"
                 "CREATE TABLE IF NOT EXISTS books(id INTEGER PRIMARY KEY, path TEXT NOT NULL UNIQUE,"
                 " size INTEGER NOT NULL, mtime INTEGER NOT NULL);")) != SQLITE_OK)
        return r;
    if ((r = sqlite3_prepare_v2(db, "SELECT id, size, mtime FROM books WHERE path = ?1", -1, &st_find, NULL)) ||
        (r = sqlite3_prepare_v2(db, "UPDATE books SET size = ?2, mtime = ?3 WHERE id = ?1", -1, &st_update, NULL)) ||
        (r = sqlite3_prepare_v2(db, "INSERT INTO books(path, size, mtime) VALUES(?1, ?2, ?3)", -1, &st_insert, NULL)))
        return r;
    /* no integrity check here - it reads the whole file (seconds on a big
       card, at every mount); damage shows as SQLITE_CORRUPT or NOTADB
       where it is met, and the catalogue is made again (catalog_step) */
    count_on_stack(NULL);
    if ((r = run("BEGIN; CREATE TEMP TABLE IF NOT EXISTS found(id INTEGER PRIMARY KEY); DELETE FROM found;")))
        return r;
    return sqlite3_prepare_v2(db, "INSERT OR IGNORE INTO found(id) VALUES(?1)", -1, &st_found, NULL);
}

/* A book seen by the scan: path, size, mtime (catalog_step). */
typedef struct {
    /* Its path. */
    const char *path;
    /* Its size. */
    uint64_t size;
    /* FAT's date << 16 | time. */
    uint32_t mtime;
} seen_t;

/* The book seen: marked found, written when new or changed. */
static int seen_on_stack(void *arg) {
    const seen_t *b = arg;
    sqlite3_int64 id = -1;
    sqlite3_reset(st_find);
    sqlite3_bind_text(st_find, 1, b->path, -1, SQLITE_STATIC);
    int r = sqlite3_step(st_find);
    if (r == SQLITE_ROW) {
        id = sqlite3_column_int64(st_find, 0);
        if ((uint64_t)sqlite3_column_int64(st_find, 1) != b->size ||
            (uint32_t)sqlite3_column_int64(st_find, 2) != b->mtime) {
            sqlite3_reset(st_update);
            sqlite3_bind_int64(st_update, 1, id);
            sqlite3_bind_int64(st_update, 2, (sqlite3_int64)b->size);
            sqlite3_bind_int64(st_update, 3, (sqlite3_int64)b->mtime);
            r = sqlite3_step(st_update);
            if (r != SQLITE_DONE)
                return r;
            changed++;
        } else {
            unchanged++;
        }
    } else if (r == SQLITE_DONE) {
        sqlite3_reset(st_insert);
        sqlite3_bind_text(st_insert, 1, b->path, -1, SQLITE_STATIC);
        sqlite3_bind_int64(st_insert, 2, (sqlite3_int64)b->size);
        sqlite3_bind_int64(st_insert, 3, (sqlite3_int64)b->mtime);
        r = sqlite3_step(st_insert);
        if (r != SQLITE_DONE)
            return r;
        id = sqlite3_last_insert_rowid(db);
        added++;
    } else {
        return r;
    }
    sqlite3_reset(st_find);
    sqlite3_reset(st_found);
    sqlite3_bind_int64(st_found, 1, id);
    r = sqlite3_step(st_found);
    return r == SQLITE_DONE ? SQLITE_OK : r;
}

/* The scan's end: the books not found deleted, committed, counted. */
static int finish_on_stack(void *arg) {
    int *removed = arg;
    int r = run("DELETE FROM books WHERE id NOT IN (SELECT id FROM found);");
    *removed = r == SQLITE_OK ? sqlite3_changes(db) : 0;
    if (r == SQLITE_OK)
        r = run("COMMIT;");
    if (r == SQLITE_OK)
        count_on_stack(NULL);
    return r;
}

/* The scan dropped: its changes rolled back. */
static int rollback_on_stack(void *arg) {
    (void)arg;
    if (db && !sqlite3_get_autocommit(db))
        sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
    return 0;
}

/* catalog_find's question and answer. */
typedef struct {
    /* The path asked. */
    const char *path;
    /* The book, when found. */
    card_book_t *out;
} find_t;

/* FAT's date and time as the link writes them into out (25 bytes). */
static void modified_text(uint32_t mtime, char *out) {
    unsigned d = mtime >> 16, t = mtime & 0xFFFFu;
    snprintf(out, 25, "%04u-%02u-%02uT%02u:%02u:%02u.000Z", 1980u + (d >> 9), (d >> 5) & 15u, d & 31u,
             t >> 11, (t >> 5) & 63u, (t & 31u) * 2u);
}

/* A book by path. 1 found, 0 not. */
static int find_on_stack(void *arg) {
    find_t *q = arg;
    sqlite3_reset(st_find);
    sqlite3_bind_text(st_find, 1, q->path, -1, SQLITE_STATIC);
    int found = sqlite3_step(st_find) == SQLITE_ROW;
    if (found) {
        snprintf(q->out->path, sizeof q->out->path, "%s", q->path);
        q->out->size = (uint64_t)sqlite3_column_int64(st_find, 1);
        modified_text((uint32_t)sqlite3_column_int64(st_find, 2), q->out->modified);
    }
    sqlite3_reset(st_find);
    return found;
}

/* A walk's statement, prepared (catalog_list_open). */
static int list_open_on_stack(void *arg) {
    sqlite3_stmt **s = arg;
    return sqlite3_prepare_v2(db, "SELECT path, size, mtime FROM books ORDER BY id", -1, s, NULL);
}

/* catalog_list_next's walk and answer. */
typedef struct {
    /* The walk's statement. */
    sqlite3_stmt *s;
    /* The book. */
    card_book_t *out;
} next_t;

/* The walk's next book. 1 a book, 0 the end. */
static int list_next_on_stack(void *arg) {
    next_t *n = arg;
    if (sqlite3_step(n->s) != SQLITE_ROW)
        return 0;
    snprintf(n->out->path, sizeof n->out->path, "%s", (const char *)sqlite3_column_text(n->s, 0));
    n->out->size = (uint64_t)sqlite3_column_int64(n->s, 1);
    modified_text((uint32_t)sqlite3_column_int64(n->s, 2), n->out->modified);
    return 1;
}

/* A walk ended. */
static int list_close_on_stack(void *arg) {
    sqlite3_finalize((sqlite3_stmt *)arg);
    return 0;
}

/* ---- core 0's side ------------------------------------------------------- */

/* True for SQLite's errors of a damaged file. */
static bool damaged(int r) {
    return r == SQLITE_CORRUPT || r == SQLITE_NOTADB;
}

/* The catalogue's files deleted (it is made again). */
static void delete_files(void) {
    card_lock();
    f_unlink(CAT_JOURNAL);
    f_unlink(CAT_FILE);
    card_unlock();
}

/* The walk's folders closed. */
static void walk_end(void) {
    card_lock();
    while (level >= 0)
        f_closedir(&dirs[level--]);
    card_unlock();
}

/* Closes the catalogue (catalog.h). */
void catalog_close(void) {
    if (level >= 0) {
        walk_end();
        sqlport_call(rollback_on_stack, NULL);
    }
    if (db)
        sqlport_call(close_on_stack, NULL);
}

/* Opens the catalogue and starts its scan (catalog.h). */
bool catalog_open(void) {
    catalog_close();
    if (!sqlport_ready())
        return false;
    int r = sqlport_call(open_on_stack, NULL);
    if (r != SQLITE_OK) {                /* damaged, or not ours: made again */
        printf("catalog: %s could not be used (%d: %s) - made again\n", CAT_FILE, r, sqlite3_errstr(r));
        sqlport_call(close_on_stack, NULL);
        delete_files();
        r = sqlport_call(open_on_stack, NULL);
        if (r != SQLITE_OK) {
            printf("catalog: could not be made (%d: %s)\n", r, sqlite3_errstr(r));
            sqlport_call(close_on_stack, NULL);
            return false;
        }
    }
    looked = added = changed = unchanged = 0;
    largest[0] = '\0';
    largest_size = 0;
    path[0] = '\0';
    path_end[0] = 0;
    card_lock();
    FRESULT fr = f_opendir(&dirs[0], "/");
    card_unlock();
    if (fr != FR_OK) {
        printf("catalog: the card's root could not be read (FatFs %d)\n", fr);
        catalog_close();
        return false;
    }
    level = 0;
    scan_t0 = time_us_64();
    printf("catalog: %s open, %d book%s - looking at the card for changes\n", CAT_FILE, book_total,
           book_total == 1 ? "" : "s");
    return true;
}

/* The catalogue is open (catalog.h). */
bool catalog_ready(void) {
    return db != NULL;
}

/* A scan is going (catalog.h). */
bool catalog_scanning(void) {
    return level >= 0;
}

/* Entries looked at (catalog.h). */
uint32_t catalog_looked(void) {
    return looked;
}

/* Books in the catalogue (catalog.h). */
int catalog_count(void) {
    return book_total;
}

/* True for names not to look in: hidden ones, Windows's "System Volume
   Information". */
static bool skip_name(const char *name) {
    return name[0] == '.' || strcmp(name, "System Volume Information") == 0;
}

/* True for a name that ends in .epub (any case). */
static bool is_epub(const char *name) {
    size_t n = strlen(name);
    if (n < 5)
        return false;
    const char *e = name + n - 5;
    return e[0] == '.' && (e[1] | 0x20) == 'e' && (e[2] | 0x20) == 'p' && (e[3] | 0x20) == 'u' &&
           (e[4] | 0x20) == 'b';
}

/* A few entries of the scan (catalog.h). */
int catalog_step(void) {
    if (level < 0)
        return 0;
    for (int n = 0; n < CAT_STEP && level >= 0; n++) {
        card_lock();
        FRESULT fr = f_readdir(&dirs[level], &info);
        card_unlock();
        if (fr != FR_OK) {
            printf("catalog: a folder could not be read (FatFs %d) - the scan dropped\n", fr);
            catalog_close();
            return -1;
        }
        if (!info.fname[0]) {            /* this folder done: back up */
            card_lock();
            f_closedir(&dirs[level]);
            card_unlock();
            level--;
            if (level >= 0)
                path[path_end[level]] = '\0';
            continue;
        }
        looked++;
        if (skip_name(info.fname))
            continue;
        size_t len = path_end[level], name_len = strlen(info.fname);
        if (len + 1 + name_len + 1 > sizeof path)
            continue;                    /* too long a path: left out */
        path[len] = '/';
        memcpy(path + len + 1, info.fname, name_len + 1);
        if (info.fattrib & AM_DIR) {
            if (level + 1 < CAT_DEPTH) {
                card_lock();
                fr = f_opendir(&dirs[level + 1], path);
                card_unlock();
                if (fr == FR_OK) {
                    level++;
                    path_end[level] = len + 1 + name_len;
                    continue;            /* into it */
                }
            }
        } else {
            if ((uint64_t)info.fsize > largest_size) {
                largest_size = (uint64_t)info.fsize;
                snprintf(largest, sizeof largest, "%s", path);
            }
            if (is_epub(info.fname) && len + 1 + name_len + 1 <= CARD_BOOK_PATH) {
                seen_t b = {path, (uint64_t)info.fsize, ((uint32_t)info.fdate << 16) | info.ftime};
                int r = sqlport_call(seen_on_stack, &b);
                if (r != SQLITE_OK) {
                    printf("catalog: %s could not be kept (%d: %s) - the scan dropped\n", path, r, sqlite3_errstr(r));
                    catalog_close();
                    if (damaged(r)) {    /* a damaged catalogue: made again, the scan begun again */
                        delete_files();
                        return catalog_open() ? 0 : -1;
                    }
                    return -1;
                }
            }
        }
        path[len] = '\0';
    }
    if (level >= 0)
        return 0;
    int removed = 0;
    int r = sqlport_call(finish_on_stack, &removed);
    if (r != SQLITE_OK) {
        printf("catalog: the scan could not be kept (%d: %s)\n", r, sqlite3_errstr(r));
        catalog_close();
        if (damaged(r)) {
            delete_files();
            return catalog_open() ? 0 : -1;
        }
        return -1;
    }
    printf("catalog: %d book%s - %lu new, %lu changed, %lu as they were, %d gone; %lu entries looked at in %.1f s\n",
           book_total, book_total == 1 ? "" : "s", (unsigned long)added, (unsigned long)changed,
           (unsigned long)unchanged, removed, (unsigned long)looked, (double)(time_us_64() - scan_t0) / 1e6);
    return 1;
}

/* A book by path (catalog.h). */
bool catalog_find(const char *p, card_book_t *out) {
    if (!db)
        return false;
    find_t q = {p, out};
    return sqlport_call(find_on_stack, &q) == 1;
}

/* A walk begun (catalog.h). */
void *catalog_list_open(void) {
    sqlite3_stmt *s = NULL;
    if (!db || sqlport_call(list_open_on_stack, &s) != SQLITE_OK)
        return NULL;
    return s;
}

/* The walk's next book (catalog.h). */
bool catalog_list_next(void *it, card_book_t *out) {
    if (!it)
        return false;
    next_t n = {(sqlite3_stmt *)it, out};
    return sqlport_call(list_next_on_stack, &n) == 1;
}

/* A walk ended (catalog.h). */
void catalog_list_close(void *it) {
    if (it)
        sqlport_call(list_close_on_stack, it);
}

/* The biggest file (catalog.h). */
bool catalog_largest(char *p, size_t cap, uint64_t *size) {
    if (!largest[0] || level >= 0)
        return false;
    snprintf(p, cap, "%s", largest);
    *size = largest_size;
    return true;
}
