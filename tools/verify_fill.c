/* verify_fill.c - checks a card filled by the Presto's /fill (notes/
   spike.md 18, delivery 43), on Windows (or anywhere with C). NOT
   product code.

   Every 512-byte block of FILL0000.BIN, FILL0001.BIN, ... is compared
   with what /fill wrote there (spike/speedtest_c/fill_pattern.h, the one
   definition both use): its marker, the run's seed, its own number, its
   file and 480 pseudo-random bytes made from them. A block from another
   place on the card - a fake card's wrap - cannot pass, nor an unwritten
   one, nor one of another run. Each bad block is named (the first 20 in
   full), with a total at the end; exit code 0 when all is right.

     verify_fill E:\             the card in drive E
     verify_fill E:\ 4           only the first 4 GB (a quick look)

   Built (here, from Linux, for Windows):
     x86_64-w64-mingw32-gcc -O2 -std=c11 -Wall -Wextra -static -o verify_fill.exe verify_fill.c
   or with any C compiler on the PC (gcc, clang, MSVC's cl verify_fill.c). */

#define __USE_MINGW_ANSI_STDIO 1   /* MinGW: C99's printf (%llu) */
#define _POSIX_C_SOURCE 199309L    /* elsewhere: clock_gettime under -std=c11 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#endif

#include "../spike/speedtest_c/fill_pattern.h"

/* Bytes read at a time. */
#define READ_BYTES (1024u * 1024u)
/* Bad blocks told in full; the rest only counted. */
#define TELL_MAX 20u
/* Files looked for at most (as card.c's FILL_FILES_MAX). */
#define FILES_MAX 1000u

/* What is read. */
static uint8_t buf[READ_BYTES];
/* What should be there, a block. */
static uint8_t want[FILL_BLOCK];
/* Bad blocks found. */
static uint64_t bad;

/* Seconds since some fixed time (the rate's clock). */
static double now_s(void) {
#ifdef _WIN32
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)f.QuadPart;
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
#endif
}

/* dir and name joined into out (cap bytes). */
static void join(char *out, size_t cap, const char *dir, const char *name) {
    size_t n = strlen(dir);
    const char *sep = (n > 0 && (dir[n - 1] == '\\' || dir[n - 1] == '/')) ? "" : "/";
#ifdef _WIN32
    if (n == 2 && dir[1] == ':')         /* "E:" - the drive's root */
        sep = "\\";
#endif
    snprintf(out, cap, "%s%s%s", dir, sep, name);
}

/* True when the n bytes at p are all v. */
static int all(const uint8_t *p, size_t n, uint8_t v) {
    for (size_t i = 0; i < n; i++)
        if (p[i] != v)
            return 0;
    return 1;
}

/* Says what is wrong with block `block` (file `file`, at `pos` in it),
   which holds got (n bytes) where want should be. */
static void tell(uint32_t file, uint64_t pos, uint64_t block, const uint8_t *got, size_t n, uint64_t seed) {
    bad++;
    if (bad > TELL_MAX) {
        if (bad == TELL_MAX + 1)
            printf("  (more bad blocks - only counted from here)\n");
        return;
    }
    printf("  BAD: FILL%04u.BIN at %llu (block %llu): ", (unsigned)file, (unsigned long long)pos,
           (unsigned long long)block);
    if (all(got, n, 0x00))
        printf("all 0x00 - never written, or lost\n");
    else if (all(got, n, 0xFF))
        printf("all 0xFF - never written, or lost\n");
    else if (n >= FILL_HEAD && memcmp(got, FILL_MAGIC, 8) == 0) {
        uint64_t s = fill_get64(got + 8), b = fill_get64(got + 16), f = fill_get64(got + 24);
        if (s != seed)
            printf("a block of ANOTHER FILL (seed %016llx) - left from before\n", (unsigned long long)s);
        else if (b != block)
            printf("holds BLOCK %llu's data (file %llu) - the card gave another place's: A FAKE CARD WRAPS "
                   "like this\n", (unsigned long long)b, (unsigned long long)f);
        else {
            size_t diff = 0;
            for (size_t i = 0; i < n; i++)
                diff += got[i] != want[i];
            printf("its own header, but %u byte(s) of it wrong - damaged\n", (unsigned)diff);
        }
    } else
        printf("not a fill block at all\n");
}

/* Checks the fill in dir; the first limit bytes when limit > 0.
   Returns the exit code. */
static int check(const char *dir, uint64_t limit) {
    char path[1024];
    char text[512] = "";
    uint64_t seed = 0, complete = 0;
    int have_seed = 0;

    join(path, sizeof path, dir, FILL_MANIFEST);
    FILE *m = fopen(path, "rb");
    if (m) {
        size_t n = fread(text, 1, sizeof text - 1, m);
        text[n] = '\0';
        fclose(m);
        const char *s = strstr(text, "seed ");
        if (s && sscanf(s + 5, "%16llx", (unsigned long long *)&seed) == 1)
            have_seed = 1;
        const char *c = strstr(text, "complete ");
        if (c)
            complete = strtoull(c + 9, NULL, 10);
        printf("%s: seed %016llx, %s\n", FILL_MANIFEST, (unsigned long long)seed,
               complete ? "the fill COMPLETE" : "the fill NOT complete (stopped, or still going)");
    } else
        printf("%s not found - the seed taken from FILL0000.BIN's first block\n", FILL_MANIFEST);

    double t0 = now_s(), said = t0;
    uint64_t total = 0;
    uint32_t files = 0;
    for (uint32_t file = 0; file < FILES_MAX; file++) {
        char name[32];
        snprintf(name, sizeof name, "FILL%04u.BIN", (unsigned)file);
        join(path, sizeof path, dir, name);
        FILE *f = fopen(path, "rb");
        if (!f)
            break;
        files++;
        uint64_t pos = 0;
        for (;;) {
            size_t got = fread(buf, 1, sizeof buf, f);
            if (got == 0)
                break;
            if (!have_seed) {            /* no FILL.TXT: the first block's */
                if (got < FILL_HEAD || memcmp(buf, FILL_MAGIC, 8) != 0) {
                    printf("FILL0000.BIN does not begin with a fill block - not a /fill card\n");
                    fclose(f);
                    return 2;
                }
                seed = fill_get64(buf + 8);
                have_seed = 1;
                printf("seed %016llx (from the first block)\n", (unsigned long long)seed);
            }
            for (size_t i = 0; i < got; i += FILL_BLOCK) {
                size_t n = got - i < FILL_BLOCK ? got - i : FILL_BLOCK;   /* a cut last block */
                uint64_t block = ((uint64_t)file * FILL_FILE_BYTES + pos + i) / FILL_BLOCK;
                fill_block(want, seed, block, file);
                if (memcmp(buf + i, want, n) != 0)
                    tell(file, pos + i, block, buf + i, n, seed);
            }
            pos += got;
            total += got;
            if (now_s() - said >= 2.0) {
                said = now_s();
                printf("\r  %.1f GB checked, %.0f MB/s, %llu bad   ", (double)total / 1e9,
                       (double)total / 1e6 / (said - t0), (unsigned long long)bad);
                fflush(stdout);
            }
            if (limit && total >= limit)
                break;
        }
        fclose(f);
        if (limit && total >= limit)
            break;
        if (pos != FILL_FILE_BYTES) {    /* only the last file may be short */
            snprintf(name, sizeof name, "FILL%04u.BIN", (unsigned)(file + 1));
            join(path, sizeof path, dir, name);
            FILE *next = fopen(path, "rb");
            if (next) {
                fclose(next);
                printf("\n  BAD: FILL%04u.BIN is %llu bytes, not %llu, and another file follows it\n",
                       (unsigned)file, (unsigned long long)pos, (unsigned long long)FILL_FILE_BYTES);
                bad++;
            }
        }
    }
    double secs = now_s() - t0;
    printf("\r%u file(s), %llu bytes (%.2f GB) checked in %.0f s (%.0f MB/s)            \n", (unsigned)files,
           (unsigned long long)total, (double)total / 1e9, secs, secs > 0 ? (double)total / 1e6 / secs : 0.0);
    if (files == 0) {
        printf("no FILL0000.BIN in %s\n", dir);
        return 2;
    }
    if (!limit && complete && complete != total) {
        printf("  BAD: %s says %llu bytes were written, the files hold %llu\n", FILL_MANIFEST,
               (unsigned long long)complete, (unsigned long long)total);
        bad++;
    }
#ifdef _WIN32
    {
        ULARGE_INTEGER avail, size, free_bytes;
        char root[8];
        snprintf(root, sizeof root, "%.2s\\", dir);
        if (dir[1] == ':' && GetDiskFreeSpaceExA(root, &avail, &size, &free_bytes))
            printf("the card: %.2f GB, %.2f GB free - the fill covers %.1f %%\n", (double)size.QuadPart / 1e9,
                   (double)free_bytes.QuadPart / 1e9, size.QuadPart ? 100.0 * (double)total / (double)size.QuadPart : 0.0);
    }
#endif
    if (bad) {
        printf("FAILED: %llu fault(s)\n", (unsigned long long)bad);
        return 1;
    }
    printf("PASSED: every block is the one written there%s\n", limit ? " (as far as checked)" : "");
    return 0;
}

/* verify_fill <folder or drive> [GB]. */
int main(int argc, char **argv) {
    if (argc < 2 || argc > 3) {
        printf("verify_fill <the card's drive or folder> [GB to check]\n"
               "  checks the files the Presto's /fill wrote (FILL.TXT, FILL0000.BIN, ...)\n");
        return 2;
    }
    uint64_t limit = argc == 3 ? (uint64_t)(strtod(argv[2], NULL) * 1e9) : 0;
    return check(argv[1], limit);
}
