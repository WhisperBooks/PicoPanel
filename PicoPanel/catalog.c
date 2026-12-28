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
   FOUND IS A BITMAP (delivery 47), a bit for each book's id, not the
   temporary table of 46: that table lived in memory, some 14 bytes a
   book that SQLite cannot put on the card - the Pico 2 W ran out at
   540 books (the PC check). The books not found go by SQL's found(id),
   which reads the bitmap. An id past the bitmap's end (CAT_IDS - ids
   are never reused below the highest, so a card whose books come and
   go often climbs) makes the catalogue again, its ids from 1.
   Every FatFs call under card_lock (core 1 may be streaming); every
   call into SQLite on its own stack (sqlport_call). */

#include <stdio.h>
#include <string.h>
#include <strings.h>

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
#ifndef CAT_IDS
#if SQL_PSRAM
/* Books' ids the found bitmap covers: 1048576 (128 KB, in PSRAM). */
#define CAT_IDS (1u << 20)
#else
/* Books' ids the found bitmap covers: 65536 (8 KB, the Pico 2 W's
   SRAM). */
#define CAT_IDS (1u << 16)
#endif
#endif

/* The catalogue; NULL when closed. */
static sqlite3 *db;
/* Prepared: a book by path. */
static sqlite3_stmt *st_find;
/* Prepared: a book's size and time changed. */
static sqlite3_stmt *st_update;
/* Prepared: a new book. */
static sqlite3_stmt *st_insert;
/* The books found by this scan: a bit for each id (above). */
#if SQL_PSRAM && defined(__arm__)
static uint8_t found_bits[CAT_IDS / 8] __attribute__((section(".psram_uninitialised.catalog")));
#else
static uint8_t found_bits[CAT_IDS / 8];
#endif
/* Books in the catalogue (after the last scan, or at the open): a folder of
   .mp3 files is one (catalog.h, delivery 118). */
static int book_total;
/* Its files: the entries of /books. */
static int file_total;

/* A READ OF THE CATALOGUE THAT FAILED IS NOT ITS END (delivery 59): a
   walk's failed step was taken for the last book and a find's for "no
   such book", so /books answered 200 with no books - the very thing 56
   was to stop - while a card just pulled had not been noticed (up to 3
   s), and after ONE failed read with the card still in, for good: FatFs
   refuses a file object once a read of it has failed. Small catalogues
   hid it (read from SQLite's cache, 10 KB on the Pico 2 W, 1 MB on the
   others). Now the failure is kept here, the link answers 503
   (catalog_ready false), and the main loop opens the catalogue again
   (catalog_again). */

/* SQLite's error that stopped the catalogue being read, 0 when none. */
static int failed;
/* Opened again this many times since a scan last ended well. */
static int again_tries;
/* Opened again at most this often; then left until the card is put in
   again. */
#define CAT_AGAIN_MAX 3
/* The catalogue was deleted and is being made again: not whole, so not
   listed, until a scan has ended well (delivery 59). */
static bool remade;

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
/* Books and folders this scan left out - a path or a name too long, a
   folder too deep (delivery 51, the code review: they were passed over
   with nothing said, so a book missing from a reader's list had no
   reason anywhere). */
static uint32_t left_out;
/* Files of the scan that are no books. */
static uint32_t others;
/* How many of them a scan names in /log (the log keeps 8 KB); the rest
   are only counted. */
#define CAT_LEFT_SAID 8
/* The biggest file seen, any kind (/N/card's). */
static char largest[CAT_PATH];
/* Its size. */
static uint64_t largest_size;
/* When the scan began, in us. */
static uint64_t scan_t0;

/* Keeps r as the reason the catalogue cannot be read (failed), the first
   only - said once. */
static void note_failed(int r) {
    if (failed)
        return;
    failed = r;
    printf("catalog: could not be read (%d: %s) - the readers are answered 503 until it is opened again\n", r,
           sqlite3_errstr(r));
}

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
    sqlite3_stmt **all[] = {&st_find, &st_update, &st_insert};
    for (unsigned i = 0; i < sizeof all / sizeof all[0]; i++) {
        sqlite3_finalize(*all[i]);
        *all[i] = NULL;
    }
    if (db)
        sqlite3_close_v2(db);
    db = NULL;
    book_total = file_total = 0;         /* no catalogue, no books (delivery 47) */
    return 0;
}

/* ---- a folder of .mp3 files is one book (delivery 118) ---------------------

   THE OWNER (2026-12-28 16:30): five audiobooks of .mp3 files, each in a folder
   of its own, were "145 new books". The table keeps a row a file - that is what
   a reader is given and asks for -, and the panel's count and its "Library" take
   the FIRST of a folder's .mp3 files, by path, for the book. No column says so:
   a card goes between panels of other builds. */

/* The length of the folder's part of path p, its '/' with it, when p is an
   .mp3 file in a folder; 0 for any other book, and for one in the card's top
   folder - what lies loose there is no one book. */
static size_t mp3_folder(const char *p) {
    const char *slash = strrchr(p, '/');
    size_t n = strlen(p);
    if (!slash || slash == p || n < 4 || strcasecmp(p + n - 4, ".mp3") != 0)
        return 0;
    return (size_t)(slash - p) + 1;
}

/* SQL's mp3_folder(path): that part, NULL when there is none. */
static void mp3_folder_fn(sqlite3_context *ctx, int argc, sqlite3_value **argv) {
    (void)argc;
    const char *p = (const char *)sqlite3_value_text(argv[0]);
    size_t n = p ? mp3_folder(p) : 0;
    if (n)
        sqlite3_result_text(ctx, p, (int)n, SQLITE_TRANSIENT);
}

/* A book's name into out (catalog.h): many - of a folder of .mp3 files. */
static void shown_name(const char *p, bool many, char *out, size_t cap) {
    size_t folder = many ? mp3_folder(p) : 0;
    const char *end = folder ? p + folder - 1 : p + strlen(p), *from = end;
    while (from > p && from[-1] != '/')
        from--;
    if (!folder) {                       /* a file's: without its end */
        const char *dot = strrchr(from, '.');
        if (dot && dot != from)
            end = dot;
    }
    snprintf(out, cap, "%.*s", (int)(end - from), from);
    for (char *c = out; *c; c++)
        if (*c == '_')
            *c = ' ';
}

/* SQL's shown_name(path, many): what the books are put in order by. */
static void shown_name_fn(sqlite3_context *ctx, int argc, sqlite3_value **argv) {
    static char name[CARD_BOOK_PATH];    /* static: core 0 alone, one at a time */
    (void)argc;
    const char *p = (const char *)sqlite3_value_text(argv[0]);
    if (!p)
        return;
    shown_name(p, sqlite3_value_int(argv[1]) != 0, name, sizeof name);
    sqlite3_result_text(ctx, name, -1, SQLITE_TRANSIENT);
}

/* In SQL: row p of books is an .mp3 file of the same folder as the row books
   (the paths of one folder lie together in the index, those of its sub folders
   among them; '0' is the character after '/'). */
#define BESIDE_SQL "mp3_folder(p.path) = mp3_folder(books.path)"
/* In SQL: the row stands for its book - no .mp3 file of its folder before it. */
#define FIRST_SQL "(mp3_folder(path) IS NULL OR NOT EXISTS (SELECT 1 FROM books AS p" \
    " WHERE p.path >= mp3_folder(books.path) AND p.path < books.path AND " BESIDE_SQL "))"
/* In SQL: such a row's name; it is the folder's when another file follows. */
#define NAME_SQL "shown_name(path, mp3_folder(path) IS NOT NULL AND EXISTS (SELECT 1 FROM books AS p" \
    " WHERE p.path > books.path AND p.path < rtrim(mp3_folder(books.path), '/') || '0' AND " BESIDE_SQL "))"

/* The counts into book_total and file_total. */
static int count_on_stack(void *arg) {
    (void)arg;
    sqlite3_stmt *s = NULL;
    book_total = file_total = 0;
    if (sqlite3_prepare_v2(db, "SELECT count(*), total(" FIRST_SQL ") FROM books", -1, &s, NULL) == SQLITE_OK &&
        sqlite3_step(s) == SQLITE_ROW) {
        file_total = sqlite3_column_int(s, 0);
        book_total = sqlite3_column_int(s, 1);
    }
    sqlite3_finalize(s);
    return 0;
}

/* SQL's found(id): 1 when the scan has marked the book (the bitmap). */
static void found_fn(sqlite3_context *ctx, int argc, sqlite3_value **argv) {
    (void)argc;
    sqlite3_int64 id = sqlite3_value_int64(argv[0]);
    int yes = id > 0 && (uint64_t)id < CAT_IDS && (found_bits[id >> 3] >> (id & 7)) & 1u;
    sqlite3_result_int(ctx, yes);
}

/* The catalogue opened (made when new), its tables and statements made
   and the scan's transaction begun. SQLITE_OK or the error. */
static int open_on_stack(void *arg) {
    (void)arg;
    int r = sqlite3_open_v2(CAT_FILE, &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, "picopanel");
    if (r != SQLITE_OK)
        return r;
    /* the page size: the board's biggest for a new catalogue (1 KB on the
       Pico 2 W, else SQLite's 4 KB - delivery 47); one made with bigger
       pages than this board's memory takes is made again (as damaged) */
    int max = sqlport_page_max();
    if (max < 4096) {
        char ps[40];
        snprintf(ps, sizeof ps, "PRAGMA page_size=%d;", max);
        if ((r = run(ps)) != SQLITE_OK)
            return r;
    }
    if ((r = run("SELECT count(*) FROM sqlite_schema;")) != SQLITE_OK)   /* its first page read */
        return r;
    sqlite3_stmt *s = NULL;
    int page = 0;
    if (sqlite3_prepare_v2(db, "PRAGMA page_size", -1, &s, NULL) == SQLITE_OK && sqlite3_step(s) == SQLITE_ROW)
        page = sqlite3_column_int(s, 0);
    sqlite3_finalize(s);
    if (page > max) {
        printf("catalog: its pages are %d bytes - this board takes %d at most\n", page, max);
        return SQLITE_NOTADB;
    }
    char cache[40];                      /* the page cache: the board's (sqlport.c) */
    snprintf(cache, sizeof cache, "PRAGMA cache_size=-%d;", sqlport_cache_kb());
    if ((r = run(cache)) != SQLITE_OK)
        return r;
    if ((r = run("PRAGMA journal_mode=DELETE; PRAGMA synchronous=FULL;"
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
    if ((r = sqlite3_create_function(db, "found", 1, SQLITE_UTF8 | SQLITE_DIRECTONLY, NULL, found_fn, NULL, NULL)))
        return r;
    if ((r = sqlite3_create_function(db, "mp3_folder", 1, SQLITE_UTF8 | SQLITE_DETERMINISTIC | SQLITE_DIRECTONLY, NULL,
                                     mp3_folder_fn, NULL, NULL)) ||
        (r = sqlite3_create_function(db, "shown_name", 2, SQLITE_UTF8 | SQLITE_DETERMINISTIC | SQLITE_DIRECTONLY, NULL,
                                     shown_name_fn, NULL, NULL)))
        return r;
    count_on_stack(NULL);
    memset(found_bits, 0, sizeof found_bits);
    return run("BEGIN;");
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
    if (id <= 0 || (uint64_t)id >= CAT_IDS) {   /* past the bitmap: made again, its ids from 1 */
        printf("catalog: a book's id is %lld - past the %u this board marks\n", (long long)id, (unsigned)CAT_IDS);
        return SQLITE_NOTADB;
    }
    found_bits[id >> 3] |= (uint8_t)(1u << (id & 7));
    return SQLITE_OK;
}

/* The scan's end: the books not found deleted, committed, counted. */
static int finish_on_stack(void *arg) {
    int *removed = arg;
    int r = run("DELETE FROM books WHERE NOT found(id);");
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

/* A book by path. 1 found, 0 not there, -1 the catalogue could not be
   read. */
static int find_on_stack(void *arg) {
    find_t *q = arg;
    sqlite3_reset(st_find);
    sqlite3_bind_text(st_find, 1, q->path, -1, SQLITE_STATIC);
    int r = sqlite3_step(st_find);
    if (r == SQLITE_ROW) {
        snprintf(q->out->path, sizeof q->out->path, "%s", q->path);
        q->out->size = (uint64_t)sqlite3_column_int64(st_find, 1);
        modified_text((uint32_t)sqlite3_column_int64(st_find, 2), q->out->modified);
    }
    sqlite3_reset(st_find);
    if (r != SQLITE_ROW && r != SQLITE_DONE) {
        note_failed(r);
        return -1;
    }
    return r == SQLITE_ROW;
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

/* The walk's next book. 1 a book, 0 the end, -1 the catalogue could not
   be read. */
static int list_next_on_stack(void *arg) {
    next_t *n = arg;
    int r = sqlite3_step(n->s);
    if (r == SQLITE_DONE)
        return 0;
    if (r != SQLITE_ROW) {
        note_failed(r);
        return -1;
    }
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

/* catalog_sorted's two questions: the books before a path [0] and after it [1],
   by name (any case), then by path; ?1 the path ('' : from the end, the
   start), ?2 how many, ?3 the name of the book at ?1. */
static const char *const sorted_sql[2] = {
    "SELECT path, size, mtime FROM (SELECT path, size, mtime, " NAME_SQL " AS name FROM books WHERE " FIRST_SQL ")"
    " WHERE ?1 = '' OR name < ?3 COLLATE NOCASE OR (name = ?3 COLLATE NOCASE AND path < ?1)"
    " ORDER BY name COLLATE NOCASE DESC, path DESC LIMIT ?2",
    "SELECT path, size, mtime FROM (SELECT path, size, mtime, " NAME_SQL " AS name FROM books WHERE " FIRST_SQL ")"
    " WHERE ?1 = '' OR name > ?3 COLLATE NOCASE OR (name = ?3 COLLATE NOCASE AND path > ?1)"
    " ORDER BY name COLLATE NOCASE, path LIMIT ?2",
};

/* catalog_sorted's question and answer. */
typedef struct {
    /* The path it starts from, "" for an end. */
    const char *from;
    /* After it, not before. */
    bool forward;
    /* Where the books go, and how many may. */
    card_book_t *out;
    /* As said. */
    int n;
} sorted_t;

/* Of the book whose first file is at b->path: how many files it has and, for
   more than one, the size of them all and the newest one's time. SQLITE_OK or
   the error. */
static int whole_book(card_book_t *b) {
    size_t n = mp3_folder(b->path);
    b->files = 1;
    if (!n)
        return SQLITE_OK;
    sqlite3_stmt *s = NULL;
    int r = sqlite3_prepare_v2(db, "SELECT count(*), sum(size), max(mtime) FROM books WHERE path >= ?1"
                                   " AND path < rtrim(?1, '/') || '0' AND mp3_folder(path) = ?1", -1, &s, NULL);
    if (r == SQLITE_OK)
        r = sqlite3_bind_text(s, 1, b->path, (int)n, SQLITE_STATIC);
    if (r == SQLITE_OK && (r = sqlite3_step(s)) == SQLITE_ROW) {
        r = SQLITE_OK;
        if (sqlite3_column_int(s, 0) > 1) {
            b->files = sqlite3_column_int(s, 0);
            b->size = (uint64_t)sqlite3_column_int64(s, 1);
            modified_text((uint32_t)sqlite3_column_int64(s, 2), b->modified);
        }
    }
    sqlite3_finalize(s);
    return r;
}

/* The books of catalog_sorted: how many, -1 when it could not be asked. Its own
   statement, made and dropped each time; a failure is said, and is not taken
   for a failed catalogue (note_failed) - it may be memory this one question
   wants and the readers' do not. */
static int sorted_on_stack(void *arg) {
    sorted_t *q = arg;
    static card_book_t from;             /* static: 0.4 KB; core 0 alone */
    static char from_name[CARD_BOOK_PATH];
    sqlite3_stmt *s = NULL;
    snprintf(from.path, sizeof from.path, "%s", q->from);
    int got = 0, r = whole_book(&from);
    shown_name(from.path, from.files > 1, from_name, sizeof from_name);
    if (r == SQLITE_OK)
        r = sqlite3_prepare_v2(db, sorted_sql[q->forward], -1, &s, NULL);
    if (r == SQLITE_OK)
        r = sqlite3_bind_text(s, 1, q->from, -1, SQLITE_STATIC);
    if (r == SQLITE_OK)
        r = sqlite3_bind_int(s, 2, q->n);
    if (r == SQLITE_OK)
        r = sqlite3_bind_text(s, 3, from_name, -1, SQLITE_STATIC);
    while (r == SQLITE_OK && got < q->n && (r = sqlite3_step(s)) == SQLITE_ROW) {
        card_book_t *b = &q->out[q->forward ? got : q->n - 1 - got];
        snprintf(b->path, sizeof b->path, "%s", (const char *)sqlite3_column_text(s, 0));
        b->size = (uint64_t)sqlite3_column_int64(s, 1);
        modified_text((uint32_t)sqlite3_column_int64(s, 2), b->modified);
        got++;
        r = whole_book(b);
    }
    sqlite3_finalize(s);
    if (r != SQLITE_OK && r != SQLITE_DONE) {
        printf("books: the catalogue could not be asked for its books by name (SQLite %d)\n", r);
        return -1;
    }
    return got;
}

/* ---- core 0's side ------------------------------------------------------- */

/* True for SQLite's errors of a damaged file. */
static bool damaged(int r) {
    return r == SQLITE_CORRUPT || r == SQLITE_NOTADB;
}

/* The catalogue's files deleted (it is made again - not listed until a
   scan has filled it). False when the catalogue is still there. */
static bool delete_files(void) {
    remade = true;
    failed = 0;                          /* what failed is gone with them */
    card_lock();
    f_unlink(CAT_JOURNAL);
    FRESULT r = f_unlink(CAT_FILE);
    card_unlock();
    return r == FR_OK || r == FR_NO_FILE;
}

/* The scan dropped but the catalogue kept open (delivery 47): its
   changes rolled back, the books as they were still listed and served -
   a card full to the last cluster cannot take a new book's row, and
   should not lose the old ones for it. */
static void scan_drop(void);

/* The walk's folders closed. */
static void walk_end(void) {
    card_lock();
    while (level >= 0)
        f_closedir(&dirs[level--]);
    card_unlock();
}

/* The scan dropped, the catalogue kept (above). */
static void scan_drop(void) {
    walk_end();
    sqlport_call(rollback_on_stack, NULL);
}

/* Closes the catalogue, the scan going dropped. */
static void close_it(void) {
    if (level >= 0) {
        walk_end();
        sqlport_call(rollback_on_stack, NULL);
    }
    if (db)
        sqlport_call(close_on_stack, NULL);
}

/* Nothing failed, nothing made again: a card put in or taken out. */
static void forget(void) {
    failed = 0;
    again_tries = 0;
    remade = false;
}

/* Closes the catalogue (catalog.h). */
void catalog_close(void) {
    close_it();
    forget();
}

/* Closes and deletes it (catalog.h). */
bool catalog_erase(void) {
    close_it();
    bool gone = delete_files();
    forget();
    return gone;
}

/* Opens the catalogue and starts its scan (catalog_open, and again after
   damage or a failed read). */
static bool open_it(void) {
    close_it();
    if (!sqlport_ready())
        return false;
    int r = sqlport_call(open_on_stack, NULL);
    if (r != SQLITE_OK && !damaged(r)) {  /* out of memory, the card failing, full: left as it is (delivery 47) */
        printf("catalog: %s could not be opened (%d: %s)\n", CAT_FILE, r, sqlite3_errstr(r));
        sqlport_call(close_on_stack, NULL);
        return false;
    }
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
    looked = added = changed = unchanged = left_out = others = 0;
    largest[0] = '\0';
    largest_size = 0;
    path[0] = '\0';
    path_end[0] = 0;
    card_lock();
    FRESULT fr = f_opendir(&dirs[0], "/");
    card_unlock();
    if (fr != FR_OK) {
        printf("catalog: the card's root could not be read (FatFs %d)\n", fr);
        close_it();
        return false;
    }
    level = 0;
    scan_t0 = 0;                         /* set at the first step: the WiFi's join not counted (delivery 47) */
    printf("catalog: %s open, %d book%s - looking at the card for changes\n", CAT_FILE, book_total,
           book_total == 1 ? "" : "s");
    return true;
}

/* A damaged catalogue met by the scan: deleted and made again, the scan
   begun again. catalog_step's answer. */
static int make_again(void) {
    close_it();
    delete_files();
    if (open_it())
        return 0;
    note_failed(SQLITE_CANTOPEN);        /* tried again at the slot's next look */
    return -1;
}

/* Opens the catalogue and starts its scan (catalog.h). */
bool catalog_open(void) {
    forget();
    return open_it();
}

/* The catalogue is open and can be read (catalog.h). */
bool catalog_ready(void) {
    return db != NULL && !failed && !remade;
}

/* A read of it failed (catalog.h). */
bool catalog_failed(void) {
    return failed != 0;
}

/* Opened again after a failed read (catalog.h). */
void catalog_again(void) {
    if (!failed || again_tries >= CAT_AGAIN_MAX)
        return;
    again_tries++;
    int r = failed;
    close_it();
    if (damaged(r))
        delete_files();
    failed = open_it() ? 0 : r;
    if (failed && again_tries >= CAT_AGAIN_MAX)
        printf("catalog: opened again %d times and still not read - take the card out and put it in again\n",
               CAT_AGAIN_MAX);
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

/* An entry left out of the catalogue: counted, and the first
   CAT_LEFT_SAID of a scan named with why. */
static void leave_out(const char *what, const char *why) {
    if (left_out++ < CAT_LEFT_SAID)
        printf("catalog: LEFT OUT %s - %s\n", what, why);
}

/* True for the 8.3 name FatFs gives in place of a long name it could not
   hand over (over FF_LFN_BUF, 255 bytes of UTF-8 - some 85 Chinese or
   Japanese characters, 127 Cyrillic) when that name ended in .epub:
   "ABCDEF~1.EPU". Such a book is not seen as one (delivery 51: said). */
static bool is_cut_epub(const char *name) {
    size_t n = strlen(name);
    if (n < 5 || n > 12 || !strchr(name, '~'))
        return false;
    const char *e = name + n - 4;
    return e[0] == '.' && (e[1] | 0x20) == 'e' && (e[2] | 0x20) == 'p' && (e[3] | 0x20) == 'u';
}

/* What is listed (catalog.h). */
const char *catalog_type(const char *name) {
    static const struct {
        /* The name's end, lower case. */
        const char *end;
        /* Its type. */
        const char *type;
    } kinds[] = {{".epub", "application/epub+zip"}, {".m4b", "audio/mp4"},
                 {".m4a", "audio/mp4"}, {".mp3", "audio/mpeg"}};
    size_t n = strlen(name);
    for (size_t i = 0; i < sizeof kinds / sizeof kinds[0]; i++) {
        size_t e = strlen(kinds[i].end);
        if (n > e && strcasecmp(name + n - e, kinds[i].end) == 0)   /* more than its end alone */
            return kinds[i].type;
    }
    return NULL;
}

/* A file that is no book: counted, the first CAT_LEFT_SAID of a scan named -
   until delivery 73 nothing said why a file was not in the list. Not the
   panel's own files. */
static void not_a_book(const char *what) {
    const char *name = strrchr(what, '/');
    name = name ? name + 1 : what;
    if (strncmp(name, "picopanel", 9) == 0 || strncmp(name, "FILL", 4) == 0)
        return;
    if (others++ < CAT_LEFT_SAID)
        printf("catalog: not listed: %s\n", what);
}

/* A few entries of the scan (catalog.h). */
int catalog_step(void) {
    if (level < 0)
        return 0;
    if (scan_t0 == 0)
        scan_t0 = time_us_64();
    for (int n = 0; n < CAT_STEP && level >= 0; n++) {
        card_lock();
        FRESULT fr = f_readdir(&dirs[level], &info);
        card_unlock();
        if (fr != FR_OK) {
            printf("catalog: a folder could not be read (FatFs %d) - the scan dropped\n", fr);
            close_it();
            note_failed(SQLITE_IOERR);   /* opened again (delivery 59): was closed for good */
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
        if (len + 1 + name_len + 1 > sizeof path) {
            leave_out(info.fname, "its path is too long to walk");
            continue;                    /* too long a path: left out */
        }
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
                leave_out(path, "the folder could not be opened");
            } else {
                leave_out(path, "a folder deeper than the walk goes");
            }
        } else {
            if ((uint64_t)info.fsize > largest_size) {
                largest_size = (uint64_t)info.fsize;
                snprintf(largest, sizeof largest, "%s", path);
            }
            bool book = catalog_type(info.fname) != NULL;
            if (book && len + 1 + name_len + 1 <= CARD_BOOK_PATH) {
                seen_t b = {path, (uint64_t)info.fsize, ((uint32_t)info.fdate << 16) | info.ftime};
                int r = sqlport_call(seen_on_stack, &b);
                if (r != SQLITE_OK) {
                    printf("catalog: %s could not be kept (%d: %s) - the scan dropped\n", path, r, sqlite3_errstr(r));
                    if (damaged(r))
                        return make_again();
                    scan_drop();         /* the books as they were still served */
                    if (r == SQLITE_IOERR) {   /* its file is refused from here on: opened again */
                        note_failed(r);
                        return -1;
                    }
                    printf("catalog: %d book%s still listed as they were\n", book_total, book_total == 1 ? "" : "s");
                    return -1;
                }
            } else if (book) {
                leave_out(path, "a book's path is too long for the link");
            } else if (is_cut_epub(info.fname)) {
                leave_out(path, "a book's name is over 255 bytes (its short name shown)");
            } else {
                not_a_book(path);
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
        if (damaged(r))
            return make_again();
        sqlport_call(rollback_on_stack, NULL);   /* the walk is over already */
        if (r == SQLITE_IOERR) {         /* as above */
            note_failed(r);
            return -1;
        }
        printf("catalog: %d book%s still listed as they were\n", book_total, book_total == 1 ? "" : "s");
        return -1;
    }
    again_tries = 0;
    remade = false;                      /* whole: listed */
    printf("catalog: %d book%s in %d file%s - files: %lu new, %lu changed, %lu as they were, %d gone; "
           "%lu entries looked at in %.1f s\n",
           book_total, book_total == 1 ? "" : "s", file_total, file_total == 1 ? "" : "s", (unsigned long)added, (unsigned long)changed,
           (unsigned long)unchanged, removed, (unsigned long)looked, (double)(time_us_64() - scan_t0) / 1e6);
    if (others)
        printf("catalog: %lu other file%s not listed - only .epub, .m4b, .m4a and .mp3 are\n", (unsigned long)others,
               others == 1 ? "" : "s");
    if (left_out)
        printf("catalog: %lu LEFT OUT of it - a path over %d bytes, a name over 255, or a folder over %d deep "
               "(the first %d named above)\n", (unsigned long)left_out, CARD_BOOK_PATH - 1, CAT_DEPTH,
               CAT_LEFT_SAID);
    return 1;
}

/* A book's name (catalog.h). */
void catalog_name(const card_book_t *b, char *out, size_t cap) {
    shown_name(b->path, b->files > 1, out, cap);
}

/* Books by name (catalog.h). */
int catalog_sorted(const char *from, bool forward, card_book_t *out, int n) {
    if (!catalog_ready() || n <= 0)
        return -1;
    sorted_t q = {from ? from : "", forward, out, n};
    return sqlport_call(sorted_on_stack, &q);
}

/* A book by path (catalog.h). */
int catalog_find(const char *p, card_book_t *out) {
    if (!catalog_ready())
        return -1;
    find_t q = {p, out};
    return sqlport_call(find_on_stack, &q);
}

/* A walk begun (catalog.h). */
void *catalog_list_open(void) {
    sqlite3_stmt *s = NULL;
    if (!catalog_ready())
        return NULL;
    int r = sqlport_call(list_open_on_stack, &s);
    if (r != SQLITE_OK) {
        note_failed(r);
        return NULL;
    }
    return s;
}

/* The walk's next book (catalog.h). */
int catalog_list_next(void *it, card_book_t *out) {
    if (!it)
        return -1;
    next_t n = {(sqlite3_stmt *)it, out};
    return sqlport_call(list_next_on_stack, &n);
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
