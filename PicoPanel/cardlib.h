/* cardlib.h - THE CARD'S LIBRARY FILE (delivery 117; epubunum's
   notes/Link-libraries.md 4): /.epubunum-library in the card's top folder, the
   library's id and its name. The id is the card's and goes with it from panel
   to panel; nothing of the panel's is in it. NOT product code.

   "NOT THERE" IS NOT "COULD NOT BE READ": an id is made only where there is
   certainly no file. Until 117 one failed read of the card's settings file had
   it written over. */

#ifndef CARDLIB_H
#define CARDLIB_H

#include <stdbool.h>
#include <stddef.h>

/* Bytes of a library's id, its closing NUL included. */
#define CARDLIB_ID_LEN 37
/* Bytes of its name, its closing NUL included. */
#define CARDLIB_NAME_LEN 33

/* How the card's library stands. */
typedef enum {
    /* No card that is read. */
    CARDLIB_NONE = 0,
    /* Its id is known: it is served. */
    CARDLIB_GOOD,
    /* The file could not be read: tried again (cardlib_step). */
    CARDLIB_UNREAD,
    /* There is a file, and no id in it: left as it is until its owner says. */
    CARDLIB_DAMAGED,
    /* There is none, and it could not be written. */
    CARDLIB_UNWRITTEN
} cardlib_state_t;

/* A card was mounted, taken out, swapped or formatted: its file read, or made
   when there is certainly none. Core 0, no stream going. */
void cardlib_look(void);

/* Each time round the main loop: a file not read, or not written, tried again
   a few seconds later. True when the state changed. */
bool cardlib_step(void);

/* How it stands. */
cardlib_state_t cardlib_state(void);

/* The library's id; "" unless CARDLIB_GOOD. */
const char *cardlib_id(void);

/* Its name; "" when it has none. */
const char *cardlib_name(void);

/* Why a mounted card is not served, for a person; NULL when it is, or when no
   card is mounted (card_state says why then). */
const char *cardlib_why(void);

/* Gives the library a name ("" takes it away): UTF-8 that link.c's nick_clean
   has been over. False, the name as it was, when it could not be written. */
bool cardlib_set_name(const char *name);

/* A new id on a card whose file is damaged. False when it is not, or could not
   be written. */
bool cardlib_renew(void);

#endif
