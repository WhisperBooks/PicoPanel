/* sha256.h - SHA-256 and HMAC-SHA256 for the link's proofs (link.c;
   epubunum's notes/Link-protocol.md 12). NOT product code. Our own, from
   FIPS 180-4 and RFC 2104, as bookmanagerd has its own
   (common/uSha256.pas): checked against the test vectors at each start
   (sha256_self_test) - the link is not spoken when that fails. */

#ifndef SHA256_H
#define SHA256_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The bytes of a SHA-256 digest. */
#define SHA256_BYTES 32
/* The characters of a digest written as hex, its closing NUL included. */
#define SHA256_HEX_LEN 65

/* A SHA-256 being worked out. */
typedef struct {
    /* The state: eight words. */
    uint32_t h[8];
    /* The block being filled. */
    uint8_t block[64];
    /* Bytes in block. */
    size_t used;
    /* Bytes hashed so far. */
    uint64_t total;
} sha256_t;

/* Starts a SHA-256. */
void sha256_init(sha256_t *s);

/* Adds len bytes to it. */
void sha256_add(sha256_t *s, const void *data, size_t len);

/* Ends it: the digest into out. */
void sha256_end(sha256_t *s, uint8_t out[SHA256_BYTES]);

/* HMAC-SHA256 of text (text_len bytes) with key (key_len bytes), written
   as 64 lower-case hex digits and a NUL into hex - as the link's proofs
   are (the key: the ASCII bytes of the token's hex text). */
void hmac_sha256_hex(const void *key, size_t key_len, const void *text, size_t text_len,
                     char hex[SHA256_HEX_LEN]);

/* Runs FIPS 180-4's "abc", RFC 4231's case 2 and the link's two test
   vectors (Link-protocol.md 12a, 12c). True when all agree. */
bool sha256_self_test(void);

#endif
