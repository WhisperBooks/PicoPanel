/* link.h - epubunum's link on the Presto, to time a real book to the
   SHIELD (notes/spike.md 3.5, 10; epubunum's notes/Link-protocol.md).
   NOT product code.

   The Presto is a BookManager to a reader, as bookmanagerd is, LINK 2
   (the owner 2026-12-16 17:03: what the Zero does with the code on):
   - announced every 2 s on UDP 47820 ("app":"BookManager", "link":2),
     under a NAME OF ITS OWN - "PicoPanel-" and the last four digits of
     its id (delivery 56: readers find their token by the name) - and,
     when its owner gave one, a NICK the readers show in its place
     (Link-protocol.md 2; link_nick_set);
   - HTTP on 47821, one call a connection: /info (with ?client=&nonce= it
     proves the pairing, bound to the address the call came in on, and
     gives a session - 12a), /books and /book - signed calls (12b: X-Link-
     Id, -Session, -Nonce, -Proof; link 1's X-Link-Token still taken),
     /bye; the books are the card's .epub files (card.h) - with no card
     in, /books and /book answer 503, not an empty list (delivery 56);
   - pairing BY THE READER'S CODE (6): readers heard announcing on 47820
     are listed; the Presto asks one (POST /pair to the reader's server),
     the reader shows a code, the code is typed - FROM THE PC for now
     (speedtest's /code/NNNNNN; a touch keypad later) - and the Presto
     sends it (POST /pair/confirm): the token the reader answers is kept
     under the reader's id, ON THE CARD (/picopanel-link.txt), with the
     Presto's own id.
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

/* Starts the link once the WiFi is up and the card mounted: the hashes'
   self-test, the Presto's id and its pairings from the card (an id made
   and kept there the first time), the announcements, the server.
   Returns false (the reason printed) when it could not. */
bool link_start(const char *version, link_book_fn on_book);

/* Called each time round the main loop: announcements, readers no longer
   heard, a book's bytes given to lwIP as core 1 reads them. */
void link_poll(void);

/* The card was put in, swapped or formatted (delivery 39): a card with
   its own id and pairings brings them (delivery 42); one with none
   (new, formatted, or its file empty or damaged - delivery 51) gets
   those in memory - a formatted card keeps the BookManager the readers
   paired with. */
void link_card_changed(void);

/* Erases the card's settings file - the panel's id, nick and pairings (the
   factory reset, delivery 77) -, whether the link runs or not. Those in
   memory stay until the restart. False when it could not. */
bool link_erase_settings(void);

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
   bytes kept. Kept on the card with the id and announced at once.
   Returns false, the nick as it was, when the link is not started (no
   card yet) or the card could not be written (delivery 59). */
bool link_nick_set(const char *escaped);

/* The readers heard now, one a line ("1 SHIELD (192.168.1.40)"), into
   out (cap bytes). */
void link_readers_text(char *out, size_t cap);

/* Asks reader n (1 - , as link_readers_text numbers them) to pair: it
   shows a code. done is called with its answer. Returns false (done not
   called) when there is no such reader or a step is going. */
bool link_pair_ask(int n, link_done_fn done);

/* Sends the code the reader shows to the reader last asked. done is
   called with the result: ok when the pairing is made and kept on the
   card. Returns
   false (done not called) when none was asked or a step is going. */
bool link_pair_confirm(const char *code, link_done_fn done);

#endif
