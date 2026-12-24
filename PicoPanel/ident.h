/* ident.h - WHO THE PANEL IS, in the board's own flash (delivery 117;
   epubunum's notes/Link-libraries.md 3, 9): its id, its nick and the readers
   paired with it. On the card until then (/picopanel-link.txt): two panels'
   cards swapped, and the panels were swapped. NOT product code.

   WHERE: two sectors of 4 KB just below store.h's two, written in turn, so a
   save cut short leaves the one before. Not in store.h's own: that is nearly
   full, and firmware from before erases its whole sector when it saves.

   The tokens are kept as they are, as store.h's passwords. NEVER PRINTED. */

#ifndef IDENT_H
#define IDENT_H

#include <stdbool.h>
#include <stdint.h>

/* Readers paired at most. */
#define IDENT_PAIRS 8
/* Bytes of an id, its closing NUL included. */
#define IDENT_ID_LEN 37
/* Bytes of the nick, its closing NUL included. */
#define IDENT_NICK_LEN 33
/* Bytes of a token, its closing NUL included. */
#define IDENT_TOKEN_LEN 129
/* Bytes of a reader's name, its closing NUL included. */
#define IDENT_NAME_LEN 81

/* A reader paired. */
typedef struct {
    /* Its id. */
    char id[IDENT_ID_LEN];
    /* The token (the key of its proofs). */
    char token[IDENT_TOKEN_LEN];
    /* Its name. */
    char name[IDENT_NAME_LEN];
} ident_pair_t;

/* What is kept. */
typedef struct {
    /* The panel's id ("": none yet). */
    char id[IDENT_ID_LEN];
    /* Its nick ("": none). */
    char nick[IDENT_NICK_LEN];
    /* Entries of pairs. */
    uint32_t count;
    /* The readers paired, the oldest first. */
    ident_pair_t pairs[IDENT_PAIRS];
} ident_t;

/* What the flash holds, read where it lies: good until the next ident_save or
   ident_erase. NULL when nothing whole is kept - a new panel, or one after a
   factory reset. */
const ident_t *ident_kept(void);

/* Writes who to flash and reads it back. THE SCREEN MUST BE OFF, as for
   store_save. Never inside lwIP's callbacks. False when it could not: what was
   kept before is as it was. */
bool ident_save(const ident_t *who);

/* Erases both sectors (the factory reset). The screen off, as above. False
   when something may be left. */
bool ident_erase(void);

#endif
