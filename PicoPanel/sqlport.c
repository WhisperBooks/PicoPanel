/* sqlport.c - SQLite on the Presto (sqlport.h; notes/spike.md 19,
   delivery 46). NOT product code yet - the catalogue's ground.

   SQLite (lib/sqlite, the amalgamation, vendored) built with
   SQLITE_OS_OTHER: it has no file system or memory of its own, so this
   gives it
   - ITS FILES over FatFs (a VFS, "picopanel"): every FatFs call under
     card_lock(), so core 0's SQLite and core 1's stream share the card;
     every byte through bounce[] in SRAM and FatFs's FIL objects in SRAM
     too - the card's driver moves data by DMA, and PSRAM (where SQLite's
     pages are) sits behind the XIP cache, which DMA would not keep
     right; no locks (one user: SQLite's exclusive mode); temporary
     files in memory (SQLITE_TEMP_STORE 3);
   - ITS MEMORY: memsys5 over SQL_HEAP_BYTES of PSRAM (SQLITE_CONFIG_HEAP)
     - nothing from the C heap's small SRAM; on the Pico 2 W, with no
     PSRAM, a smaller pool in SRAM (SQL_PSRAM 0, delivery 47);
   - ITS OWN STACK: core 0's is 4 KB, the whole of its scratch bank
     (2 KB until delivery 51), and cannot grow; SQLite's deepest frames
     are some 750 bytes and it recurses, so every call into it goes
     through sqlport_call, which moves the stack pointer onto sql_stack
     (SQL_STACK_BYTES of SRAM) and sets the Cortex-M33's stack limit
     (MSPLIM) at its bottom - an overflow is a fault, not memory
     overwritten: the crash handler says it (CFSR bit 20) since it
     takes the limit off before it uses the stack itself (main.c's
     crash_isr, delivery 51). The caller's own limit (main.c's
     stack_guard) is kept and put back. */

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "pico/rand.h"
#include "ff.h"
#include "sqlite3.h"

#include "card.h"
#include "clock.h"
#include "sqlport.h"

#ifndef SQL_HEAP_BYTES
#if SQL_PSRAM
/* SQLite's memory, in PSRAM. */
#define SQL_HEAP_BYTES (4u * 1024u * 1024u)
#else
/* SQLite's memory, in SRAM: what the Pico 2 W can spare (delivery 47;
   notes/spike.md 19 says how many books it holds) - besides its pages,
   below. */
#define SQL_HEAP_BYTES (40u * 1024u)
#endif
#endif
#if SQL_PSRAM
/* The biggest page a catalogue may have here: any (SQLite's own limit). */
#define SQL_PAGE_MAX 65536
#else
/* The biggest page a catalogue may have here: 1 KB (the Pico 2 W). A
   scan holds some 16 pages at once (SQLite keeps 10 at least for each
   database, and the temporary table has its own) - at 4 KB that is
   more than the Pico 2 W can spare; a catalogue made with bigger pages
   (on the Presto) is made again here (catalog.c). */
#define SQL_PAGE_MAX 1024
#endif
#if !SQL_PSRAM
#ifndef SQL_PAGES_BYTES
/* SQLite's pages in SRAM (the Pico 2 W): a pool of their own, each slot
   a page (SQL_PAGE_MAX) and its header exactly - in memsys5 a page and
   its header take the next power of two up, and SQLite's first ask is
   20 pages at once (the PC check, delivery 47). Past these, pages come
   from the pool above. */
#define SQL_PAGES_BYTES (24u * 1024u)
#endif
#endif
/* SQLite's stack, in SRAM. */
#define SQL_STACK_BYTES (16u * 1024u)
/* Files SQLite may have open at once (the database and its journal, and
   one spare). */
#define SQL_FILES 3
/* Bytes moved through bounce[] at a time (a page of SQLite's). */
#define SQL_BOUNCE 4096u
/* Bytes of a file's name kept (the card's root, short names). */
#define SQL_NAME 64

/* SQLite's memory (memsys5's pool). */
#if SQL_PSRAM && defined(__arm__)
static uint8_t sql_heap[SQL_HEAP_BYTES] __attribute__((section(".psram_uninitialised.sqlite"), aligned(8)));
#else
static uint8_t sql_heap[SQL_HEAP_BYTES] __attribute__((aligned(8)));
#endif
#if !SQL_PSRAM
/* The page slots (above). */
static uint8_t sql_pages[SQL_PAGES_BYTES] __attribute__((aligned(8)));
#endif
/* SQLite's stack. */
static uint8_t sql_stack[SQL_STACK_BYTES] __attribute__((aligned(8)));
/* Running on sql_stack now (a call from inside SQLite's own code goes
   straight through). */
static bool on_sql_stack;
/* FatFs's file objects for SQLite (in SRAM: the driver's DMA). */
static FIL sql_fil[SQL_FILES];
/* sql_fil[i] is in use. */
static bool sql_fil_used[SQL_FILES];
/* Every read and write passes through here (in SRAM: the driver's DMA). */
static uint8_t bounce[SQL_BOUNCE] __attribute__((aligned(4)));
/* SQLite was started. */
static bool started;
/* Called at each read and write (main.c's watchdog feed - a long commit
   must not look like a stopped main loop); NULL when none. */
static void (*tick)(void);

/* An open file of SQLite's. */
typedef struct {
    /* SQLite's part (its methods). */
    sqlite3_file base;
    /* Its FIL: sql_fil[fil]. */
    int fil;
    /* Its name, for SQLITE_OPEN_DELETEONCLOSE. */
    char name[SQL_NAME];
    /* Deleted when closed. */
    bool delete_on_close;
} pp_file;

/* sql_switch(fn, arg, top, bottom): fn(arg) on the stack from top down
   to bottom (MSPLIM), the caller's stack and limit put back after. */
int sql_switch(int (*fn)(void *), void *arg, void *top, void *bottom);
#ifndef __arm__
/* A PC build (notes/spike.md 19's check of this file with FatFs on a card
   image): no stack to switch. */
int sql_switch(int (*fn)(void *), void *arg, void *top, void *bottom) {
    (void)top;
    (void)bottom;
    return fn(arg);
}
#else
__asm__(
    ".text\n"
    ".global sql_switch\n"
    ".type sql_switch, %function\n"
    ".thumb_func\n"
    "sql_switch:\n"
    "    push {r4, r5, r6, lr}\n"
    "    mrs r4, msplim\n"            /* the caller's limit */
    "    mov r5, sp\n"                /* the caller's stack */
    "    movs r6, #0\n"
    "    msr msplim, r6\n"            /* no limit while moving */
    "    mov sp, r2\n"
    "    msr msplim, r3\n"            /* the new stack's bottom */
    "    push {r4, r5}\n"             /* kept on the new stack (8 bytes: aligned) */
    "    mov r6, r0\n"
    "    mov r0, r1\n"
    "    blx r6\n"
    "    pop {r4, r5}\n"
    "    movs r6, #0\n"
    "    msr msplim, r6\n"
    "    mov sp, r5\n"
    "    msr msplim, r4\n"
    "    pop {r4, r5, r6, pc}\n"
    ".size sql_switch, .-sql_switch\n");
#endif

/* Runs fn(arg) on SQLite's stack (sqlport.h). */
int sqlport_call(int (*fn)(void *), void *arg) {
    if (on_sql_stack)
        return fn(arg);
    on_sql_stack = true;
    int r = sql_switch(fn, arg, sql_stack + SQL_STACK_BYTES, sql_stack);
    on_sql_stack = false;
    return r;
}

/* ---- the files ------------------------------------------------------------ */

/* FatFs's result as SQLite's error, err for a failure of that kind. */
static int sql_err(FRESULT r, int err) {
    return r == FR_OK ? SQLITE_OK : err;
}

/* xClose. */
static int pp_close(sqlite3_file *f) {
    pp_file *p = (pp_file *)f;
    if (p->fil < 0)
        return SQLITE_OK;
    card_lock();
    FRESULT r = f_close(&sql_fil[p->fil]);
    if (p->delete_on_close)
        f_unlink(p->name);
    card_unlock();
    sql_fil_used[p->fil] = false;
    p->fil = -1;
    return sql_err(r, SQLITE_IOERR_CLOSE);
}

/* xRead: amt bytes at off into buf, through bounce[]; a short read
   filled with zeros (as SQLite asks). */
static int pp_read(sqlite3_file *f, void *buf, int amt, sqlite3_int64 off) {
    pp_file *p = (pp_file *)f;
    FIL *fil = &sql_fil[p->fil];
    uint8_t *out = buf;
    int done = 0;
    if (tick)
        tick();
    card_lock();
    FRESULT r = f_lseek(fil, (FSIZE_t)off);
    while (r == FR_OK && done < amt) {
        UINT want = (UINT)(amt - done) < SQL_BOUNCE ? (UINT)(amt - done) : SQL_BOUNCE, got = 0;
        r = f_read(fil, bounce, want, &got);
        if (r != FR_OK)
            break;
        memcpy(out + done, bounce, got);
        done += (int)got;
        if (got < want)
            break;                       /* the file's end */
    }
    card_unlock();
    if (r != FR_OK)
        return SQLITE_IOERR_READ;
    if (done < amt) {
        memset(out + done, 0, (size_t)(amt - done));
        return SQLITE_IOERR_SHORT_READ;
    }
    return SQLITE_OK;
}

/* xWrite: amt bytes of buf at off, through bounce[]. */
static int pp_write(sqlite3_file *f, const void *buf, int amt, sqlite3_int64 off) {
    pp_file *p = (pp_file *)f;
    FIL *fil = &sql_fil[p->fil];
    const uint8_t *in = buf;
    int done = 0;
    if (tick)
        tick();
    card_lock();
    FRESULT r = f_lseek(fil, (FSIZE_t)off);
    while (r == FR_OK && done < amt) {
        UINT n = (UINT)(amt - done) < SQL_BOUNCE ? (UINT)(amt - done) : SQL_BOUNCE, put = 0;
        memcpy(bounce, in + done, n);
        r = f_write(fil, bounce, n, &put);
        if (r == FR_OK && put < n)
            r = FR_DENIED;               /* the card is full */
        done += (int)put;
    }
    card_unlock();
    return r == FR_DENIED ? SQLITE_FULL : sql_err(r, SQLITE_IOERR_WRITE);
}

/* xTruncate. */
static int pp_truncate(sqlite3_file *f, sqlite3_int64 size) {
    pp_file *p = (pp_file *)f;
    card_lock();
    FRESULT r = f_lseek(&sql_fil[p->fil], (FSIZE_t)size);
    if (r == FR_OK)
        r = f_truncate(&sql_fil[p->fil]);
    if (r == FR_OK)                      /* the folder's entry put right at once (a card pulled */
        r = f_sync(&sql_fil[p->fil]);    /* before the next sync would leave it and the FAT apart) */
    card_unlock();
    return sql_err(r, SQLITE_IOERR_TRUNCATE);
}

/* xSync. */
static int pp_sync(sqlite3_file *f, int flags) {
    (void)flags;
    pp_file *p = (pp_file *)f;
    card_lock();
    FRESULT r = f_sync(&sql_fil[p->fil]);
    card_unlock();
    return sql_err(r, SQLITE_IOERR_FSYNC);
}

/* xFileSize. */
static int pp_size(sqlite3_file *f, sqlite3_int64 *size) {
    pp_file *p = (pp_file *)f;
    *size = (sqlite3_int64)f_size(&sql_fil[p->fil]);
    return SQLITE_OK;
}

/* xLock, xUnlock: nothing - one user (SQLite's exclusive mode). */
static int pp_lock(sqlite3_file *f, int level) {
    (void)f;
    (void)level;
    return SQLITE_OK;
}

/* xCheckReservedLock: none held by anyone else. */
static int pp_reserved(sqlite3_file *f, int *out) {
    (void)f;
    *out = 0;
    return SQLITE_OK;
}

/* xFileControl: none known. */
static int pp_control(sqlite3_file *f, int op, void *arg) {
    (void)f;
    (void)op;
    (void)arg;
    return SQLITE_NOTFOUND;
}

/* xSectorSize: the card's. */
static int pp_sector(sqlite3_file *f) {
    (void)f;
    return 512;
}

/* xDeviceCharacteristics: none promised (the safest). */
static int pp_device(sqlite3_file *f) {
    (void)f;
    return 0;
}

/* An open file's methods. */
static const sqlite3_io_methods pp_io = {
    1, pp_close, pp_read, pp_write, pp_truncate, pp_sync, pp_size, pp_lock, pp_lock,
    pp_reserved, pp_control, pp_sector, pp_device,
    NULL, NULL, NULL, NULL, NULL, NULL};

/* ---- the VFS -------------------------------------------------------------- */

/* xOpen: name on the card; no name (a temporary file) is refused - those
   are in memory (SQLITE_TEMP_STORE 3). */
static int pp_open(sqlite3_vfs *vfs, const char *name, sqlite3_file *f, int flags, int *out_flags) {
    (void)vfs;
    pp_file *p = (pp_file *)f;
    memset(p, 0, sizeof *p);
    p->fil = -1;
    if (!name || strlen(name) >= SQL_NAME)
        return SQLITE_CANTOPEN;
    int slot = -1;
    for (int i = 0; i < SQL_FILES; i++)
        if (!sql_fil_used[i]) {
            slot = i;
            break;
        }
    if (slot < 0)
        return SQLITE_CANTOPEN;
    BYTE mode = (flags & SQLITE_OPEN_READONLY) ? FA_READ : (FA_READ | FA_WRITE);
    if (flags & SQLITE_OPEN_CREATE)
        mode |= FA_OPEN_ALWAYS;
    card_lock();
    FRESULT r = f_open(&sql_fil[slot], name, mode);
    card_unlock();
    if (r != FR_OK)
        return SQLITE_CANTOPEN;
    sql_fil_used[slot] = true;
    p->fil = slot;
    snprintf(p->name, sizeof p->name, "%s", name);
    p->delete_on_close = (flags & SQLITE_OPEN_DELETEONCLOSE) != 0;
    p->base.pMethods = &pp_io;
    if (out_flags)
        *out_flags = flags;
    return SQLITE_OK;
}

/* xDelete. */
static int pp_delete(sqlite3_vfs *vfs, const char *name, int sync_dir) {
    (void)vfs;
    (void)sync_dir;
    card_lock();
    FRESULT r = f_unlink(name);
    card_unlock();
    if (r == FR_NO_FILE)
        return SQLITE_IOERR_DELETE_NOENT;
    return sql_err(r, SQLITE_IOERR_DELETE);
}

/* xAccess: whether name is there (read and write alike). */
static int pp_access(sqlite3_vfs *vfs, const char *name, int what, int *out) {
    (void)vfs;
    (void)what;
    FILINFO info;
    card_lock();
    *out = f_stat(name, &info) == FR_OK;
    card_unlock();
    return SQLITE_OK;
}

/* xFullPathname: the name as given, from the card's root. */
static int pp_full(sqlite3_vfs *vfs, const char *name, int n, char *out) {
    (void)vfs;
    snprintf(out, (size_t)n, "%s%s", name[0] == '/' ? "" : "/", name);
    return SQLITE_OK;
}

/* xRandomness: the RP2350's TRNG. */
static int pp_random(sqlite3_vfs *vfs, int n, char *out) {
    (void)vfs;
    for (int i = 0; i < n; i += 4) {
        uint32_t v = get_rand_32();
        for (int j = 0; j < 4 && i + j < n; j++)
            out[i + j] = (char)(v >> (8 * j));
    }
    return n;
}

/* xSleep. */
static int pp_sleep(sqlite3_vfs *vfs, int us) {
    (void)vfs;
    sleep_us((uint64_t)us);
    return us;
}

/* xCurrentTimeInt64: the Julian day in ms (the epoch when NTP has not
   answered yet). */
static int pp_time64(sqlite3_vfs *vfs, sqlite3_int64 *out) {
    (void)vfs;
    *out = 210866760000000LL + (sqlite3_int64)(clock_utc_us(time_us_64()) / 1000u);
    return SQLITE_OK;
}

/* xCurrentTime: the same as a day number. */
static int pp_time(sqlite3_vfs *vfs, double *out) {
    sqlite3_int64 ms;
    pp_time64(vfs, &ms);
    *out = (double)ms / 86400000.0;
    return SQLITE_OK;
}

/* xGetLastError: nothing kept. */
static int pp_last_error(sqlite3_vfs *vfs, int n, char *out) {
    (void)vfs;
    if (n > 0)
        out[0] = '\0';
    return 0;
}

/* The VFS. */
static sqlite3_vfs pp_vfs = {
    2, sizeof(pp_file), SQL_NAME, NULL, "picopanel", NULL,
    pp_open, pp_delete, pp_access, pp_full,
    NULL, NULL, NULL, NULL,
    pp_random, pp_sleep, pp_time, pp_last_error, pp_time64,
    NULL, NULL, NULL};

/* SQLite's: called by sqlite3_initialize (SQLITE_OS_OTHER) - the VFS. */
int sqlite3_os_init(void) {
    return sqlite3_vfs_register(&pp_vfs, 1);
}

/* SQLite's: called by sqlite3_shutdown. */
int sqlite3_os_end(void) {
    return SQLITE_OK;
}

/* SQLite's memory set and SQLite started - on its stack. */
static int start_on_stack(void *arg) {
    (void)arg;
    int r = sqlite3_config(SQLITE_CONFIG_HEAP, sql_heap, (int)SQL_HEAP_BYTES, 64);
#if !SQL_PSRAM
    /* no lookaside in a small pool (delivery 47): its block, some 48 KB
       a connection, is a quick-allocation cache SQLite can do without */
    if (r == SQLITE_OK)
        r = sqlite3_config(SQLITE_CONFIG_LOOKASIDE, 0, 0);
    /* the pages in their own slots (above): a slot is a page and
       SQLite's header for it, rounded to 8 bytes */
    int hdr = 0;
    if (r == SQLITE_OK)
        r = sqlite3_config(SQLITE_CONFIG_PCACHE_HDRSZ, &hdr);
    int slot = (SQL_PAGE_MAX + hdr + 7) & ~7;
    if (r == SQLITE_OK)
        r = sqlite3_config(SQLITE_CONFIG_PAGECACHE, sql_pages, slot, (int)(SQL_PAGES_BYTES / (unsigned)slot));
#endif
    if (r == SQLITE_OK)
        r = sqlite3_config(SQLITE_CONFIG_MEMSTATUS, 1);   /* the pool's high-water mark, for /log */
    if (r == SQLITE_OK)
        r = sqlite3_initialize();
    return r;
}

/* Starts SQLite (sqlport.h). */
bool sqlport_start(void) {
    if (started)
        return true;
    int r = sqlport_call(start_on_stack, NULL);
    if (r != SQLITE_OK) {
        printf("sqlite: not started (%d)\n", r);
        return false;
    }
    started = true;
#if SQL_PSRAM
    printf("sqlite: %s started - %u KB of PSRAM, its own %u KB stack\n", sqlite3_libversion(),
           (unsigned)(SQL_HEAP_BYTES >> 10), (unsigned)(SQL_STACK_BYTES >> 10));
#else
    printf("sqlite: %s started - %u KB of SRAM and %u KB for pages, its own %u KB stack\n",
           sqlite3_libversion(), (unsigned)(SQL_HEAP_BYTES >> 10), (unsigned)(SQL_PAGES_BYTES >> 10),
           (unsigned)(SQL_STACK_BYTES >> 10));
#endif
    return true;
}

/* The page cache's size (sqlport.h): a quarter of SQLite's memory, up
   to 1 MB. */
int sqlport_cache_kb(void) {
    unsigned kb = (unsigned)(SQL_HEAP_BYTES >> 12);
    return kb > 1024u ? 1024 : (int)kb;
}

/* The biggest page a catalogue may have here (sqlport.h). */
int sqlport_page_max(void) {
    return SQL_PAGE_MAX;
}

/* SQLite started (sqlport.h). */
bool sqlport_ready(void) {
    return started;
}

/* The tick at each read and write (sqlport.h). */
void sqlport_set_tick(void (*fn)(void)) {
    tick = fn;
}
