/* sha256.c - SHA-256 and HMAC-SHA256 (sha256.h). NOT product code. */

#include <string.h>

#include "sha256.h"

/* SHA-256's round constants (FIPS 180-4 4.2.2). */
static const uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};

/* A 32-bit word turned right by n bits. */
static inline uint32_t ror(uint32_t x, unsigned n) {
    return (x >> n) | (x << (32u - n));
}

/* Hashes the 64-byte block into the state (FIPS 180-4 6.2.2). */
static void sha256_block(sha256_t *s, const uint8_t *b) {
    uint32_t w[64];
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t)b[4 * i] << 24 | (uint32_t)b[4 * i + 1] << 16 |
               (uint32_t)b[4 * i + 2] << 8 | (uint32_t)b[4 * i + 3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = s->h[0], bb = s->h[1], c = s->h[2], d = s->h[3];
    uint32_t e = s->h[4], f = s->h[5], g = s->h[6], h = s->h[7];
    for (int i = 0; i < 64; i++) {
        uint32_t t1 = h + (ror(e, 6) ^ ror(e, 11) ^ ror(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
        uint32_t t2 = (ror(a, 2) ^ ror(a, 13) ^ ror(a, 22)) + ((a & bb) ^ (a & c) ^ (bb & c));
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = bb;
        bb = a;
        a = t1 + t2;
    }
    s->h[0] += a;
    s->h[1] += bb;
    s->h[2] += c;
    s->h[3] += d;
    s->h[4] += e;
    s->h[5] += f;
    s->h[6] += g;
    s->h[7] += h;
}

/* Starts a SHA-256 (sha256.h). */
void sha256_init(sha256_t *s) {
    static const uint32_t start[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                      0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    memcpy(s->h, start, sizeof start);
    s->used = 0;
    s->total = 0;
}

/* Adds bytes (sha256.h). */
void sha256_add(sha256_t *s, const void *data, size_t len) {
    const uint8_t *p = data;
    s->total += len;
    while (len > 0) {
        size_t n = 64 - s->used;
        if (n > len)
            n = len;
        memcpy(s->block + s->used, p, n);
        s->used += n;
        p += n;
        len -= n;
        if (s->used == 64) {
            sha256_block(s, s->block);
            s->used = 0;
        }
    }
}

/* Ends it (sha256.h): the padding, the length, the digest. */
void sha256_end(sha256_t *s, uint8_t out[SHA256_BYTES]) {
    uint64_t bits = s->total * 8u;
    uint8_t pad = 0x80;
    sha256_add(s, &pad, 1);
    pad = 0;
    while (s->used != 56)
        sha256_add(s, &pad, 1);
    uint8_t len[8];
    for (int i = 0; i < 8; i++)
        len[i] = (uint8_t)(bits >> (56 - 8 * i));
    sha256_add(s, len, 8);
    for (int i = 0; i < 8; i++) {
        out[4 * i] = (uint8_t)(s->h[i] >> 24);
        out[4 * i + 1] = (uint8_t)(s->h[i] >> 16);
        out[4 * i + 2] = (uint8_t)(s->h[i] >> 8);
        out[4 * i + 3] = (uint8_t)s->h[i];
    }
}

/* HMAC-SHA256 as hex (sha256.h; RFC 2104). */
void hmac_sha256_hex(const void *key, size_t key_len, const void *text, size_t text_len,
                     char hex[SHA256_HEX_LEN]) {
    uint8_t k[64] = {0};
    uint8_t pad[64];
    uint8_t inner[SHA256_BYTES];
    uint8_t mac[SHA256_BYTES];
    sha256_t s;
    if (key_len > 64) {                  /* a long key is hashed first */
        sha256_init(&s);
        sha256_add(&s, key, key_len);
        sha256_end(&s, k);
    } else {
        memcpy(k, key, key_len);
    }
    for (int i = 0; i < 64; i++)
        pad[i] = k[i] ^ 0x36u;
    sha256_init(&s);
    sha256_add(&s, pad, 64);
    sha256_add(&s, text, text_len);
    sha256_end(&s, inner);
    for (int i = 0; i < 64; i++)
        pad[i] = k[i] ^ 0x5cu;
    sha256_init(&s);
    sha256_add(&s, pad, 64);
    sha256_add(&s, inner, SHA256_BYTES);
    sha256_end(&s, mac);
    static const char digits[] = "0123456789abcdef";
    for (int i = 0; i < SHA256_BYTES; i++) {
        hex[2 * i] = digits[mac[i] >> 4];
        hex[2 * i + 1] = digits[mac[i] & 15u];
    }
    hex[64] = '\0';
}

/* One HMAC test: the key and text as given against the hex expected. */
static bool hmac_test(const char *key, const char *text, const char *want) {
    char hex[SHA256_HEX_LEN];
    hmac_sha256_hex(key, strlen(key), text, strlen(text), hex);
    return strcmp(hex, want) == 0;
}

/* The tests (sha256.h). */
bool sha256_self_test(void) {
    uint8_t d[SHA256_BYTES];
    sha256_t s;
    static const uint8_t abc[SHA256_BYTES] = {
        0xba, 0x78, 0x16, 0xbf, 0x8f, 0x01, 0xcf, 0xea, 0x41, 0x41, 0x40, 0xde, 0x5d, 0xae, 0x22, 0x23,
        0xb0, 0x03, 0x61, 0xa3, 0x96, 0x17, 0x7a, 0x9c, 0xb4, 0x10, 0xff, 0x61, 0xf2, 0x00, 0x15, 0xad};
    sha256_init(&s);
    sha256_add(&s, "abc", 3);
    sha256_end(&s, d);
    if (memcmp(d, abc, sizeof d) != 0)
        return false;
    /* RFC 4231, test case 2 */
    if (!hmac_test("Jefe", "what do ya want for nothing?",
                   "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843"))
        return false;
    /* Link-protocol.md 12a: the server's proof */
    if (!hmac_test("0123456789abcdef0123456789abcdef",
                   "link2 server 6f1d2c3b-aaaa-4bbb-8ccc-0123456789ab "
                   "9e8d7c6b-1111-4222-8333-444455556666 00112233445566778899aabbccddeeff "
                   "192.168.1.20:47821",
                   "7915ec905401e944dcb83a1d635d4e8951dd68c0920099a72f935adbe37e1099"))
        return false;
    /* Link-protocol.md 12c: a ticket's token, then its proof */
    char token[SHA256_HEX_LEN];
    const char *secret = "00112233445566778899aabbccddeeff00112233445566778899aabbccddeeff";
    const char *text = "link2 token 6f1d2c3b-aaaa-4bbb-8ccc-0123456789ab 9e8d7c6b-1111-4222-8333-444455556666";
    hmac_sha256_hex(secret, strlen(secret), text, strlen(text), token);
    token[32] = '\0';
    if (strcmp(token, "d84d1dbd54a5a108ed1afd1f24a88a6e") != 0)
        return false;
    return hmac_test(token, "link2 paired 00112233445566778899aabbccddeeff",
                     "7a3591828e83e390705c261ccb03383deac9cbced6f1044789b8ab12915b8ccf");
}
