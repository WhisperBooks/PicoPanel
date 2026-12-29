/* link.h - epubunum's link on the Presto, to time a real book to the
   SHIELD (notes/spike.md 3.5, 10; epubunum's notes/Link-protocol.md).
   NOT product code.

   The Presto is a BookManager to a reader, as bookmanagerd is, LINK 3
   (the owner 2026-12-16 17:03: what the Zero does with the code on):
   - announced every 2 s on UDP 47820 ("app":"BookManager", "link":3, and
     "changes", another whenever /libraries would answer otherwise),
     under a NAME OF ITS OWN - "PicoPanel-" and the last four digits of
     its id (delivery 56: readers find their token by the name) - and,
     when its owner gave one, a NICK the readers show in its place
     (Link-protocol.md 2; link_nick_set);
   - THE PANEL AND THE CARD'S LIBRARY ARE TWO THINGS SINCE DELIVERY 117
     (epubunum's notes/Link-libraries.md): the panel's id, nick and pairings are
     in its flash (ident.h), the library's id and name on the card (cardlib.h),
     and cards may be swapped between panels;
   - HTTP on 47821, one call a connection: /info (with ?client=&nonce= it
     proves the pairing, bound to the address the call came in on, and
     gives a session - 12a), /libraries, /books and /book - signed calls (12b: X-Link-
     Id, -Session, -Nonce, -Proof; link 1's X-Link-Token still taken),
     /bye; the books are the card's (card.h), each call naming the library -
     409 when another card is in, 503 while its list is being read, never an
     empty list (delivery 56);
   - pairing BY THE READER'S CODE (6): readers heard announcing on 47820
     are listed; the Presto asks one (POST /pair to the reader's server),
     the reader shows a code, the code is typed - FROM THE PC for now
     (port 8000's /code/NNNNNN; a touch keypad later) - and the Presto
     sends it (POST /pair/confirm): the token the reader answers is kept
     under the reader's id, in the panel's flash.
   - a reader that cannot listen pairs itself (6a, delivery 60): POST
     /pair puts a code on the panel's screen, typed on the reader (POST
     /pair/confirm);
   - /slice (delivery 62): a part of a book - an audio file lying in it -
     as a file of its own for a reader's player, by Range, signed in its
     address; up to three at a time, beside the one stream of /book -
     and ahead of it: a whole book crawls while a player waits (69);
     a /book of a length asked while the stream has another is sent
     beside it the same way (70).
   Not here yet: the link site
   (tickets), 6a (a reader asking for a code), Bonjour. Core 0's: called
   from lwIP's callbacks and the main loop. */

#ifndef LINK_H
#define LINK_H

#include <stdbool.h>
#include <stddef.h>

/* What a pairing step came to: ok, and a line of text for the PC and
   the screen. */
typedef void (*link_done_fn)(bool ok, const char *text);

/* A book being sent, each second, and once more at its end (done set):
   its path, the bytes the reader has, of total, in secs (delivery 16 -
   for the screen). At an end with have < total the reader stopped, or
   the connection broke (delivery 24). */
typedef void (*link_book_fn)(const char *path, unsigned long long have, unsigned long long total,
                             double secs, bool done);

/* Starts the link once the WiFi is up, a card in or not (delivery 117): the
   hashes' self-test, the panel's id and pairings from flash (an id made the
   first time), the card's library, the announcements, the server. Returns false
   (the reason printed) when it could not. */
bool link_start(const char *version, link_book_fn on_book);

/* Called each time round the main loop: announcements, readers no longer
   heard, a book's bytes given to lwIP as core 1 reads them. */
void link_poll(void);

/* The card was put in, TAKEN OUT, swapped or formatted (delivery 39): what is
   being sent of it ends, the library file of the one there now is read or made
   (cardlib.h). The panel's own id, nick and pairings stay as they are (delivery
   117; the card brought its own until then). */
void link_card_changed(void);

/* The id, the nick or the pairings changed and are to be written to flash:
   asked by the main loop, which darkens the screen and calls link_save. */
bool link_save_due(void);

/* Writes them. THE SCREEN MUST BE OFF (store.h's store_save); never inside
   lwIP's callbacks, nor while the card is streamed from. False when it could
   not: due again some seconds later. */
bool link_save(void);

/* Erases the panel's id, nick and pairings from flash (the factory reset),
   whether the link runs or not. The screen off, as above. Those in memory stay
   until the restart. False when something may be left. */
bool link_erase_settings(void);

/* The card's library, its id, name and books, a line each, into out - or why
   there is none (port 8000's /library). */
void link_library_text(char *out, size_t cap);

/* Gives the library its name: escaped is the text as a request's path has it, as
   link_nick_set's; "" takes it away. On the card, so it goes with it. False when
   no library is here or the card could not be written. */
bool link_library_name(const char *escaped);

/* DOWN (true) or up (delivery 60 - port 8000's /down and /up): down, the
   readers are told goodbye, nothing is announced, readers are not heard
   and every connection to the link's port is refused; a book being sent
   is stopped. Everything on port 8000 goes on. Up at every start. The
   closing is done by link_poll. */
void link_set_down(bool want);

/* The link is down. */
bool link_is_down(void);

/* A pairing code is on the panel's screen (delivery 60): no picture of
   the screen is given meanwhile (/grab). */
bool link_code_shown(void);

/* The panel's line for its screen, 29 characters at most, into out (cap
   bytes): "Type 123456 on LG TV (webOS)" while a reader pairs itself,
   "DOWN - readers ignored", what is in the slot when no card is
   mounted, else "Kitchen  115 books" (the nick, or the name). FOR THE
   SCREEN ONLY - it may hold the code: never printed. */
void link_panel_line(char *out, size_t cap);

/* FOR THE HOME SCREEN (delivery 98; home.h). Readers and books named at a time
   there. */
#define LINK_HOME_TO 3
/* Bytes of a book's name there, and of who has it, their closing NUL
   included. */
#define LINK_HOME_WHAT 48
/* As said. */
#define LINK_HOME_HOW 56
/* Bytes of a reader's name there. */
#define LINK_HOME_WHO 26

/* What the home screen says of the link. Text the screen's font can write:
   "?" stands for each character it has not. */
typedef struct {
    /* The panel's nick, or its name; "" when the link is not started. */
    char name[34];
    /* Books on the card; -1 when that cannot be said - why is in state. */
    int books;
    /* What is in the card's slot, or that the readers are ignored. */
    char state[32];
    /* Readers paired. */
    int paired;
    /* A code to be typed on a reader that pairs itself ("" : none). FOR THE
       SCREEN ONLY: never printed. */
    char code[8];
    /* That reader's name. */
    char code_for[20];
    /* Entries of to: who is sent what now. */
    int n;
    /* Readers sent something that have no entry. */
    int more;
    /* A book ("Order of the Phoenix") and who has it how: "playing on SHIELD"
       for a sound, "copying to SHIELD: 120 of 797 MB" for a whole book. Blocks
       of a book are not named (delivery 112), but those of a sound that a
       reader plays from them (119): "playing on Samsung TV"; and what a
       reader says itself (120) - "paused on Samsung TV" too. */
    struct {
        /* The book. */
        char what[LINK_HOME_WHAT];
        /* How, and who. */
        char how[LINK_HOME_HOW];
    } to[LINK_HOME_TO];
    /* The book that was last played ("" : none since the start) ... */
    char last_what[LINK_HOME_WHAT];
    /* ... and on which reader, and until when ("on SHIELD, 16:19"). */
    char last_how[LINK_HOME_HOW];
} link_home_t;

/* Fills out. The main loop's. */
void link_home(link_home_t *out);

/* Something is being sent to a reader now, or held open for one: a book, a
   block of one, a sound - a player that stands paused too. Not the short
   calls (/info, /books). */
bool link_serving(void);

/* A reader plays: it says so (delivery 120, POST /playing), or it takes a sound
   by blocks (119) - nothing is sent for some 20 s between two of them, and it
   plays all the same; true until a minute after the last. Not one that is
   paused. */
bool link_playing(void);

/* True while a /books list is going to a reader (delivery 46): the
   catalogue's scan waits, so the list's two walks agree. */
bool link_listing(void);

/* What the book's connection showed since the last call (delivery 25,
   for the speed graph's colours), cleared by the call: a resend (lwIP's
   retransmission timer, or fast recovery), the reader's window too small
   for a segment (it took no more for a moment); and, since the book
   began, how many times each began. */
typedef struct {
    /* A resend was going at some moment since the last call. */
    bool resent;
    /* The reader's window was under a segment at some moment. */
    bool window_shut;
    /* Resends begun since the book began. */
    uint32_t resends;
    /* Times the reader's window shut since the book began. */
    uint32_t shuts;
} link_signs_t;

/* Copies the signs into out and clears the two "since the last call". */
void link_book_signs(link_signs_t *out);

/* The panel's name, nick and id, a line each, into out (cap bytes) -
   port 8000's /nick. */
void link_names(char *out, size_t cap);

/* Gives the panel its nick: escaped is the text as a request's path has
   it (%XX for a byte; NUL-closed); "" takes the nick away. Control
   characters, quotes, backslashes and what is not UTF-8 are dropped, 32
   bytes kept. Announced at once, in flash a moment later. Returns
   false when the link is not started. */
bool link_nick_set(const char *escaped);

/* The readers heard now, one a line ("1 SHIELD (192.168.1.40)"), into
   out (cap bytes). */
void link_readers_text(char *out, size_t cap);

/* Asks reader n (1 - , as link_readers_text numbers them) to pair: it
   shows a code. done is called with its answer. Returns false (done not
   called) when there is no such reader or a step is going. */
bool link_pair_ask(int n, link_done_fn done);

/* PAIRING ON THE PANEL'S OWN SCREEN (delivery 100; pairui.h). Rows of a list
   there at most: the readers heard, or the pairings. */
#define LINK_ROWS 8

/* A row: a reader heard, or one paired. */
typedef struct {
    /* Its name, as the screen's font can write it (link_home's). */
    char name[LINK_HOME_WHO];
    /* Which it is, for link_pair_ask_at or link_pair_end. */
    int slot;
    /* A reader heard: it is paired already. */
    bool paired;
    /* A pairing: when its reader last asked for something with it - "18:58",
       "seen" while the time is not known, "" not since the panel started
       (delivery 101: two pairings of one name - the same reader twice, each
       with an id of its own - could not be told apart). KEPT IN MEMORY: after
       a restart every pairing has "" until its reader asks again - the row
       says "not seen", not "unused" (delivery 113). */
    char when[8];
    /* A pairing: the first eight digits of its reader's id. */
    char id8[9];
} link_row_t;

/* The readers heard now into rows (cap of them); how many. */
int link_readers_rows(link_row_t *rows, int cap);

/* The pairings, the oldest first; how many. */
int link_pairs_rows(link_row_t *rows, int cap);

/* As link_pair_ask, for the reader of a row: its slot, and its name there -
   another may have come into the slot since the row was drawn. */
bool link_pair_ask_at(int slot, const char *name, link_done_fn done);

/* ENDS A PAIRING, a row's (its slot, and its name there): the reader's token
   is good no more, what it has open is over at its next call. False when there
   is no such pairing now. The reader is not told: it finds out
   when it next asks for something, and pairs again if it is wanted. */
bool link_pair_end(int slot, const char *name);

/* Takes the code a reader asked for (6a) off the screen: "Refuse" on the
   panel. The reader's typing of it is answered "no code is offered now". */
void link_pair_refuse(void);

/* Sends the code the reader shows to the reader last asked. done is
   called with the result: ok when the pairing is made. Returns
   false (done not called) when none was asked or a step is going. */
bool link_pair_confirm(const char *code, link_done_fn done);

#endif
