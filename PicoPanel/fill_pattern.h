/* fill_pattern.h - the card fill's blocks (notes/spike.md 18, delivery
   43). NOT product code.

   THE OWNER (2026-12-17 15:16): the card written to the brim with known
   content, checked on Windows - "an example of this failing would be
   writing 8192 bytes [over and over] as if a fake card read a sector
   that didn't actually exist it could return the correct data - this
   must not be allowed". So EVERY 512-BYTE BLOCK OF THE FILL IS ITS OWN:

     0 -  7  "PPFILL01"
     8 - 15  the run's seed (random, once per card - FILL.TXT has it)
    16 - 23  the block's number from the fill's start (file * FILL_FILE_
             BYTES / 512 + its place in the file)
    24 - 27  the file's number (FILLnnnn.BIN)
    28 - 31  0
    32 - 511 60 numbers of splitmix64, started from the seed and the
             block's number

   all little-endian. A block from anywhere else - another place on the
   card (a fake card's wrap), another run, an unwritten one (0x00, 0xFF)
   - cannot match. The Presto's /fill writes them (card.c); tools/
   verify_fill.c reads them back. Plain C, no SDK: both include it. */

#ifndef FILL_PATTERN_H
#define FILL_PATTERN_H

#include <stdint.h>
#include <string.h>

/* Bytes of a block. */
#define FILL_BLOCK 512u
/* Bytes of each fill file but the last (FAT32 takes 4 GB less one at
   most); a test may build with a smaller one. */
#ifndef FILL_FILE_BYTES
#define FILL_FILE_BYTES 2147483648ull
#endif
/* The block's first bytes. */
#define FILL_MAGIC "PPFILL01"
/* The settings file of a fill, beside the files. */
#define FILL_MANIFEST "FILL.TXT"
/* Where the block's own numbers end and the pseudo-random bytes begin. */
#define FILL_HEAD 32u

/* splitmix64 (Steele, Lea and Flood; public domain): the next number of
   the state at s. */
static inline uint64_t fill_next(uint64_t *s) {
    uint64_t z = (*s += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

/* v into p, 8 bytes little-endian. */
static inline void fill_put64(uint8_t *p, uint64_t v) {
    for (int i = 0; i < 8; i++)
        p[i] = (uint8_t)(v >> (8 * i));
}

/* 8 bytes little-endian at p. */
static inline uint64_t fill_get64(const uint8_t *p) {
    uint64_t v = 0;
    for (int i = 7; i >= 0; i--)
        v = (v << 8) | p[i];
    return v;
}

/* Block number `block` of the fill with this seed, in file `file`, into
   b (FILL_BLOCK bytes). */
static inline void fill_block(uint8_t *b, uint64_t seed, uint64_t block, uint32_t file) {
    memcpy(b, FILL_MAGIC, 8);
    fill_put64(b + 8, seed);
    fill_put64(b + 16, block);
    fill_put64(b + 24, (uint64_t)file);   /* 24 - 27 the file, 28 - 31 0 */
    uint64_t s = seed ^ (block * 0xD1B54A32D192ED03ull);
    for (unsigned i = FILL_HEAD; i < FILL_BLOCK; i += 8)
        fill_put64(b + i, fill_next(&s));
}

#endif
