/* link.c - epubunum's link on the Presto (link.h; notes/spike.md 10).
   NOT product code. What a reader sees is bookmanagerd's (fpcBookManager:
   server/uServer.pas, uReaders.pas, common/uLinkCommon.pas - the rules
   here are theirs, written again in C). */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "pico/stdlib.h"
#include "pico/rand.h"
#include "pico/cyw43_arch.h"
#include "lwip/ip4_addr.h"
#include "lwip/netif.h"
#include "lwip/tcp.h"
#include "lwip/udp.h"

#include "card.h"
#include "cardlib.h"
#include "catalog.h"
#include "clock.h"
#include "ident.h"
#include "knock.h"
#include "sha256.h"
#include "sqlport.h"
#include "link.h"

/* The link's UDP port: announcements, a BookManager's and a reader's. */
#define LINK_UDP_PORT 47820
/* The link's HTTP port. */
#define LINK_HTTP_PORT 47821
/* What every panel's NAME begins with; the last four digits of its id
   follow ("PicoPanel-f204" - my_name, delivery 56). */
#define LINK_NAME_STEM "PicoPanel"
/* Bytes of the panel's name, the NUL included. */
#define MY_NAME_LEN 24
/* Bytes of the panel's nick, the NUL included (32 of text: a listener
   makes one line of at most 80 characters of the id, app, name and
   nick - Link-protocol.md 3). */
#define NICK_LEN 33
/* Where the panel's id, nick and pairings were until delivery 117: on the card.
   Erased wherever it is met - it has tokens in it as they are -, never read. */
#define OLD_SETTINGS "/picopanel-link.txt"
/* Flash that would not take the panel's id and pairings is tried again after
   this long, in ms. */
#define SAVE_AGAIN_MS 10000u
/* The most pairings kept. */
#define PAIRS_MAX IDENT_PAIRS
/* The most sessions kept (all callers together; the oldest goes). */
#define SESSIONS_MAX 8
/* The nonces a session remembers (a nonce used again is refused). */
#define SESSION_NONCES 64
/* Seconds a session lasts unused (Link-protocol.md 12b: 600). */
#define SESSION_LASTS 600
/* The most readers listed as heard. */
#define READERS_MAX 8
/* A reader not heard for this long, in ms, is gone (the link's 10 s). */
#define READER_GONE_MS 10000
/* An announcement every this many ms (the link's 2 s). */
#define ANNOUNCE_MS 2000
/* The most connections to the server at a time: a player holds one for as
   long as it plays (delivery 62), so two more where there is the SRAM
   (some 3 KB each) - 4 on the Pico 2 W, as it was. */
#if SQL_PSRAM
#define CONNS_MAX 6
#else
#define CONNS_MAX 4
#endif
/* The most sounds (/slice) sent at a time - a connection at least is
   always left for the calls. */
#define SLICES_MAX 3
/* Bytes of all the sounds together given to lwIP and not yet
   acknowledged, shared among them (each at most SLICE_EACH): their copies
   are in lwIP's 48 KB heap beside a book's 23 KB. SIXTEEN SEGMENTS SINCE
   DELIVERY 97, all a connection's buffer takes (TCP_SND_BUF), as a book has;
   fourteen from 71 on. With a sound's card read by core 1 (96) a sound had
   13.5 of its 14 on the way each time more was given, and lwIP's heap was
   short not once in 11242 sendings (the Presto, 2026-12-20 16:02): what is on
   the way is what holds it now. */
#define SLICE_IN_FLIGHT (16u * TCP_MSS)
/* The most of one sound: all of it - 8 until delivery 71, which held a sound
   at 0.48 MB/s where a book went at 0.99 (the Presto, 2026-12-19 12:20). */
#define SLICE_EACH SLICE_IN_FLIGHT
/* The most of the sounds together beside a book that goes at full speed: the
   two fill lwIP's heap otherwise (delivery 75). */
#define SLICE_BESIDE_BOOK (8u * TCP_MSS)
/* Bytes of lwIP's heap a sound leaves free: for the acknowledgements, the
   names asked, a /grab or /log beside it. */
#define HEAP_LEFT (6u * 1024u)
/* The most of the blocks sent beside the stream, together. */
#define ASIDE_IN_FLIGHT (8u * TCP_MSS)
/* A sound with nothing acknowledged for this long is given up, in ms: a
   PAUSED player takes nothing for minutes and is not gone - lwIP ends
   one that is (its probes not answered). */
#define SLICE_STALL_MS 1800000u
/* THE SOUND FIRST (delivery 69): while a player waits for its sound, a
   WHOLE book being sent has at most this many bytes on the way - one
   segment, so that the copy crawls and is not given up by its reader -
   in place of TCP_SND_BUF's 16 segments, twice a sound's. Since delivery
   70 also while a block of a book is sent beside it. */
#define BOOK_BESIDE_SOUND TCP_MSS
/* The same for a BLOCK of a book - the pages a reader shows - while a
   player waits: less than a sound's segments, but not a crawl
   (delivery 70; until then 16, two thirds of the air). TWO SEGMENTS SINCE
   DELIVERY 92, four until then: the owner 2026-12-20 14:22, "PicoPanel is
   StreamingFirst - it should at least stream fairly well" - the SHIELD took a
   16 MB index at 0.63 MB/s with one block beside it and at 0.28 with two (a
   block through the stream and one beside it, each with its four), 38 s to
   the first sound. Not one: a reader that gets one segment waits 40 ms to
   acknowledge it, and a page of 512 KB would take a quarter of a minute. */
#define BLOCK_BESIDE_SOUND (2u * TCP_MSS)
/* A SOUND IS FIRST FOR ITS FIRST BYTES ONLY (delivery 71), counted anew at
   each asking: a player goes on loading for as long as it is given more - 45
   MB in 100 s, hours of sound, while the copy crawled. So many where it begins
   to play ... */
#define SOUND_FIRST_BYTES (4u * 1024u * 1024u)
/* ... and so many at a file's beginning or near its end, where an .m4b has
   its index (some 12 MB for 29 hours): a player must have it whole. */
#define SOUND_INDEX_BYTES (24u * 1024u * 1024u)
/* A SOUND'S NEXT BYTES ARE READ FROM THE CARD WHILE ITS LAST ARE ON THE WAY
   (delivery 94), BY CORE 1 (96): so many pieces of 8 KB beyond the one being
   sent (card_part_ahead), for ONE sound, whose player takes all that comes.
   Until then core 0 read them when the reader had acknowledged - a book through
   the stream went at 1.0 - 1.6 MB/s, a sound alone at 0.67 (the Presto, 15:03).
   A player that stops, or a reader gone back to its library, ends it: nothing
   is read for a sound nobody takes (the owner 14:40). */
#define SOUND_AHEAD 3u
/* A player, or a reader of a block, that acknowledged nothing for this
   long is not waited for: a book is not held back for one that went away
   without a word, in ms. */
#define SOUND_GONE_MS 3000u
/* A sound's last line is written when no connection of its player's has
   asked for it for this long, in ms: a player that seeks leaves one
   connection and opens the next. */
#define SOUND_OVER_MS 10000u
/* A SOUND TAKEN BY BLOCKS (delivery 119): a reader that feeds its player itself
   (ReaderTizen) never asks for a sound (/slice) - it reads pieces of 20 s of it
   by /book, one about every 20 s. Told from a page, a cover or an index by this:
   piece after piece, each begun where the one before it ended. A piece is over
   so many bytes (an index is read in 16 KB) ... */
#define FED_LEAST (32u * 1024u)
/* ... begins at most so many bytes before that end (an .mp3's: its last frame was
   cut) ... */
#define FED_OVERLAP 8192u
/* ... and after one that is no whole multiple of this: a large picture read at
   once comes in full blocks (512 KB), which follow each other too. */
#define FED_ROUND 4096u
/* So many begun so: it plays. */
#define FED_JOINS 2
/* No piece for this long, in ms: it plays no more, as far as can be told (a
   player paused, or with all of the book, asks for nothing either). */
#define FED_GONE_MS 60000u
/* Readers looked at so, at a time. */
#define FED_MAX PAIRS_MAX
/* A READER SAYS WHAT IT PLAYS (delivery 120, POST /playing): when that changes,
   and every 30 s while a book is open, playing or paused. Its word is taken
   before what its blocks look like; nothing said for this long, in ms, and it is
   gone, or has given up saying (a TV put to sleep says no "stopped"). */
#define SAID_GONE_MS 90000u
/* What it said last: nothing (its blocks are looked at), it plays, it is paused,
   it has stopped. */
enum { SAID_NOTHING, SAID_PLAYING, SAID_PAUSED, SAID_STOPPED };
/* A reader's last pieces kept: what else it reads comes in between. */
#define FED_ENDS 3
/* Where in the sound a player asks is said this many times for one sound: a
   player may seek often. */
#define SOUND_ASKS_SAID 8u
/* Bytes of a request kept: its line and headers (no call has a body). */
#define REQ_MAX 2048
/* The most a block of /book may be (bookmanagerd's LINK_RANGE_MAX). */
#define RANGE_MAX (16u * 1024u * 1024u)
/* Bytes of a reader's answer kept, as bookmanagerd caps a stranger's. */
#define ANSWER_MAX 2048
/* A pairing step given up after this long, in ms: 30 s since delivery 112 (10
   before - the owner 2026-12-21 10:20, his Fire Stick asked from the panel:
   "the reader took slightly over 10s to respond"; /log 10:00:56 "the reader did
   not answer in 10 s", and its code shown at the next asking). A reader that
   is slow to put its code up is not gone. */
#define STEP_TIMEOUT_MS 30000
/* A connection with nothing come in or acknowledged for this long is
   given up, in ms (delivery 35: a reader gone without a word - reloaded,
   asleep, out of reach - held the card's one stream for good). */
#define STALL_MS 30000u
/* A book asked while the card's stream is busy is held this long for it
   before the 503, in ms (delivery 36: the reader's background reading of
   one book - 512 KB blocks, under a second each - refused a download
   pressed at the same moment). */
#define BOOK_HOLD_MS 5000u
/* A code is good for this long after the reader was asked (the link's
   5 minutes). */
#define CODE_MINUTES 5
/* Wrong codes that end a code the panel shows (the link's 5 - 6a). */
#define OFFER_TRIES 5
/* After a code was ended by wrong codes none is shown for this long, in
   s - doubled each time it happens again, up to OFFER_WAIT_MAX (the
   link's 30 s and hour). */
#define OFFER_WAIT 30u
/* The longest such wait, in s. */
#define OFFER_WAIT_MAX 3600u
/* Bytes of an id kept: a UUID (36) or 32 hex, with the NUL. */
#define ID_LEN 37
/* Bytes of a nonce or a session as hex, with the NUL. */
#define NONCE_LEN 33
/* Bytes of a name kept: one line, 80 characters at most, with the NUL. */
#define NAME_LEN 81
/* Bytes of a token kept (a reader's is 32 hex; up to 128 taken). */
#define TOKEN_LEN 129

/* A pairing: the reader's id, the token it made, its name. */
typedef struct {
    /* The reader's id, lower case. */
    char id[ID_LEN];
    /* The token (the key of its proofs). */
    char token[TOKEN_LEN];
    /* The reader's name, as it was heard. */
    char name[NAME_LEN];
    /* When a call signed with it was last good, as the board counts
       (time_us_64); 0: not since the panel started. Not kept. For
       the panel's list of pairings (delivery 101). */
    uint64_t used_us;
} pairing_t;

/* A session given by /info (12b). */
typedef struct {
    /* In use. */
    bool used;
    /* The caller's id. */
    char id[ID_LEN];
    /* The session, 32 hex. */
    char s[NONCE_LEN];
    /* When it was last used (or given), in ms since the start. */
    uint32_t last_ms;
    /* The nonces used with it, the newest SESSION_NONCES. */
    char nonces[SESSION_NONCES][NONCE_LEN];
    /* Where the next nonce goes in nonces. */
    int next;
} session_t;

/* A reader heard announcing. */
typedef struct {
    /* Its id. */
    char id[ID_LEN];
    /* Its name, one line. */
    char name[NAME_LEN];
    /* The address it was heard from. */
    ip_addr_t addr;
    /* Its server's port. */
    uint16_t port;
    /* When it was last heard, in ms. */
    uint32_t heard_ms;
} reader_t;

/* A connection to the link's server. */
typedef struct {
    /* lwIP's connection; NULL when the slot is free. */
    struct tcp_pcb *pcb;
    /* The request as it came. */
    char req[REQ_MAX];
    /* Bytes in req. */
    size_t len;
    /* The answer has begun. */
    bool answered;
    /* The answer's text (header, and the body when it is text) -
       malloc'd; NULL once sent. */
    char *out;
    /* Bytes of out. */
    size_t out_len;
    /* Bytes of out given to lwIP. */
    size_t out_pos;
    /* A book is the body: it comes from the card's stream. */
    bool book;
    /* The book's bytes to send. */
    uint64_t body_total;
    /* The book's bytes given to lwIP. */
    uint64_t body_queued;
    /* The card's bytes read and not yet given to lwIP. */
    const uint8_t *data;
    /* How many of them. */
    int avail;
    /* Bytes acknowledged by the reader. */
    uint64_t acked;
    /* When the book began. */
    absolute_time_t t0;
    /* The book's path, for the line at its end. */
    char book_path[CARD_BOOK_PATH];
    /* Bytes of the answer's header (acked counts them too). */
    size_t head_len;
    /* When the book's progress was last told, in ms. */
    uint32_t told_ms;
    /* When bytes last came in or were acknowledged, in ms (STALL_MS). */
    uint32_t moved_ms;
    /* /books's list going out a book at a time (delivery 45): the next
       book's number, and how many there were when it began; -1 when no
       list is going. */
    int list_next;
    /* The books when the list began. */
    int list_count;
    /* The catalogue's walk for the list (catalog_list_open); NULL when
       none. */
    void *list_it;
    /* A piece of the list made but not yet taken by lwIP (malloc'd);
       NULL when none. */
    char *list_held;
    /* Its bytes. */
    size_t list_held_len;
    /* A /book held for the card's stream (BOOK_HOLD_MS): its query,
       malloc'd; NULL when none is held. */
    char *held_query;
    /* When it was held, in ms. */
    uint32_t held_ms;
    /* A player's sound (/slice, delivery 62): the book it is read from;
       NULL when this is none. Its header's length is head_len. */
    card_part_t *part;
    /* Where in the book its next byte is. */
    uint64_t part_at;
    /* Its bytes not yet given to lwIP. */
    uint64_t part_left;
    /* Its bytes given to lwIP. */
    uint64_t part_sent;
    /* The caller's id - of a book's too since delivery 98 (the home screen
       names who has it). */
    char part_id[ID_LEN];
    /* The sound it is a part of (sounds[]), for /log; NULL when none. */
    struct sound *sound;
    /* It goes before books until so many bytes of it are sent. */
    uint64_t first_bytes;
    /* Its player takes more of it (sounds_look, each time round). */
    bool wanted;
    /* Since when, in ms. */
    uint32_t wanted_ms;
    /* part is a BLOCK OF A BOOK asked for while the card's one stream had
       another to send (delivery 70), not a sound. */
    bool aside;
    /* A block that is a piece of a sound its reader plays (delivery 120). */
    bool piece;
    /* A whole book is being sent (a download, a reader's copy), not a
       block of one: held back for a sound (delivery 69). */
    bool whole;
    /* How long it was held back, in ms. */
    uint32_t held_back_ms;
} lconn_t;

/* A SOUND LISTENED TO, FOR /log (delivery 69): an audio file lying in a
   book, asked for by one reader's player - over one connection or, as it
   seeks, many. Until 69 /log said only that a sound was asked for: a
   player that waited for ever (the SHIELD's, 2026-12-19 01:29) looked as
   one that played. */
typedef struct sound {
    /* The book's path, malloc'd; NULL when the record is free. */
    char *path;
    /* The reader's id. */
    char id[ID_LEN];
    /* Where in the book the audio file begins. */
    uint64_t from;
    /* Its bytes. */
    uint64_t total;
    /* Connections sending it now. */
    unsigned conns;
    /* Times it was asked for (each seek of the player's is one). */
    uint32_t asks;
    /* Bytes of it the player acknowledged, over all its connections. */
    uint64_t have;
    /* When it was first asked for, in ms. */
    uint32_t begun_ms;
    /* When the last of its connections went, in ms. */
    uint32_t left_ms;
    /* From the first asking to the first byte acknowledged, in ms. */
    uint32_t first_ms;
    /* How long the player took all that came, in all, in ms. */
    uint32_t wanting_ms;
    /* The longest the player waited with nothing acknowledged, in ms. */
    uint32_t gap_ms;
    /* The card's longest read for it, in ms. */
    uint32_t read_ms;
    /* The player had enough once (its window shut, or it has it all). */
    bool filled;
    /* "still takes all" lines written so far. */
    unsigned told;
    /* MEASURED FOR ITS LAST LINES (delivery 94) - what holds a sound to half a
       book's speed was guessed twice. The card read ahead of the asking, by
       core 1: card.c's counts when the sound began (its own are the rest). */
    uint32_t ahead_reads;
    /* As said. */
    uint64_t ahead_us;
    /* The card read at the asking, the bytes not there yet: the same. */
    uint32_t asked_reads;
    /* As said. */
    uint64_t asked_us;
    /* Times more of it was given to lwIP, and the bytes then on the way, summed. */
    uint32_t sendings;
    /* As said. */
    uint64_t flying_sum;
    /* Times it had less on the way than its share, by what held it: the
       player's window, lwIP's heap, the connection's buffer or queue, a write
       refused. */
    uint32_t by_window, by_heap, by_buffer, by_write;
} sound_t;

/* A reader that says what it plays (delivery 120), or may be taking a sound by
   blocks (119). */
typedef struct {
    /* It is one. */
    bool used;
    /* The reader's id ("" : it said none), and its address. */
    char id[ID_LEN];
    /* As said. */
    ip_addr_t addr;
    /* Its last pieces: of which book (a hash of its path; 0: none), where each
       ended, how long it was, when it was asked, in ms. */
    struct {
        /* As said. */
        uint32_t book;
        /* As said. */
        uint64_t end;
        /* As said. */
        uint32_t length;
        /* As said. */
        uint32_t ms;
    } ends[FED_ENDS];
    /* Pieces begun where another ended, FED_JOINS at most. */
    int joins;
    /* When the last piece came, in ms. */
    uint32_t ms;
    /* The same, as the board counts (time_us_64). */
    uint64_t us;
    /* The book, for the screen. */
    char what[LINK_HOME_WHAT];
    /* What it said last (SAID_), when, in ms, and of which book (a hash of its
       path). */
    int said;
    /* As said. */
    uint32_t said_ms;
    /* As said. */
    uint32_t said_book;
} fed_t;

/* The panel's id (a UUID, made once and kept in its flash since delivery 117). */
static char my_id[ID_LEN];
/* The panel's NAME, announced and paired by: LINK_NAME_STEM, "-" and the
   last four digits of my_id (name_from_id). ITS OWN FOR EACH PANEL since
   delivery 56 (the owner 2026-12-18 09:04: "if you have multiple
   PicoPanels they are all listed as PicoPanel"): a reader finds its
   token for a BookManager BY THE NAME (Link-protocol.md 6) - two panels
   of one name were one to it. Made from the id, so it goes with the id
   and the pairings, in the panel's flash. */
static char my_name[MY_NAME_LEN];
/* The panel's NICK, "" when none: the name its owner gives it ("Kitchen"),
   which a reader shows in place of the name and nothing is found by
   (Link-protocol.md 2). In announcements and /info only when given; kept
   in the panel's flash with the id; set by port 8000's /nick/TEXT (delivery
   56) or on the setup's page. Never a control character, a
   quote or a backslash in it (nick_clean): it goes into JSON as it is. */
static char my_nick[NICK_LEN];
/* The version, for /info. */
static char my_version[24];
/* The pairings. */
static pairing_t pairs[PAIRS_MAX];
/* How many. */
static int pair_count;
/* The sessions. */
static session_t sessions[SESSIONS_MAX];
/* The readers heard. */
static reader_t readers[READERS_MAX];
/* The server's connections. */
static lconn_t conns[CONNS_MAX];
/* The sounds listened to; one with no connection gives way to a new one. */
static sound_t sounds[SLICES_MAX];
/* The readers that say what they play, or may take a sound by blocks. */
static fed_t feds[FED_MAX];
/* A BOOK'S SENDING THAT ENDED, TOLD FROM link_poll (delivery 70): told
   where it ended, inside lwIP's callback, the screen asked the radio for
   the signal, and the radio's driver handed the packets that came
   meanwhile to lwIP again - a reader that goes away answers every segment
   still on its way with a reset, each of which ended the same connection
   once more, one deeper: core 0's stack overflowed and the board
   restarted (the owner's SHIELD, 2026-12-19 11:27 and 11:55). */
static struct {
    /* There is one to tell. The card's stream is not given to another
       until then: its counts are told too. */
    bool due;
    /* The book's path, malloc'd (NULL: no memory). */
    char *path;
    /* The bytes the reader had, and all that were asked. */
    unsigned long long have, total;
    /* How long it took, in s. */
    double secs;
} ended;
/* WHAT WAS LAST PLAYED, FOR THE HOME SCREEN: written when a sound's connection
   ends (free_conn). Until delivery 112 what was last SENT, a block of a book
   too - after a reader had looked through the library it named the last book
   it had asked a piece of (the owner 2026-12-21 10:20: "The details shown here
   are pointless - took me a while to work out what it referred to ... Who
   needs to know what?"). */
static struct {
    /* The book ("" : nothing since the start). */
    char what[LINK_HOME_WHAT];
    /* The reader. */
    char who[LINK_HOME_WHO];
    /* When, as the board counts (time_us_64). */
    uint64_t us;
} last_sent;
/* When the sounds were last looked at, in ms (sounds_look). */
static uint32_t sounds_ms;
/* The UDP pcb: announcements out, readers' in. */
static struct udp_pcb *udp;
/* When the last announcement went, in ms. */
static uint32_t announced_ms;
/* The link is running. */
static bool running;
/* The id, the nick or the pairings changed and are not in flash yet: written
   from the main loop, the screen dark (link_save). */
static bool save_due;
/* A write that failed was tried at this ms; 0: none failed. */
static uint32_t save_failed_ms;

/* WHAT /libraries SAYS (delivery 117; epubunum's notes/Link-libraries.md 6, 7),
   as lib_watch last found it. */
static struct {
    /* The library's id ("" : none here). */
    char id[CARDLIB_ID_LEN];
    /* Its name. */
    char name[CARDLIB_NAME_LEN];
    /* Why there is none, for a person. */
    char note[32];
    /* The books are listed whole: no scan is going. */
    bool ready;
    /* A hash of the list; "0" while not ready. */
    char revision[17];
    /* Books in it. */
    int books;
} lib;
/* "changes" of the announcements and /info: this start's own first half, then
   how many times lib has changed since. */
static uint32_t changes_start;
/* The count. */
static uint32_t changes_count;
/* Told of a book's progress each second, and at its end. */
static link_book_fn book_done;

/* The book's signs (link.h); watched each time round the main loop. */
static link_signs_t signs;
/* A resend was going at the last look (its beginning counted once). */
static bool was_resending;
/* The reader's window was shut at the last look. */
static bool was_shut;

/* The pairing step going: the reader asked, its address and port. */
static struct {
    /* A step (ask or confirm) is going. */
    bool busy;
    /* Its connection. */
    struct tcp_pcb *pcb;
    /* The request to send. */
    char request[512];
    /* The answer as it came. */
    char answer[ANSWER_MAX];
    /* Bytes in answer. */
    size_t len;
    /* It is a confirm (else an ask). */
    bool confirm;
    /* When it began, in ms. */
    uint32_t started_ms;
    /* Called with the result. */
    link_done_fn done;
    /* The reader last asked (its id, name, address, port) and when. */
    reader_t asked;
    /* When it was asked, in ms; 0 when none. */
    uint32_t asked_ms;
} step;

/* A CODE THE PANEL SHOWS (delivery 60; Link-protocol.md 6a): a reader
   that cannot listen - a TV's web app (webOS), Vega - asks the panel to
   pair, the code is on the PANEL'S SCREEN and typed on the reader; the
   other way round from step above, where the reader shows it. The rules
   are bookmanagerd's (uServer.pas DoPair, DoPairConfirm): a code asked
   for again is the same code, its wrong tries kept; OFFER_TRIES wrong
   end it and none is shown for a while. */
static struct {
    /* The code, 6 digits; "" when none. NEVER printed or logged. */
    char code[8];
    /* The id of the reader that asked. */
    char id[ID_LEN];
    /* Its name. */
    char name[NAME_LEN];
    /* When the code was made, in ms. */
    uint32_t made_ms;
    /* Wrong codes so far. */
    int wrong;
    /* Codes ended by wrong tries in a row. */
    unsigned burnt;
    /* No code is shown for wait_ms from here, in ms (wait_ms 0: no wait). */
    uint32_t burnt_ms;
    /* The wait, in ms. */
    uint32_t wait_ms;
} offer;

/* DOWN (delivery 60, the owner 2026-12-18 13:37: "ignore all traffic
   except those, log, reset and fill ... basically specifically ignore
   anything to do with readers while state = down"): no announcements,
   the readers' not heard, every connection to the link's port refused.
   Port 8000 goes on. Up at every start. */
static bool down;
/* /down was asked: the goodbye and the closing are link_poll's (not in
   lwIP's callback that asked). */
static bool down_due;

/* ---- small things -------------------------------------------------------- */

/* ms since the start. */
static uint32_t now_ms(void) {
    return to_ms_since_boot(get_absolute_time());
}

/* Hex digits of n random bytes (the system's random source - the
   RP2350's TRNG, pico_rand) into out (2n + 1 bytes). */
static void random_hex(char *out, int n) {
    static const char digits[] = "0123456789abcdef";
    for (int i = 0; i < n; i += 16) {
        rng_128_t r;
        get_rand_128(&r);
        const uint8_t *b = (const uint8_t *)r.r;
        for (int j = 0; j < 16 && i + j < n; j++) {
            out[2 * (i + j)] = digits[b[j] >> 4];
            out[2 * (i + j) + 1] = digits[b[j] & 15u];
        }
    }
    out[2 * n] = '\0';
}

/* True for 32 hex digits (a nonce, a session). */
static bool is_nonce(const char *t) {
    if (strlen(t) != 32)
        return false;
    for (int i = 0; i < 32; i++)
        if (!((t[i] >= '0' && t[i] <= '9') || (t[i] >= 'a' && t[i] <= 'f') || (t[i] >= 'A' && t[i] <= 'F')))
            return false;
    return true;
}

/* True for an id: a UUID with its dashes, or 32 hex (LinkIsId). */
static bool is_id(const char *t) {
    if (strlen(t) == 36) {
        if (t[8] != '-' || t[13] != '-' || t[18] != '-' || t[23] != '-')
            return false;
        char hex[33];
        int k = 0;
        for (int i = 0; i < 36; i++)
            if (t[i] != '-')
                hex[k++] = t[i];
        hex[k] = '\0';
        return k == 32 && is_nonce(hex);
    }
    return is_nonce(t);
}

/* True for a token that may be kept: visible ASCII only, no blank and no
   control character (delivery 51, the code review: a reader's token went
   into the settings file as it came - a blank or a line end in it, which
   json_str makes of \n, broke its line or added lines: another id,
   other pairings). A reader's own are 32 hex digits. */
static bool is_token(const char *t) {
    for (; *t; t++)
        if ((unsigned char)*t < 0x21 || (unsigned char)*t > 0x7E)
            return false;
    return true;
}

/* Makes t lower case. */
static void lower(char *t) {
    for (; *t; t++)
        if (*t >= 'A' && *t <= 'Z')
            *t = (char)(*t + 32);
}

/* Equal in constant time (the link's SameSecret). */
static bool same_secret(const char *a, const char *b) {
    size_t la = strlen(a), lb = strlen(b);
    unsigned diff = (unsigned)(la ^ lb);
    for (size_t i = 0; i < la && i < lb; i++)
        diff |= (unsigned)(a[i] ^ b[i]);
    return diff == 0 && la == lb;
}

/* A caller's text made one line of at most 80 characters: a control
   character a blank (the link's Tidy). */
static void tidy(char *t) {
    size_t n = 0;
    for (; t[n] && n < NAME_LEN - 1; n++)
        if ((unsigned char)t[n] < 32 || t[n] == 127)
            t[n] = ' ';
    t[n] = '\0';
}

/* The HMAC of text with key (both NUL-ended), as hex. */
static void hmac(const char *key, const char *text, char out[SHA256_HEX_LEN]) {
    hmac_sha256_hex(key, strlen(key), text, strlen(text), out);
}

/* %XX made its byte (the link's LinkUnescape); with plus, '+' a blank
   too (UrlDecode, for a query's values). In place. */
static void unescape(char *t, bool plus) {
    char *w = t;
    for (const char *r = t; *r; r++) {
        int hi, lo;
        if (r[0] == '%' && r[1] && r[2] &&
            (hi = (r[1] >= '0' && r[1] <= '9') ? r[1] - '0' : ((r[1] | 0x20) >= 'a' && (r[1] | 0x20) <= 'f') ? (r[1] | 0x20) - 'a' + 10 : -1) >= 0 &&
            (lo = (r[2] >= '0' && r[2] <= '9') ? r[2] - '0' : ((r[2] | 0x20) >= 'a' && (r[2] | 0x20) <= 'f') ? (r[2] | 0x20) - 'a' + 10 : -1) >= 0) {
            *w++ = (char)(hi * 16 + lo);
            r += 2;
        } else {
            *w++ = (plus && *r == '+') ? ' ' : *r;
        }
    }
    *w = '\0';
}

/* The value of name in the query (a=1&b=2), decoded, into out (cap
   bytes); "" when it is not there. */
static void query_value(const char *query, const char *name, char *out, size_t cap) {
    size_t nl = strlen(name);
    out[0] = '\0';
    for (const char *p = query; p && *p;) {
        const char *amp = strchr(p, '&');
        size_t plen = amp ? (size_t)(amp - p) : strlen(p);
        if (plen > nl && p[nl] == '=' && strncasecmp(p, name, nl) == 0) {
            size_t vl = plen - nl - 1;
            if (vl >= cap)
                vl = cap - 1;
            memcpy(out, p + nl + 1, vl);
            out[vl] = '\0';
            unescape(out, true);
            return;
        }
        p = amp ? amp + 1 : NULL;
    }
}

/* The value of the header name (case not minded) in the request, into
   out (cap bytes); "" when it is not there. */
static void header_value(const char *req, const char *name, char *out, size_t cap) {
    size_t nl = strlen(name);
    out[0] = '\0';
    for (const char *line = strstr(req, "\r\n"); line && line[2]; line = strstr(line + 2, "\r\n")) {
        const char *h = line + 2;
        if (strncasecmp(h, name, nl) == 0 && h[nl] == ':') {
            const char *v = h + nl + 1;
            while (*v == ' ' || *v == '\t')
                v++;
            const char *end = strstr(v, "\r\n");
            size_t vl = end ? (size_t)(end - v) : strlen(v);
            while (vl > 0 && (v[vl - 1] == ' ' || v[vl - 1] == '\t'))
                vl--;
            if (vl >= cap)
                vl = cap - 1;
            memcpy(out, v, vl);
            out[vl] = '\0';
            return;
        }
    }
}

/* A JSON string member "key" of json into out (cap bytes); false when
   there is none. Escapes undone (\uXXXX becomes '?'). Enough for an
   announcement and a reader's short answers. */
static bool json_str(const char *json, const char *key, char *out, size_t cap) {
    char pat[32];
    snprintf(pat, sizeof pat, "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p)
        return false;
    p += strlen(pat);
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
        p++;
    if (*p++ != ':')
        return false;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
        p++;
    if (*p++ != '"')
        return false;
    size_t n = 0;
    for (; *p && *p != '"'; p++) {
        char c = *p;
        if (c == '\\' && p[1]) {
            p++;
            c = *p == 'n' ? '\n' : *p == 't' ? '\t' : *p == 'r' ? '\r' : *p;
            if (*p == 'u') {
                c = '?';
                for (int i = 0; i < 4 && p[1]; i++)
                    p++;
            }
        }
        if (n + 1 < cap)
            out[n++] = c;
    }
    out[n] = '\0';
    return *p == '"';
}

/* A JSON number member "key" of json; def when there is none. */
static long json_int(const char *json, const char *key, long def) {
    char pat[32];
    snprintf(pat, sizeof pat, "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p)
        return def;
    p = strchr(p + strlen(pat), ':');
    if (!p)
        return def;
    char *end;
    long v = strtol(p + 1, &end, 10);
    return end == p + 1 ? def : v;
}

/* A text being built: a malloc'd buffer grown as needed. */
typedef struct {
    /* The text (NUL-ended). */
    char *t;
    /* Bytes used, the NUL not counted. */
    size_t len;
    /* Bytes it has room for. */
    size_t cap;
    /* Memory ran out: the text is incomplete. */
    bool failed;
} text_t;

/* Adds n bytes to a text. */
static void text_add(text_t *x, const char *s, size_t n) {
    if (x->failed)
        return;
    if (x->len + n + 1 > x->cap) {
        size_t cap = x->cap ? x->cap * 2 : 1024;
        while (cap < x->len + n + 1)
            cap *= 2;
        char *t = realloc(x->t, cap);
        if (!t) {
            x->failed = true;
            return;
        }
        x->t = t;
        x->cap = cap;
    }
    memcpy(x->t + x->len, s, n);
    x->len += n;
    x->t[x->len] = '\0';
}

/* Adds a printf'd piece to a text. */
static void text_printf(text_t *x, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void text_printf(text_t *x, const char *fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n > 0)
        text_add(x, buf, (size_t)n < sizeof buf ? (size_t)n : sizeof buf - 1);
}

/* Adds s as a JSON string, quoted and escaped (UTF-8 kept as it is). */
static void text_json(text_t *x, const char *s) {
    text_add(x, "\"", 1);
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') {
            char e[2] = {'\\', (char)c};
            text_add(x, e, 2);
        } else if (c < 32) {
            text_printf(x, "\\u%04x", c);
        } else {
            text_add(x, (const char *)&c, 1);
        }
    }
    text_add(x, "\"", 1);
}

/* ---- the pairings, in the panel's flash ------------------------------------ */

/* The token kept for the caller id, or NULL. */
static const char *token_of(const char *id) {
    for (int i = pair_count - 1; i >= 0; i--)
        if (strcmp(pairs[i].id, id) == 0)
            return pairs[i].token;
    return NULL;
}

/* A call of the caller id was good: its pairing was used now. */
static void pair_used(const char *id) {
    for (int i = pair_count - 1; i >= 0; i--)
        if (strcmp(pairs[i].id, id) == 0) {
            pairs[i].used_us = time_us_64();
            return;
        }
}

/* True when some pairing's token is token (link 1's X-Link-Token). */
static bool token_known(const char *token) {
    bool hit = false;
    for (int i = 0; i < pair_count; i++)
        hit |= same_secret(pairs[i].token, token);
    return hit && token[0];
}

/* The id, the nick or a pairing changed: written by the main loop in a moment. */
static void save_settings(void) {
    save_due = true;
    save_failed_ms = 0;
}

/* They are to be written now (link.h). */
bool link_save_due(void) {
    return save_due && (save_failed_ms == 0 || now_ms() - save_failed_ms >= SAVE_AGAIN_MS);
}

/* Writes them to flash (link.h). */
bool link_save(void) {
    ident_t *who = calloc(1, sizeof *who);   /* not core 0's 4 KB stack */
    bool kept = false;
    if (who) {
        memcpy(who->id, my_id, sizeof my_id);
        memcpy(who->nick, my_nick, sizeof my_nick);
        who->count = (uint32_t)pair_count;
        for (int i = 0; i < pair_count; i++) {
            memcpy(who->pairs[i].id, pairs[i].id, sizeof pairs[i].id);
            memcpy(who->pairs[i].token, pairs[i].token, sizeof pairs[i].token);
            memcpy(who->pairs[i].name, pairs[i].name, sizeof pairs[i].name);
        }
        kept = ident_save(who);
        memset(who, 0, sizeof *who);     /* the tokens: not left in the heap */
        free(who);
    }
    save_due = !kept;
    save_failed_ms = kept ? 0 : (now_ms() | 1u);
    if (kept)
        printf("link: the id, nick and %d pairing%s kept in the panel's flash\n", pair_count, pair_count == 1 ? "" : "s");
    else
        printf("link: the id, nick and pairings could NOT be written to flash - good until a restart, tried again\n");
    return kept;
}

/* Erases them (link.h). */
bool link_erase_settings(void) {
    save_due = false;                    /* nothing writes them back behind it */
    return ident_erase();
}

/* Makes my_name from my_id (above). */
static void name_from_id(void) {
    size_t n = strlen(my_id);
    snprintf(my_name, sizeof my_name, "%s-%.4s", LINK_NAME_STEM, n >= 4 ? my_id + n - 4 : my_id);
}

/* Bytes of the UTF-8 character at p (NUL-closed), 1 - 4; 0 when there is
   none there: a stray or cut byte, a longer form than needed, half of a
   surrogate pair, past U+10FFFF. */
static size_t utf8_len(const char *p) {
    const unsigned char *b = (const unsigned char *)p;
    if (b[0] < 0x80)
        return 1;
    size_t n = b[0] >= 0xF0 ? 4 : b[0] >= 0xE0 ? 3 : 2;
    if (b[0] < 0xC2 || b[0] > 0xF4)
        return 0;
    for (size_t i = 1; i < n; i++)       /* stops at the NUL: it is no such byte */
        if ((b[i] & 0xC0) != 0x80)
            return 0;
    if ((b[0] == 0xE0 && b[1] < 0xA0) || (b[0] == 0xED && b[1] > 0x9F) || (b[0] == 0xF0 && b[1] < 0x90) ||
        (b[0] == 0xF4 && b[1] > 0x8F))
        return 0;
    return n;
}

/* Makes of t a nick that may be kept, in place: no control character,
   quote or backslash (it is sent in JSON as it is), nothing that is not
   UTF-8 (delivery 59: a nick typed in another code page - an e-acute as
   the one byte E9 - made the announcement and /info no JSON at all), no
   blank at either end, at most NICK_LEN - 1 bytes, whole characters. */
static void nick_clean(char *t) {
    size_t n = 0;
    size_t len;
    for (const char *p = t; *p; p += len ? len : 1) {
        unsigned char ch = (unsigned char)*p;
        len = utf8_len(p);
        if (len == 0 || ch < 0x20 || ch == 0x7F || ch == '"' || ch == '\\' || (n == 0 && ch == ' '))
            continue;
        if (n + len > NICK_LEN - 1)
            break;
        memmove(t + n, p, len);
        n += len;
    }
    while (n > 0 && t[n - 1] == ' ')
        n--;
    t[n] = '\0';
}

_Static_assert(ID_LEN == IDENT_ID_LEN && NICK_LEN == IDENT_NICK_LEN && TOKEN_LEN == IDENT_TOKEN_LEN &&
               NAME_LEN == IDENT_NAME_LEN, "ident.h keeps what is here");

/* Reads the id, nick and pairings from flash (the link's start); a new id is
   made when none is kept. */
static void load_settings(void) {
    const ident_t *who = ident_kept();
    my_id[0] = '\0';
    my_nick[0] = '\0';
    pair_count = 0;
    if (who && is_id(who->id)) {
        memcpy(my_id, who->id, sizeof my_id);
        memcpy(my_nick, who->nick, sizeof my_nick);
        nick_clean(my_nick);
        for (uint32_t i = 0; i < who->count; i++) {
            const ident_pair_t *k = &who->pairs[i];
            if (!is_id(k->id) || strlen(k->token) < 16 || !is_token(k->token))
                continue;
            pairing_t *p = &pairs[pair_count++];
            memcpy(p->id, k->id, sizeof p->id);
            memcpy(p->token, k->token, sizeof p->token);
            memcpy(p->name, k->name, sizeof p->name);
            p->used_us = 0;
        }
    }
    if (!my_id[0]) {                     /* the first start, or the one after a factory reset */
        char h[33];
        random_hex(h, 16);
        h[12] = '4';                     /* a version 4 UUID */
        h[16] = "89ab"[(h[16] <= '9' ? h[16] - '0' : h[16] - 'a' + 10) % 4];
        snprintf(my_id, sizeof my_id, "%.8s-%.4s-%.4s-%.4s-%.12s", h, h + 8, h + 12, h + 16, h + 20);
        save_settings();
        printf("link: a new panel id made\n");
    }
    name_from_id();
}

/* Keeps a pairing (the newest for that id replaces an older one): good at once,
   in flash a moment later. */
static void keep_pairing(const char *id, const char *token, const char *name) {
    int at = -1;
    for (int i = 0; i < pair_count; i++)
        if (strcmp(pairs[i].id, id) == 0)
            at = i;
    if (at < 0) {
        if (pair_count == PAIRS_MAX) {   /* full: the oldest goes */
            memmove(&pairs[0], &pairs[1], sizeof pairs[0] * (PAIRS_MAX - 1));
            pair_count--;
        }
        at = pair_count++;
    }
    snprintf(pairs[at].id, sizeof pairs[at].id, "%s", id);
    snprintf(pairs[at].token, sizeof pairs[at].token, "%s", token);
    snprintf(pairs[at].name, sizeof pairs[at].name, "%s", name);
    pairs[at].used_us = time_us_64();    /* made now */
    for (char *c = pairs[at].name; *c; c++)   /* the file's line stays one line */
        if (*c == '\n' || *c == '\r')
            *c = ' ';
    save_settings();
}

/* ---- the card's library (delivery 117) -------------------------------------- */

/* The catalogue's list as a hash: every book's path, size and date, in the order
   they are sent. Every list that differs has another. False when it could not
   be read. */
static __attribute__((noinline)) bool list_hash(char out[17], int *books) {
    static card_book_t k;                /* static: core 0's stack is 4 KB */
    char hex[SHA256_HEX_LEN];
    uint8_t sum[SHA256_BYTES];
    sha256_t *h = malloc(sizeof *h);
    void *it = catalog_list_open();
    int got = -1, n = 0;
    if (h)
        sha256_init(h);
    while (h && it && (got = catalog_list_next(it, &k)) == 1) {
        sha256_add(h, k.path, strlen(k.path) + 1);
        sha256_add(h, &k.size, sizeof k.size);
        sha256_add(h, k.modified, strlen(k.modified) + 1);
        n++;
    }
    catalog_list_close(it);
    if (h && got == 0) {
        sha256_end(h, sum);
        for (int i = 0; i < 8; i++)
            snprintf(hex + 2 * i, 3, "%02x", sum[i]);
        memcpy(out, hex, 16);
        out[16] = '\0';
        *books = n;
    }
    free(h);
    return h && got == 0;
}

/* Looks whether what /libraries says has changed, and counts it if so: the
   readers hear another "changes" and ask. */
static __attribute__((noinline)) void lib_watch(void) {
    const char *id = cardlib_id(), *name = cardlib_name(), *note = "";
    bool ready = id[0] && catalog_ready() && !catalog_scanning();
    if (!id[0])
        note = cardlib_why() ? cardlib_why() : card_mounted() ? "" : card_state();
    if (strcmp(id, lib.id) == 0 && strcmp(name, lib.name) == 0 && strncmp(note, lib.note, sizeof lib.note - 1) == 0 &&
        ready == lib.ready)
        return;
    bool read = ready && !lib.ready;
    if (strcmp(id, lib.id) != 0)
        read = ready;
    char hash[17];
    int books = 0;
    if (read && !list_hash(hash, &books)) {   /* catalog.c says why, and opens it again */
        read = ready = false;
        if (!lib.ready && strcmp(id, lib.id) == 0 && strcmp(name, lib.name) == 0)
            return;
    }
    if (read) {
        memcpy(lib.revision, hash, sizeof lib.revision);
        lib.books = books;
    } else if (!ready) {
        snprintf(lib.revision, sizeof lib.revision, "0");
        lib.books = 0;
    }
    snprintf(lib.id, sizeof lib.id, "%s", id);
    snprintf(lib.name, sizeof lib.name, "%s", name);
    snprintf(lib.note, sizeof lib.note, "%s", note);
    lib.ready = ready;
    changes_count++;
    announced_ms = now_ms() - ANNOUNCE_MS;   /* told at the next turn of link_poll */
    if (!id[0])
        printf("link: no library here%s%s\n", note[0] ? " - " : "", note);
    else if (ready)
        printf("link: library %.8s... \"%s\", %d file%s, revision %s\n", lib.id, lib.name, lib.books,
               lib.books == 1 ? "" : "s", lib.revision);
    else
        printf("link: library %.8s... \"%s\" - its list is being read\n", lib.id, lib.name);
}

/* "changes" into out (at least 17 bytes). */
static void changes_text(char *out, size_t cap) {
    snprintf(out, cap, "%06lx%lx", (unsigned long)(changes_start & 0xFFFFFFu), (unsigned long)changes_count);
}

/* ---- sessions (12b) ------------------------------------------------------ */

/* A new session for the caller id: the oldest (or a forgotten) slot. */
static const char *new_session(const char *id) {
    int at = 0;
    uint32_t now = now_ms();
    for (int i = 0; i < SESSIONS_MAX; i++) {
        if (!sessions[i].used || now - sessions[i].last_ms > SESSION_LASTS * 1000u) {
            at = i;
            break;
        }
        if (sessions[i].last_ms < sessions[at].last_ms)
            at = i;
    }
    session_t *s = &sessions[at];
    memset(s, 0, sizeof *s);
    s->used = true;
    snprintf(s->id, sizeof s->id, "%.36s", id);
    random_hex(s->s, 16);
    s->last_ms = now;
    return s->s;
}

/* The session s of caller id, still good; NULL when gone. */
static session_t *find_session(const char *id, const char *s) {
    uint32_t now = now_ms();
    for (int i = 0; i < SESSIONS_MAX; i++)
        if (sessions[i].used && now - sessions[i].last_ms <= SESSION_LASTS * 1000u &&
            strcmp(sessions[i].id, id) == 0 && strcmp(sessions[i].s, s) == 0)
            return &sessions[i];
    return NULL;
}

/* WHY, FOR /LOG ONLY (delivery 49): check_call's "not paired" stood for
   four different failures - the owner's log of 2026-12-17 18:39 had
   three GET /slice refused so, seconds after the same reader's /book
   calls were taken, with nothing to say which. check_call sets this to
   the failure itself; answer_error prints it after the reader's reason
   and clears it. The reader's answer is unchanged (what a reader sees
   is the link's - epubunum's Link-protocol.md). Never a secret in it:
   no token, proof or nonce - an id's first 8 characters at most. */
static char refused_detail[128];

/* Shared by the calls that take a book's path (core 0, one at a time, none
   of them called from inside another - delivery 62: each had its own, and
   the Pico 2 W's SRAM is short). Static: core 0's stack is 4 KB. */
/* The path a caller sent, un-escaped. */
static char asked_path[CARD_BOOK_PATH + 8];
/* The book there, from the catalogue. */
static card_book_t asked_book;
/* The text a caller's proof is of, made here to be compared. */
static char signed_text[REQ_MAX + 128];

/* As check_call, for a /slice SIGNED IN ITS ADDRESS (12b, delivery 62): a
   player sets no headers and asks the one address again for every range,
   so id, session and proof are in the query and there is no nonce - the
   proof is of "link3 slice <session> <library> <path> <offset> <length>", good for
   that part while the session lasts, which each asking makes longer.
   Until 62 such a call was "not signed at all" (the SHIELD's three 401s
   of 2026-12-17 18:39). */
static __attribute__((noinline)) const char *check_slice(const char *query) {
    char id[ID_LEN], s[NONCE_LEN + 1], proof[SHA256_HEX_LEN + 1], from[24], length[24], library[ID_LEN + 1];
    query_value(query, "id", id, sizeof id);
    query_value(query, "session", s, sizeof s);
    query_value(query, "proof", proof, sizeof proof);
    query_value(query, "path", asked_path, sizeof asked_path);
    query_value(query, "offset", from, sizeof from);
    query_value(query, "length", length, sizeof length);
    query_value(query, "library", library, sizeof library);
    lower(id);
    lower(s);
    lower(proof);
    const char *token = token_of(id);
    if (!token) {
        snprintf(refused_detail, sizeof refused_detail, "a sound's address: id %.8s... has no pairing here", id);
        return "not paired";
    }
    session_t *ses = find_session(id, s);
    if (!ses) {
        snprintf(refused_detail, sizeof refused_detail, "a sound's address: id %.8s...: no such session, or it "
                 "lasted out", id);
        return "session gone";
    }
    char want[SHA256_HEX_LEN], key[TOKEN_LEN];
    snprintf(key, sizeof key, "%s", token);
    lower(key);
    snprintf(signed_text, sizeof signed_text, "link3 slice %s %s %s %s %s", s, library, asked_path, from,
             length);
    hmac(key, signed_text, want);
    if (!same_secret(want, proof)) {
        snprintf(refused_detail, sizeof refused_detail, "a sound's address: id %.8s...: its proof does not match",
                 id);
        return "not paired";
    }
    ses->last_ms = now_ms();
    pair_used(id);
    return NULL;
}

/* Why a call is refused (401's "error"), or NULL when it is good: link 2's
   headers checked (12b), else link 1's X-Link-Token. refused_detail
   gets the failure itself. Never inlined (delivery 51, as do_info,
   do_books and do_book): its buffers are then on core 0's stack only
   while it runs, not added to the others' in on_recv's frame. */
static __attribute__((noinline)) const char *check_call(const char *req, const char *method, const char *target) {
    char id[ID_LEN], s[NONCE_LEN + 1], nonce[NONCE_LEN + 1], proof[SHA256_HEX_LEN + 1];
    header_value(req, "X-Link-Id", id, sizeof id);
    if (!id[0]) {                        /* link 1: the token sent */
        char token[TOKEN_LEN];
        header_value(req, "X-Link-Token", token, sizeof token);
        if (!token[0]) {
            const char *q = strchr(target, '?');
            if (q)
                query_value(q + 1, "token", token, sizeof token);
        }
        if (token_known(token))
            return NULL;
        snprintf(refused_detail, sizeof refused_detail, "%s",
                 token[0] ? "link 1: a token not known here"
                          : "no X-Link-Id and no token - the call not signed at all");
        return "not paired";
    }
    header_value(req, "X-Link-Session", s, sizeof s);
    header_value(req, "X-Link-Nonce", nonce, sizeof nonce);
    header_value(req, "X-Link-Proof", proof, sizeof proof);
    lower(id);
    lower(s);
    lower(nonce);
    lower(proof);
    const char *token = token_of(id);
    if (!token) {
        snprintf(refused_detail, sizeof refused_detail, "link 2: id %.8s... has no pairing here", id);
        return "not paired";
    }
    session_t *ses = find_session(id, s);
    if (!ses) {
        snprintf(refused_detail, sizeof refused_detail, "link 2: id %.8s...: %s", id,
                 s[0] ? "no such session, or it lasted out" : "no X-Link-Session");
        return "session gone";
    }
    if (!is_nonce(nonce)) {
        snprintf(refused_detail, sizeof refused_detail, "link 2: id %.8s...: %s", id,
                 nonce[0] ? "X-Link-Nonce not 32 hex digits" : "no X-Link-Nonce");
        return "not paired";
    }
    /* the target signed un-escaped, '+' left as it is (12b) */
    char *t = malloc(strlen(target) + 1);
    if (!t) {
        snprintf(refused_detail, sizeof refused_detail, "out of memory checking the proof");
        return "session gone";
    }
    strcpy(t, target);
    unescape(t, false);
    snprintf(signed_text, sizeof signed_text, "link2 call %s %s %s %s", s, nonce, method, t);
    free(t);
    char want[SHA256_HEX_LEN];
    char key[TOKEN_LEN];
    snprintf(key, sizeof key, "%s", token);
    lower(key);
    hmac(key, signed_text, want);
    if (!same_secret(want, proof)) {     /* a wrong proof uses no nonce up */
        snprintf(refused_detail, sizeof refused_detail, "link 2: id %.8s...: %s", id,
                 proof[0] ? "X-Link-Proof does not match - signed over another text (method, target)"
                          : "no X-Link-Proof");
        return "not paired";
    }
    for (int i = 0; i < SESSION_NONCES; i++)
        if (strcmp(ses->nonces[i], nonce) == 0) {
            snprintf(refused_detail, sizeof refused_detail, "link 2: id %.8s...: a nonce sent again", id);
            return "used again";
        }
    snprintf(ses->nonces[ses->next], NONCE_LEN, "%s", nonce);
    ses->next = (ses->next + 1) % SESSION_NONCES;
    ses->last_ms = now_ms();
    pair_used(id);
    return NULL;
}

/* ---- names for the home screen (delivery 98) -------------------------------- */

/* Text as the screen's font can write it, into out (cap bytes): the plain
   characters, "?" for each other one. */
static void plain_words(const char *from, const char *end, char *out, size_t cap) {
    size_t n = 0;
    for (const char *p = from; *p && p != end && n + 1 < cap; p++) {
        unsigned char ch = (unsigned char)*p;
        if (ch >= ' ' && ch < 127)
            out[n++] = (char)ch;
        else if ((ch & 0xC0) != 0x80)    /* the first byte of a character: its others are passed over */
            out[n++] = '?';
    }
    out[n] = '\0';
}

/* A book's name from its path: its file's name without what follows its
   last stop, a "_" a space - "/potter/The_Goblet_of_Fire.epub" is "The Goblet
   of Fire". */
static void book_words(const char *path, char *out, size_t cap) {
    const char *name = strrchr(path, '/');
    name = name ? name + 1 : path;
    const char *end = strrchr(name, '.');
    plain_words(name, end && end != name ? end : NULL, out, cap);
    for (char *p = out; *p; p++)
        if (*p == '_')
            *p = ' ';
}

/* A reader's name for the screen. A NAME WITH "+" AND NO BLANK IS ONE KEPT AS IT
   CAME IN A FORM, before 92 took that apart ("NVIDIA+SHIELD+Android+TV", the
   owner's ResTouch 2026-12-20): its "+" are blanks here. The pairing's own text
   is left as it is. */
static void name_words(const char *name, char *out, size_t cap) {
    plain_words(name, NULL, out, cap);
    if (strchr(out, '+') && !strchr(out, ' '))
        for (char *p = out; *p; p++)
            if (*p == '+')
                *p = ' ';
}

/* Who a call is from: the name the reader of that id paired under, else the
   name of a reader heard at addr (NULL: not known), else the address. */
static void reader_words(const char *id, const ip_addr_t *addr, char *out, size_t cap) {
    const char *name = NULL;
    for (int i = 0; id[0] && i < pair_count; i++)
        if (strcmp(pairs[i].id, id) == 0)
            name = pairs[i].name;
    for (int i = 0; !(name && name[0]) && addr && i < READERS_MAX; i++)
        if (readers[i].id[0] && ip_addr_cmp(&readers[i].addr, addr))
            name = readers[i].name;
    if (!(name && name[0]))
        name = addr ? ipaddr_ntoa(addr) : "a reader";
    name_words(name, out, cap);
}

/* A reader heard, by the name it says now - its address when it says none. */
static void heard_words(const reader_t *r, char *out, size_t cap) {
    name_words(r->name[0] ? r->name : ipaddr_ntoa(&r->addr), out, cap);
}

/* ---- the server ------------------------------------------------------------ */

/* What reader id says itself of what it plays; NULL: nothing (below). */
static const fed_t *fed_says(const char *id);

/* Frees a connection's slot (its pcb already let go of). */
static void free_conn(lconn_t *c) {
    /* a sound it sent is what was last played, for the home screen (delivery 98;
       a sound alone since 112 - not a block, not a copy) */
    const char *sent = c->part && !c->aside && c->sound ? c->sound->path : NULL;
    if (sent && sent[0] && !fed_says(c->part_id)) {   /* (one that says it itself: do_playing) */
        book_words(sent, last_sent.what, sizeof last_sent.what);
        reader_words(c->part_id, NULL, last_sent.who, sizeof last_sent.who);
        last_sent.us = time_us_64();
    }
    if (c->book)
        card_stream_stop();
    free(c->out);
    free(c->held_query);
    free(c->list_held);
    catalog_list_close(c->list_it);
    card_part_close(c->part);
    if (c->sound) {                      /* its player may ask again (a seek): sounds_look ends it */
        c->sound->conns--;
        c->sound->left_ms = now_ms();
    }
    memset(c, 0, sizeof *c);
}

/* Closes a connection - aborted when abort_it (given up: its other end
   may never answer a close). Returns ERR_ABRT when it was aborted. */
static err_t end_conn(lconn_t *c, bool abort_it) {
    err_t r = ERR_OK;
    struct tcp_pcb *pcb = c->pcb;
    /* a book not all acknowledged: lwIP may still hold its bytes,
       pointing into the card's buffers that the next stream reads into -
       aborted, not closed, so nothing more is sent from them (delivery
       19) */
    bool book_unsent = c->book && c->acked < (uint64_t)c->head_len + c->body_total;
    if (pcb) {
        tcp_arg(pcb, NULL);
        tcp_recv(pcb, NULL);
        tcp_sent(pcb, NULL);
        tcp_err(pcb, NULL);
        if (abort_it || book_unsent || tcp_close(pcb) != ERR_OK) {
            tcp_abort(pcb);
            r = ERR_ABRT;
        }
    }
    free_conn(c);
    return r;
}

/* Closes a connection (end_conn, not given up). Returns ERR_ABRT when
   it had to be aborted. */
static err_t close_conn(lconn_t *c) {
    return end_conn(c, false);
}

/* Gives lwIP as much of a /books list as it takes (below). */
static err_t pump_list(lconn_t *c);
/* Gives lwIP the next of a player's sound (below). */
static err_t pump_slice(lconn_t *c);

/* The player of sound c takes more than it has been given: its window is
   open. A player that has enough for now, or stands paused, lets it shut;
   it opens in pieces as it plays, so half of the widest it ever was is
   open (a segment would do for a player that keeps its buffer full). */
static bool sound_wanted(const lconn_t *c) {
    uint32_t open = c->pcb->snd_wnd_max / 2u;
    if (open > 8u * TCP_MSS)
        open = 8u * TCP_MSS;
    return c->part && !c->aside && (uint64_t)c->head_len + c->part_sent + c->part_left > c->acked &&
           c->pcb->snd_wnd >= open;
}

/* How long the player of sound c has waited with nothing acknowledged, in
   ms: since its last bytes, or since it wanted more - a pause is not a
   wait. */
static uint32_t sound_waits(const lconn_t *c) {
    uint32_t moved = now_ms() - c->moved_ms, wanted = now_ms() - c->wanted_ms;
    return moved < wanted ? moved : wanted;
}

/* A player waits for its sound now: books give way. */
static bool sound_first(void) {
    for (int i = 0; i < CONNS_MAX; i++)
        if (conns[i].pcb && conns[i].wanted && conns[i].part_sent < conns[i].first_bytes &&
            sound_waits(&conns[i]) < SOUND_GONE_MS)
            return true;
    return false;
}

/* A block of a book is being sent beside the stream (delivery 70): a whole
   book gives way to the page a reader waits for. */
static bool block_first(void) {
    for (int i = 0; i < CONNS_MAX; i++)
        if (conns[i].pcb && conns[i].aside && now_ms() - conns[i].moved_ms < SOUND_GONE_MS)
            return true;
    return false;
}

/* A piece of a sound is on its way by /book (below). */
static bool piece_first(void);

/* The most bytes of the stream's book on the way now. */
static uint32_t book_share(const lconn_t *c) {
    if (c->whole)
        return sound_first() || block_first() ? BOOK_BESIDE_SOUND : UINT32_MAX;
    if (c->piece)                        /* a sound itself (delivery 120) */
        return UINT32_MAX;
    return sound_first() || piece_first() ? BLOCK_BESIDE_SOUND : UINT32_MAX;
}

/* Gives lwIP what it takes of the answer: its text, then the book from
   the card's stream as core 1 reads it. Returns ERR_ABRT when the
   connection was aborted. */
static err_t pump(lconn_t *c) {
    while (c->out && c->out_pos < c->out_len) {
        u16_t room = tcp_sndbuf(c->pcb);
        if (room == 0 || tcp_sndqueuelen(c->pcb) >= TCP_SND_QUEUELEN - 1)
            break;
        size_t n = c->out_len - c->out_pos;
        if (n > room)
            n = room;
        if (tcp_write(c->pcb, c->out + c->out_pos, (u16_t)n, TCP_WRITE_FLAG_COPY) != ERR_OK)
            break;
        c->out_pos += n;
    }
    if (c->out && c->out_pos == c->out_len) {
        free(c->out);
        c->out = NULL;
    }
    if (!c->out && c->list_next >= 0 && pump_list(c) == ERR_ABRT)
        return ERR_ABRT;
    if (!c->out && c->part && pump_slice(c) == ERR_ABRT)
        return ERR_ABRT;
    uint32_t most = book_share(c);
    while (!c->out && c->book && c->body_queued < c->body_total) {
        /* a player's sound goes first (delivery 69): link_poll asks here
           again each time round, so the book goes on at once after */
        uint64_t flying = (uint64_t)c->head_len + c->body_queued - c->acked;
        if (flying >= most || (flying > 0 && most - flying < TCP_MSS))
            break;                       /* whole segments */
        /* room first: a buffer asked for only when lwIP can take it, so
           "empty" counts only the WiFi truly waiting for the card */
        if (tcp_sndbuf(c->pcb) == 0 || tcp_sndqueuelen(c->pcb) >= TCP_SND_QUEUELEN - 1)
            break;
        if (c->avail == 0) {
            int n = card_stream_get(&c->data);
            if (n == 0)
                break;                   /* core 1 still reading */
            if (n < 0) {
                printf("link: the book ended early on the card: %s\n", c->book_path);
                return close_conn(c);
            }
            c->avail = n;
        }
        u16_t room = tcp_sndbuf(c->pcb);
        if (room == 0 || tcp_sndqueuelen(c->pcb) >= TCP_SND_QUEUELEN - 1)
            break;
        uint32_t n = (uint32_t)c->avail;
        if (n > room)
            n = room;
        if ((uint64_t)n > c->body_total - c->body_queued)
            n = (uint32_t)(c->body_total - c->body_queued);
        if (n > most - flying)
            n = (uint32_t)(most - flying);
        /* no copy (delivery 19): lwIP sends from the card's buffer, given
           back to core 1 once the reader has acknowledged it (on_sent) */
        if (tcp_write(c->pcb, c->data, (u16_t)n, 0) != ERR_OK)
            break;
        c->data += n;
        c->avail -= (int)n;
        c->body_queued += n;
    }
    tcp_output(c->pcb);
    return ERR_OK;
}

/* Sends an answer made of text (status line, headers, body). */
static err_t answer(lconn_t *c, int status, const char *reason, const char *type, text_t *body) {
    text_t x = {0};
    text_printf(&x, "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nConnection: close\r\n\r\n",
                status, reason, type, (unsigned)(body ? body->len : 0));
    if (body && body->t)
        text_add(&x, body->t, body->len);
    if (x.failed || (body && body->failed)) {
        free(x.t);
        return close_conn(c);
    }
    c->answered = true;
    c->out = x.t;
    c->out_len = x.len;
    c->out_pos = 0;
    return pump(c);
}

/* The request's method and path into out (cap bytes) - never its query,
   which may carry a link-1 token (CLAUDE.md: secrets never logged). */
static void req_path(const lconn_t *c, char *out, size_t cap) {
    size_t n = 0;
    for (size_t i = 0; i < c->len && n + 1 < cap; i++) {
        char ch = c->req[i];
        if (ch == '?' || ch == '\r' || ch == '\n')
            break;
        if (ch == ' ' && n > 0 && strchr(out, ' ') != NULL)
            break;                       /* the end of the path */
        out[n++] = (ch >= 32 && ch < 127) ? ch : '.';
        out[n] = '\0';
    }
    out[n] = '\0';
}

/* Why the books cannot be had, as last said in the log (answer_not_now);
   put back to NULL when a card is there again (link_card_changed). */
static const char *not_now_said;

/* Sends {"ok":false,"error":why} with status - and says so on the serial
   port and in the log (delivery 35: a refusal left no line). */
static err_t answer_error(lconn_t *c, int status, const char *reason, const char *why) {
    char what[80];
    req_path(c, what, sizeof what);
    printf("link: refused %d (%s%s%s): %s from %s\n", status, why, refused_detail[0] ? " - " : "",
           refused_detail, what, c->pcb ? ipaddr_ntoa(&c->pcb->remote_ip) : "?");
    refused_detail[0] = '\0';           /* said once, with its own call */
    text_t b = {0};
    text_add(&b, "{\"ok\":false,\"error\":", 20);
    text_json(&b, why);
    text_add(&b, "}", 1);
    err_t r = answer(c, status, reason, "application/json; charset=utf-8", &b);
    free(b.t);
    return r;
}

/* /books and /book with the library here and no list to read - it is being made,
   or (delivery 59) a read of the catalogue failed: 503, NOT an
   empty list and not "no such book" (delivery 56,
   the owner 2026-12-18 08:57: "every ejection/insertion cycle causes
   the reader to re-fetch the books"). Until 56 /books answered 200 with
   no books while the card was out: a reader asking every 20 s took the
   books as gone, and as new ones when the card was back. A list that
   FAILS does not undo what a reader has (Link-protocol.md 7). Said in
   the log once for each time the card is away - a reader asks again
   every 20 s (a failed read has catalog.c's own line each time). */
static err_t answer_not_now(lconn_t *c) {
    static const char why[] = "not ready - the card's list of books is being read";
    if (not_now_said != why) {
        not_now_said = why;
        return answer_error(c, 503, "Service Unavailable", why);
    }
    text_t b = {0};
    text_printf(&b, "{\"ok\":false,\"error\":\"%s\"}", why);
    err_t r = answer(c, 503, "Service Unavailable", "application/json; charset=utf-8", &b);
    free(b.t);
    return r;
}

/* GET /info (5; 12a): who this is, and with ?client=&nonce= the pairing
   proved, bound to the address the call came in on, and a session. */
static __attribute__((noinline)) err_t do_info(lconn_t *c, const char *query) {
    char client[ID_LEN + 8], nonce[NONCE_LEN + 8];
    query_value(query, "client", client, sizeof client);
    query_value(query, "nonce", nonce, sizeof nonce);
    tidy(client);
    lower(client);
    lower(nonce);
    text_t b = {0};
    text_printf(&b, "{\"link\":3,\"app\":\"BookManager\",\"name\":\"%s\"", my_name);
    if (my_nick[0])                      /* only when given (Link-protocol.md 2) */
        text_printf(&b, ",\"nick\":\"%s\"", my_nick);
    char changes[24];
    changes_text(changes, sizeof changes);
    text_printf(&b, ",\"id\":\"%s\",\"changes\":\"%s\"", my_id, changes);
    if (client[0]) {
        const char *token = is_nonce(nonce) ? token_of(client) : NULL;
        text_printf(&b, ",\"paired\":%s", token ? "true" : "false");
        if (token) {
            char here[32], text[256], proof[SHA256_HEX_LEN], key[TOKEN_LEN];
            snprintf(here, sizeof here, "%s:%u", ip4addr_ntoa(ip_2_ip4(&c->pcb->local_ip)), LINK_HTTP_PORT);
            snprintf(text, sizeof text, "link2 server %s %s %s %s", my_id, client, nonce, here);
            snprintf(key, sizeof key, "%s", token);
            lower(key);
            hmac(key, text, proof);
            text_printf(&b, ",\"proof\":\"%s\",\"session\":\"%s\",\"lasts\":%d", proof, new_session(client),
                        SESSION_LASTS);
        }
    } else {
        char token[TOKEN_LEN];
        header_value(c->req, "X-Link-Token", token, sizeof token);
        text_printf(&b, ",\"paired\":%s", token_known(token) ? "true" : "false");
    }
    text_printf(&b, ",\"ticket\":false,\"headless\":false,\"version\":");
    text_json(&b, my_version);
    text_add(&b, "}", 1);
    err_t r = answer(c, 200, "OK", "application/json; charset=utf-8", &b);
    free(b.t);
    return r;
}

/* GET /books (5): the card's books, as bookmanagerd lists them. */
/* The /books list's end, after the last book. */
#define LIST_END "]}"

/* Book k's entry of the /books list into x (with the comma before it
   when it is not the first). */
static void book_entry(text_t *x, const card_book_t *k, bool first) {
    const char *name = strrchr(k->path, '/');
    text_add(x, first ? "{\"path\":" : ",{\"path\":", first ? 8 : 9);
    text_json(x, k->path + (k->path[0] == '/'));   /* from the library's root (Link-libraries.md 5) */
    text_add(x, ",\"name\":", 8);
    text_json(x, name ? name + 1 : k->path);
    text_printf(x, ",\"size\":%llu,\"modified\":\"%s\","
                   "\"downloadable\":\"always\",\"streamable\":true}",
                (unsigned long long)k->size, k->modified);
}

/* A book of the catalogue's, read for a list (static: core 0's stack is
   4 KB; core 0 only, one at a time). */
static card_book_t list_book;

/* Whether the library a call names is the one in the slot (Link-libraries.md 7):
   ASKED ON EVERY CALL - another card's book may lie at the same path. When not,
   the call is answered and what came of it is in out. */
static bool library_here(lconn_t *c, const char *query, err_t *out) {
    char asked[ID_LEN + 8];
    query_value(query, "library", asked, sizeof asked);
    lower(asked);
    if (!asked[0]) {
        *out = answer_error(c, 400, "Bad Request", "no library given");
        return false;
    }
    if (!cardlib_id()[0] || strcmp(asked, cardlib_id()) != 0) {
        *out = answer_error(c, 409, "Conflict", "library not here");
        return false;
    }
    return true;
}

/* A path a caller gives, from the library's root ("Harry Potter/Book 1.epub"),
   made the catalogue's ("/Harry Potter/Book 1.epub"), in place; false when it is
   none that is served (Link-libraries.md 5). t has cap bytes. */
static bool path_from_root(char *t, size_t cap) {
    size_t n = strlen(t);
    if (n == 0 || n + 2 > cap || strchr(t, '\\'))
        return false;
    for (const char *p = t; p; p = strchr(p, '/') ? strchr(p, '/') + 1 : NULL)
        if (*p == '/' || *p == '.' || *p == '\0')   /* an empty part, or one that begins with a dot */
            return false;
    memmove(t + 1, t, n + 1);
    t[0] = '/';
    return true;
}

/* GET /libraries (Link-libraries.md 7): the one library here, or none - and then
   why, for a person. */
static __attribute__((noinline)) err_t do_libraries(lconn_t *c) {
    lib_watch();
    text_t b = {0};
    text_printf(&b, "{\"libraries\":[");
    if (lib.id[0]) {
        text_printf(&b, "{\"id\":\"%s\",\"name\":", lib.id);
        text_json(&b, lib.name);
        text_printf(&b, ",\"revision\":\"%s\",\"books\":%d,\"ready\":%s}]}", lib.revision, lib.books,
                    lib.ready ? "true" : "false");
    } else {
        text_add(&b, "],\"note\":", 9);
        text_json(&b, lib.note);
        text_add(&b, "}", 1);
    }
    err_t r = answer(c, 200, "OK", "application/json; charset=utf-8", &b);
    free(b.t);
    return r;
}

/* GET /books (5): the card's books, from its catalogue (catalog.h,
   delivery 46) - SENT A BOOK AT A TIME (delivery 45): one walk through
   the catalogue counts the length, then the header and "{"books":[" go
   out and pump gives lwIP the entries of a second walk as there is
   room, then the end. The catalogue's scan waits while a list is going
   (link_listing), so both walks agree. */
static __attribute__((noinline)) err_t do_books(lconn_t *c, const char *query) {
    err_t e;
    if (!library_here(c, query, &e))
        return e;
    lib_watch();                         /* the revision is of THIS list */
    if (!lib.ready || !catalog_ready())  /* being read: not "no books" (delivery 56) */
        return answer_not_now(c);
    char head[120];
    int head_len = snprintf(head, sizeof head, "{\"library\":\"%s\",\"revision\":\"%s\",\"books\":[", lib.id,
                            lib.revision);
    void *it = catalog_list_open();
    size_t body = (size_t)head_len + strlen(LIST_END);
    int count = 0, got = -1;             /* -1: not read - also when the walk did not begin */
    while (it && (got = catalog_list_next(it, &list_book)) == 1) {
        text_t e = {0};
        book_entry(&e, &list_book, count == 0);
        if (e.failed) {
            free(e.t);
            catalog_list_close(it);
            return close_conn(c);
        }
        body += e.len;
        count++;
        free(e.t);
    }
    catalog_list_close(it);
    if (got < 0)                         /* a failed read is not the end of the list (delivery 59) */
        return answer_not_now(c);
    text_t x = {0};
    text_printf(&x, "HTTP/1.1 200 OK\r\nContent-Type: application/json; charset=utf-8\r\nContent-Length: %u\r\n"
                    "Connection: close\r\n\r\n%s", (unsigned)body, head);
    if (x.failed) {
        free(x.t);
        return close_conn(c);
    }
    c->list_it = count ? catalog_list_open() : NULL;
    if (count && !c->list_it) {
        free(x.t);
        return answer_not_now(c);
    }
    c->answered = true;
    c->out = x.t;
    c->out_len = x.len;
    c->out_pos = 0;
    c->list_next = 0;
    c->list_count = count;
    return pump(c);
}

/* Gives lwIP as much of a /books list as it takes (do_books): the next
   entries, then the end. An entry read but not taken (no room) is kept
   in list_held for the next call. Returns ERR_ABRT when the connection
   was aborted. */
static err_t pump_list(lconn_t *c) {
    while (c->list_next >= 0) {
        if (!c->list_held) {             /* the next piece made */
            text_t e = {0};
            if (c->list_next < c->list_count) {
                if (catalog_list_next(c->list_it, &list_book) != 1) {   /* changed under the list, or not read */
                    free(e.t);
                    return end_conn(c, true);
                }
                book_entry(&e, &list_book, c->list_next == 0);
            } else {
                text_add(&e, LIST_END, strlen(LIST_END));
            }
            if (e.failed) {
                free(e.t);
                return end_conn(c, true);
            }
            c->list_held = e.t;
            c->list_held_len = e.len;
        }
        if (tcp_sndbuf(c->pcb) < c->list_held_len || tcp_sndqueuelen(c->pcb) >= TCP_SND_QUEUELEN - 1 ||
            tcp_write(c->pcb, c->list_held, (u16_t)c->list_held_len, TCP_WRITE_FLAG_COPY) != ERR_OK)
            break;                       /* no room now: on_sent comes back */
        free(c->list_held);
        c->list_held = NULL;
        if (c->list_next < c->list_count) {
            c->list_next++;
        } else {
            c->list_next = -1;           /* the end sent */
            catalog_list_close(c->list_it);
            c->list_it = NULL;
        }
    }
    return ERR_OK;
}

/* A list is going to a reader (link.h). */
bool link_listing(void) {
    for (int i = 0; i < CONNS_MAX; i++)
        if (conns[i].pcb && conns[i].list_it)
            return true;
    return false;
}

/* ---- what a reader plays: its word (delivery 120), its blocks (119) -------- */

/* It plays, as far as can be told. */
static bool fed_plays(const fed_t *f) {
    return f->used && (f->said == SAID_PLAYING || (f->said == SAID_NOTHING && f->joins >= FED_JOINS));
}

/* What reader id says itself; NULL when it says nothing. */
static const fed_t *fed_says(const char *id) {
    for (int i = 0; id[0] && i < FED_MAX; i++)
        if (feds[i].used && feds[i].said != SAID_NOTHING && strcmp(feds[i].id, id) == 0)
            return &feds[i];
    return NULL;
}

/* It plays no more: what was last played, for the home screen, and a line. */
static __attribute__((noinline)) void fed_ended(const fed_t *f, const char *why) {
    if (!fed_plays(f) && f->said != SAID_PAUSED)
        return;
    snprintf(last_sent.what, sizeof last_sent.what, "%s", f->what);
    reader_words(f->id, &f->addr, last_sent.who, sizeof last_sent.who);
    last_sent.us = f->us;
    printf("link: \"%s\" plays no more on %s - %s\n", f->what, last_sent.who, why);
}

/* The same, and its record free. */
static void fed_over(fed_t *f, const char *why) {
    if (f->used)
        fed_ended(f, why);
    memset(f, 0, sizeof *f);
}

/* All of them over: the card changed, or the link goes down. */
static void feds_over(const char *why) {
    for (int i = 0; i < FED_MAX; i++)
        fed_over(&feds[i], why);
}

/* Each time round (link_poll): those that said nothing for SAID_GONE_MS - one
   whose blocks still come is told by them again -, and those told by their
   blocks that asked for nothing for FED_GONE_MS. */
static void feds_look(void) {
    for (int i = 0; i < FED_MAX; i++) {
        fed_t *f = &feds[i];
        if (!f->used)
            continue;
        bool blocks = now_ms() - f->ms < FED_GONE_MS;
        if (f->said != SAID_NOTHING) {
            if (now_ms() - f->said_ms < SAID_GONE_MS)
                continue;
            if (!blocks || f->said != SAID_PLAYING || f->joins < FED_JOINS)
                fed_over(f, "nothing heard of it for a minute and a half");
            else
                f->said = SAID_NOTHING;
        } else if (!blocks) {
            fed_over(f, "no more of it asked for in a minute");
        }
    }
}

/* The record of the reader on c (its id in part_id): the one it has, or a new
   one - in place of the one heard of longest ago. */
static fed_t *fed_of(const lconn_t *c) {
    fed_t *old = &feds[0];
    for (int i = 0; i < FED_MAX; i++) {
        fed_t *o = &feds[i];
        if (o->used && strcmp(o->id, c->part_id) == 0 && (o->id[0] || ip_addr_cmp(&o->addr, &c->pcb->remote_ip))) {
            o->addr = c->pcb->remote_ip;
            return o;
        }
        if (old->used && (!o->used || now_ms() - o->ms > now_ms() - old->ms))
            old = o;
    }
    fed_over(old, "others are looked at");
    old->used = true;
    snprintf(old->id, sizeof old->id, "%s", c->part_id);
    old->addr = c->pcb->remote_ip;
    old->ms = now_ms();
    return old;
}

/* A book by its path, for a fed_t: FNV-1a, never 0. */
static uint32_t path_hash(const char *path) {
    uint32_t h = 2166136261u;
    for (const char *p = path; *p; p++)
        h = (h ^ (uint8_t)*p) * 16777619u;
    return h ? h : 1u;
}

/* A block of asked_book is sent on c, count bytes from offset: is it a piece of
   the sound that its reader plays? */
static __attribute__((noinline)) bool fed_block(const lconn_t *c, uint64_t offset, uint64_t count) {
    if (count <= FED_LEAST)
        return false;
    fed_t *f = fed_of(c);
    uint32_t book = path_hash(asked_book.path);
    /* the piece it goes on from; else the oldest gives way to it */
    int at = -1, oldest = 0;
    for (int i = 0; i < FED_ENDS; i++) {
        if (f->ends[i].book == book && offset <= f->ends[i].end && f->ends[i].end - offset <= FED_OVERLAP &&
            offset + count > f->ends[i].end && now_ms() - f->ends[i].ms < FED_GONE_MS)
            at = i;
        if (f->ends[oldest].book &&
            (!f->ends[i].book || now_ms() - f->ends[i].ms > now_ms() - f->ends[oldest].ms))
            oldest = i;
    }
    bool joined = at >= 0 && f->ends[at].length % FED_ROUND != 0;
    bool played = fed_plays(f);
    if (joined && f->joins < FED_JOINS)
        f->joins++;
    /* a file of an audiobook's begun, or a place jumped to: it goes on */
    const char *type = catalog_type(asked_book.path);
    bool audio = type && strncmp(type, "audio/", 6) == 0;
    if (joined || !played || audio)
        f->ms = now_ms();
    if (f->said == SAID_NOTHING && (joined || (played && audio))) {
        book_words(asked_book.path, f->what, sizeof f->what);
        f->us = time_us_64();
    }
    if (at < 0)
        at = oldest;
    f->ends[at].book = book;
    f->ends[at].end = offset + count;
    f->ends[at].length = (uint32_t)count;
    f->ends[at].ms = now_ms();
    if (fed_plays(f) && !played) {
        char who[LINK_HOME_WHO];
        reader_words(f->id, &f->addr, who, sizeof who);
        printf("link: \"%s\" plays on %s - its sound is taken by blocks\n", f->what, who);
    }
    return fed_plays(f) && (joined || audio || book == f->said_book);
}

/* A piece of a sound that plays is on its way by /book (delivery 120): it goes as
   a /slice does. One that acknowledged nothing for SOUND_GONE_MS is not waited
   for. */
static bool piece_first(void) {
    for (int i = 0; i < CONNS_MAX; i++)
        if (conns[i].pcb && conns[i].piece && now_ms() - conns[i].moved_ms < SOUND_GONE_MS)
            return true;
    return false;
}

/* A reader plays (link.h). */
bool link_playing(void) {
    for (int i = 0; i < FED_MAX; i++)
        if (fed_plays(&feds[i]))
            return true;
    return false;
}

/* POST /playing?library=L&path=P&state=playing|paused|stopped (delivery 120): what
   the caller plays - the file heard, however it came by it, its own copy too. Said
   again every 30 s; a line in the log only when it changed. What else is in the
   query is not looked at: more may come. */
static __attribute__((noinline)) err_t do_playing(lconn_t *c, const char *query) {
    char word[12], who[LINK_HOME_WHO];
    err_t e;
    if (!library_here(c, query, &e))
        return e;
    query_value(query, "state", word, sizeof word);
    int said = strcmp(word, "playing") == 0   ? SAID_PLAYING
               : strcmp(word, "paused") == 0  ? SAID_PAUSED
               : strcmp(word, "stopped") == 0 ? SAID_STOPPED
                                              : SAID_NOTHING;
    if (said == SAID_NOTHING)
        return answer_error(c, 400, "Bad Request", "state is playing, paused or stopped");
    query_value(query, "path", asked_path, sizeof asked_path);
    if (!path_from_root(asked_path, sizeof asked_path))
        return answer_error(c, 404, "Not Found", "no such book");
    if (said != SAID_STOPPED) {          /* (stopped: whatever became of the book) */
        if (!catalog_ready())
            return answer_not_now(c);
        int there = catalog_find(asked_path, &asked_book);
        if (there < 0)
            return answer_not_now(c);
        if (!there)
            return answer_error(c, 404, "Not Found", "no such book");
    }
    header_value(c->req, "X-Link-Id", c->part_id, sizeof c->part_id);
    lower(c->part_id);
    fed_t *f = fed_of(c);
    uint32_t book = path_hash(asked_path);
    bool news = f->said != said || f->said_book != book;
    if (said == SAID_STOPPED) {
        fed_ended(f, "it says so");
        f->joins = 0;                    /* its blocks looked at anew */
        memset(f->ends, 0, sizeof f->ends);
    } else {
        book_words(asked_path, f->what, sizeof f->what);
        if (said == SAID_PLAYING || f->said != SAID_PAUSED)
            f->us = time_us_64();        /* (paused: when it stopped being heard) */
        if (news) {
            reader_words(f->id, &f->addr, who, sizeof who);
            printf("link: \"%s\" %s %s - it says so\n", f->what, said == SAID_PLAYING ? "plays on" : "is paused on",
                   who);
        }
    }
    f->said = said;
    f->said_ms = f->ms = now_ms();
    f->said_book = book;
    text_t b = {0};
    text_add(&b, "{\"ok\":true}", 11);
    e = answer(c, 200, "OK", "application/json; charset=utf-8", &b);
    free(b.t);
    return e;
}

/* Sends the count bytes from offset of asked_book that the header x tells
   of BESIDE THE STREAM (delivery 70): a block asked for while a whole book
   is sent, from a file of its own as a sound is. Until then it was held 5
   s and refused - a reader that copies a book into its cache could not
   open that same book meanwhile (the owner's SHIELD, 2026-12-19 11:42). */
static __attribute__((noinline)) err_t send_aside(lconn_t *c, uint64_t offset, uint64_t count) {
    c->part = card_part_open(asked_book.path);
    if (!c->part) {
        free(c->out);
        c->out = NULL;
        return answer_error(c, 503, "Service Unavailable", "the book could not be opened - try again");
    }
    c->aside = true;
    c->part_at = offset;
    c->part_left = count;
    c->part_sent = 0;
    c->body_total = count;
    memcpy(c->book_path, asked_book.path, sizeof c->book_path);
    c->book_path[sizeof c->book_path - 1] = '\0';
    printf("link: sending %s from %llu, %llu bytes - beside the book being sent\n", asked_book.path,
           (unsigned long long)offset, (unsigned long long)count);
    return pump(c);
}

/* GET /book?path=P&offset=N[&length=L] (5): the book from N to its end,
   or exactly min(L, 16 MiB, size - N) bytes - from the card, read ahead
   by core 1. */
static __attribute__((noinline)) err_t do_book(lconn_t *c, const char *query) {
    char num[24];
    err_t e;
    if (!library_here(c, query, &e))
        return e;
    query_value(query, "path", asked_path, sizeof asked_path);
    if (!path_from_root(asked_path, sizeof asked_path))
        return answer_error(c, 404, "Not Found", "no such book");
    if (!catalog_ready())                /* not "no such book" (delivery 56) */
        return answer_not_now(c);
    int there = catalog_find(asked_path, &asked_book);
    if (there < 0)                       /* a failed read is not "no such book" (delivery 59) */
        return answer_not_now(c);
    if (!there)
        return answer_error(c, 404, "Not Found", "no such book");
    if (card_filling())
        return answer_error(c, 503, "Service Unavailable", "the card is being filled for a test - try again after");
    header_value(c->req, "X-Link-Id", c->part_id, sizeof c->part_id);   /* who has it (delivery 98) */
    lower(c->part_id);
    query_value(query, "length", num, sizeof num);
    bool block = num[0] != '\0';
    bool in_use = card_stream_busy() || ended.due;
    if (in_use && !block) {
        /* held for the stream (delivery 36): link_poll sends it when the
           stream is free, or refuses it after BOOK_HOLD_MS; what holds
           the stream said (delivery 35) - acknowledged lately or still,
           and to whom */
        query_value(query, "offset", num, sizeof num);
        printf("link: asked for %s from %s while the card's stream is busy - held up to %u s\n", asked_path,
               num[0] ? num : "0", BOOK_HOLD_MS / 1000u);
        for (int j = 0; j < CONNS_MAX; j++) {
            const lconn_t *o = &conns[j];
            if (o->pcb && o->book) {
                uint64_t have = o->acked > o->head_len ? o->acked - o->head_len : 0;
                printf("link: busy sending %s to %s: %llu of %llu bytes acknowledged, the last %lu ms ago\n",
                       o->book_path, ipaddr_ntoa(&o->pcb->remote_ip), (unsigned long long)have,
                       (unsigned long long)o->body_total, (unsigned long)(now_ms() - o->moved_ms));
            }
        }
        size_t qn = strlen(query) + 1;
        c->held_query = malloc(qn);
        if (!c->held_query)
            return answer_error(c, 503, "Service Unavailable", "another book is being sent - try again");
        memcpy(c->held_query, query, qn);
        c->held_ms = now_ms();
        c->answered = true;              /* more bytes of the request are not looked at */
        return ERR_OK;
    }
    const card_book_t *k = &asked_book;
    query_value(query, "offset", num, sizeof num);
    uint64_t offset = strtoull(num, NULL, 10);
    if (offset > k->size)
        offset = 0;
    query_value(query, "length", num, sizeof num);
    uint64_t count = k->size - offset;
    if (block) {
        uint64_t want = strtoull(num, NULL, 10);
        if (want > RANGE_MAX)
            want = RANGE_MAX;
        if (want < count)
            count = want;
    }
    if (!in_use && !card_stream_start_at(k->path, offset, count))
        return answer_error(c, 500, "Internal Server Error", "the book could not be read from the card");
    text_t x = {0};
    text_printf(&x, "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %llu\r\n"
                    "X-Link-Size: %llu\r\nX-Link-Offset: %llu\r\nConnection: close\r\n\r\n",
                block ? "application/octet-stream" : catalog_type(k->path), (unsigned long long)count,
                (unsigned long long)k->size, (unsigned long long)offset);
    if (x.failed) {
        free(x.t);
        if (!in_use)
            card_stream_stop();
        return close_conn(c);
    }
    c->answered = true;
    c->out = x.t;
    c->out_len = x.len;
    c->head_len = x.len;
    c->out_pos = 0;
    c->acked = 0;
    c->t0 = get_absolute_time();
    if (block)
        c->piece = fed_block(c, offset, count);
    if (in_use)
        return send_aside(c, offset, count);
    c->book = true;
    c->whole = !block;
    c->told_ms = now_ms();
    memset(&signs, 0, sizeof signs);     /* a new book's signs (delivery 25) */
    was_resending = false;
    was_shut = false;
    c->body_total = count;
    c->body_queued = 0;
    c->avail = 0;
    memcpy(c->book_path, k->path, sizeof c->book_path);   /* both CARD_BOOK_PATH, NUL-ended */
    c->book_path[sizeof c->book_path - 1] = '\0';
    printf("link: sending %s from %llu, %llu bytes\n", k->path, (unsigned long long)offset,
           (unsigned long long)count);
    return pump(c);
}

/* ---- a player's sound: /slice (5, 12b; delivery 62) ------------------------ */

/* Sounds being sent now. */
static unsigned slices_going(void) {
    unsigned n = 0;
    for (int i = 0; i < CONNS_MAX; i++)
        n += conns[i].pcb && conns[i].part && !conns[i].aside;
    return n;
}

/* A book, or a block of one, is being sent from the stream. */
static bool book_going(void) {
    for (int i = 0; i < CONNS_MAX; i++)
        if (conns[i].pcb && conns[i].book)
            return true;
    return false;
}

/* Blocks being sent beside the stream now. */
static unsigned asides_going(void) {
    unsigned n = 0;
    for (int i = 0; i < CONNS_MAX; i++)
        n += conns[i].pcb && conns[i].aside;
    return n;
}

/* A decimal number of a caller's, whole - digits only; -1 when it is
   none (or too big for a file). */
static int64_t whole_number(const char *t) {
    size_t n = strspn(t, "0123456789");
    return n > 0 && n < 18 && t[n] == '\0' ? (int64_t)strtoll(t, NULL, 10) : -1;
}

/* The Range header of req for a thing of total bytes (bookmanagerd's
   ParseByteRange): "bytes=a-b", "a-" or "-n" (the last n), the first
   when there are several, b cut to the end. False when there is none
   that can be given: the whole is answered. */
static bool byte_range(const char *req, int64_t total, int64_t *first, int64_t *last) {
    char v[64];
    header_value(req, "Range", v, sizeof v);
    if (strncasecmp(v, "bytes=", 6) != 0)
        return false;
    char *a = v + 6, *comma = strchr(a, ','), *dash;
    if (comma)
        *comma = '\0';
    while (*a == ' ')
        a++;
    dash = strchr(a, '-');
    if (!dash)
        return false;
    *dash = '\0';
    char *b = dash + 1;
    b[strcspn(b, " \t")] = '\0';
    a[strcspn(a, " \t")] = '\0';
    *last = total - 1;
    if (a[0] == '\0') {
        int64_t n = whole_number(b);
        if (n <= 0)
            return false;
        *first = n >= total ? 0 : total - n;
        return true;
    }
    *first = whole_number(a);
    if (b[0]) {
        *last = whole_number(b);
        if (*last > total - 1)
            *last = total - 1;
    }
    return *first >= 0 && *first <= *last;
}

/* A sound's type when its caller gave none: the file's own when it is an
   audiobook (delivery 73), else the link's "audio/mp4". */
static const char *slice_type(const char *path) {
    const char *type = catalog_type(path);
    return type && strncmp(type, "audio/", 6) == 0 ? type : "audio/mp4";
}

/* The sounds that share with c: c itself, and those whose player takes more
   now. A player that opens an .m4b asks it from the start, finds its index at
   the end, and asks again from there with the first one left open: that one
   halved the index's speed (the ResTouch, 2026-12-19 15:10; delivery 76). */
static unsigned slices_taking(const lconn_t *c) {
    unsigned n = 1;
    for (int i = 0; i < CONNS_MAX; i++)
        n += &conns[i] != c && conns[i].pcb && sound_wanted(&conns[i]);
    return n;
}

/* Gives lwIP the next of a sound - or of a block sent beside the stream -
   as much as its share in flight allows:
   read from the card here, copied by lwIP - nothing of the card's is
   held while a player stands paused. */
static err_t pump_slice(lconn_t *c) {
    unsigned n = c->aside ? asides_going() : slices_taking(c);
    bool first = sound_first();
    uint32_t share = (c->aside ? ASIDE_IN_FLIGHT : book_going() && !first ? SLICE_BESIDE_BOOK : SLICE_IN_FLIGHT) /
                     (n ? n : 1u);
    if (c->aside && !c->piece && (first || piece_first()) && share > BLOCK_BESIDE_SOUND)
        share = BLOCK_BESIDE_SOUND;
    /* no more than its player takes now, and one segment (with which lwIP
       asks a shut window whether it is open): a player that stands paused, or
       was left open, holds no memory of lwIP's (delivery 75) */
    uint32_t takes = (uint32_t)c->pcb->snd_wnd + TCP_MSS;
    if (share > takes) {
        share = takes;
        if (c->sound)
            c->sound->by_window++;
    }
    while (c->part_left > 0) {
        uint64_t flying = (uint64_t)c->head_len + c->part_sent - c->acked;
        size_t room = tcp_sndbuf(c->pcb);
        if (flying >= share)
            break;
        if (room == 0 || tcp_sndqueuelen(c->pcb) >= TCP_SND_QUEUELEN - 4) {
            if (c->sound)
                c->sound->by_buffer++;
            break;
        }
        size_t want = share - (size_t)flying;
        if (want < TCP_MSS && flying > 0 && c->part_left > want)
            break;                       /* whole segments: the rest when more is acknowledged */
        if (want > room)
            want = room;
        if (want > c->part_left)
            want = (size_t)c->part_left;
        /* the heap asked BEFORE the card is read (delivery 75): a write lwIP
           had no memory for was tried again each time round, the card read
           each time for nothing - "nomem 3516" in two minutes (the Presto,
           2026-12-19 14:50). Less is sent, or it waits. */
        size_t used = lwip_stats.mem.used + HEAP_LEFT, space = used < MEM_SIZE ? MEM_SIZE - used : 0;
        space -= space / 12u;            /* each segment's headers */
        if (want > space) {
            if (c->sound)
                c->sound->by_heap++;
            if (space < TCP_MSS)
                break;
            want = space / TCP_MSS * TCP_MSS;
        }
        const uint8_t *data;
        uint64_t read_at = time_us_64();
        int got = card_part_read(c->part, c->part_at, want, &data);
        uint32_t read_us = (uint32_t)(time_us_64() - read_at);
        if (c->sound && read_us / 1000u > c->sound->read_ms)
            c->sound->read_ms = read_us / 1000u;
        if (c->sound && read_us >= 500u) {   /* the card was read: what is there comes in a few us */
            c->sound->asked_reads++;
            c->sound->asked_us += read_us;
        }
        if (got <= 0) {
            printf("link: a %s ended early - the card could not be read\n", c->aside ? "block" : "sound");
            return end_conn(c, true);
        }
        if (tcp_write(c->pcb, data, (u16_t)got, TCP_WRITE_FLAG_COPY) != ERR_OK) {
            if (c->sound)
                c->sound->by_write++;
            break;                       /* lwIP short of memory: read again later */
        }
        c->part_at += (uint64_t)got;
        c->part_sent += (uint64_t)got;
        c->part_left -= (uint64_t)got;
        if (c->sound) {
            c->sound->sendings++;
            c->sound->flying_sum += (uint64_t)c->head_len + c->part_sent - c->acked;
        }
    }
    return ERR_OK;
}

/* Reads ahead for the sound whose player takes all that comes (SOUND_AHEAD): one
   piece each time round, while its last bytes are on the way. ONE SOUND ONLY -
   two would take each other's pieces: the one that began to take last, which is
   the connection a player asks its index on, or seeks to, and not the one it
   left open before. Not a block beside the stream: a sound goes first. */
static void sound_ahead(void) {
    lconn_t *of = NULL;
    for (int i = 0; i < CONNS_MAX; i++) {
        lconn_t *c = &conns[i];
        if (!c->pcb || !c->part || c->aside || c->part_left == 0 || !sound_wanted(c))
            continue;
        if (!of || (int32_t)(c->wanted_ms - of->wanted_ms) > 0)
            of = c;
    }
    if (!of)
        return;
    (void)card_part_ahead(of->part, of->part_at, SOUND_AHEAD);
}

/* A sound's last line, and its record free. How fast: its bytes over the
   time its player waited for them - not the time it played, or stood
   paused, with enough. */
static __attribute__((noinline)) void sound_over(sound_t *s) {
    if (!s->path)
        return;
    double secs = (double)s->wanting_ms / 1000.0;
    printf("link: the sound of %s over - %llu KB taken in %.1f s of sending (%.2f MB/s), asked for %lu time%s, the "
           "longest wait %lu ms, the card's longest read %lu ms%s\n", s->path, (unsigned long long)(s->have / 1024u),
           secs, secs > 0 ? (double)s->have / secs / 1e6 : 0.0, (unsigned long)s->asks, s->asks == 1 ? "" : "s",
           (unsigned long)s->gap_ms, (unsigned long)s->read_ms,
           s->filled || !s->told ? "" : " - its player took all that came to the end");
    /* what it was held by (delivery 94; the pieces ahead are core 1's since 96,
       counted for all sounds together since this one began) */
    uint32_t ahead_reads;
    uint64_t ahead_us;
    card_part_ahead_stats(&ahead_reads, &ahead_us);
    printf("link: its card: %lu pieces read ahead by core 1 in %.1f s, %lu by core 0 at the asking in %.1f s; on the "
           "way at a time %.1f segments (of %u) over %lu sendings; short of that by the player's window %lu times, "
           "lwIP's heap %lu, its buffer %lu, a write refused %lu\n",
           (unsigned long)(ahead_reads - s->ahead_reads), (double)(ahead_us - s->ahead_us) / 1e6,
           (unsigned long)s->asked_reads, (double)s->asked_us / 1e6,
           s->sendings ? (double)s->flying_sum / (double)s->sendings / (double)TCP_MSS : 0.0,
           (unsigned)(SLICE_IN_FLIGHT / TCP_MSS), (unsigned long)s->sendings, (unsigned long)s->by_window,
           (unsigned long)s->by_heap, (unsigned long)s->by_buffer, (unsigned long)s->by_write);
    free(s->path);
    memset(s, 0, sizeof *s);
}

/* The record of the sound of total bytes at from in the book at path, for
   reader id: the one it has, or a new one - in place of one nobody asks
   for any more. NULL when there is no memory (it is sent all the same). */
static __attribute__((noinline)) sound_t *sound_for(const char *path, const char *id, uint64_t from, uint64_t total,
                                                    const ip_addr_t *who) {
    sound_t *at = NULL;
    for (int i = 0; i < SLICES_MAX; i++) {
        sound_t *s = &sounds[i];
        if (s->path && s->from == from && s->total == total && strcmp(s->id, id) == 0 && strcmp(s->path, path) == 0)
            return s;
        /* a free one, else the one left longest ago */
        if (s->conns == 0 && (!at || (at->path && (!s->path || now_ms() - s->left_ms > now_ms() - at->left_ms))))
            at = s;
    }
    if (!at)
        return NULL;
    sound_over(at);
    size_t n = strlen(path) + 1;
    at->path = malloc(n);
    if (!at->path)
        return NULL;
    memcpy(at->path, path, n);
    snprintf(at->id, sizeof at->id, "%s", id);
    at->from = from;
    at->total = total;
    at->begun_ms = now_ms();
    card_part_ahead_stats(&at->ahead_reads, &at->ahead_us);
    printf("link: the sound of %s asked by %s, %llu bytes\n", path, ipaddr_ntoa(who), (unsigned long long)total);
    return at;
}

/* Each time round (link_poll): how long the players waited, the books held
   back for them; a line when a player first has enough, after 5, 15, 30
   and 60 s while it has not, and when nobody asks for a sound any more. */
static __attribute__((noinline)) void sounds_look(void) {
    /* When a player still waiting is said, in s since it first asked. */
    static const uint8_t tell_at[] = {5, 15, 30, 60};
    uint32_t now = now_ms(), passed = now - sounds_ms;
    if (passed == 0)
        return;
    sounds_ms = now;
    for (int i = 0; i < CONNS_MAX; i++) {
        lconn_t *c = &conns[i];
        bool wants = c->pcb && c->part && sound_wanted(c);
        if (wants && !c->wanted)
            c->wanted_ms = now;
        c->wanted = wants;
    }
    bool first = sound_first();
    for (int i = 0; i < CONNS_MAX; i++)
        if (conns[i].pcb && conns[i].whole && (first || block_first()))
            conns[i].held_back_ms += passed;
    for (int i = 0; i < SLICES_MAX; i++) {
        sound_t *s = &sounds[i];
        if (!s->path)
            continue;
        if (s->conns == 0) {
            if (now - s->left_ms >= SOUND_OVER_MS)
                sound_over(s);
            continue;
        }
        bool wanted = false, enough = false;
        for (int j = 0; j < CONNS_MAX; j++) {
            const lconn_t *c = &conns[j];
            if (!c->pcb || c->sound != s || !c->part)
                continue;
            if (c->wanted) {
                wanted = true;
                if (sound_waits(c) > s->gap_ms)
                    s->gap_ms = sound_waits(c);
            } else if (c->acked > c->head_len) {
                enough = true;           /* shut after some of the sound came */
            }
        }
        if (wanted)
            s->wanting_ms += passed;
        uint32_t since = now - s->begun_ms;
        unsigned long long kb = s->have / 1024u;
        double rate = since ? (double)s->have / (double)since / 1000.0 : 0;
        if (!s->filled && enough) {
            s->filled = true;
            printf("link: the sound's player has enough for now - %llu KB in %.1f s (%.2f MB/s), the first after "
                   "%lu ms\n", kb, (double)since / 1000.0, rate, (unsigned long)s->first_ms);
        } else if (!s->filled && s->told < sizeof tell_at && since >= tell_at[s->told] * 1000u) {
            s->told++;
            printf("link: the sound's player still takes all that comes after %lu s - %llu KB (%.2f MB/s), asked for "
                   "%lu time%s\n",
                   (unsigned long)(since / 1000u), kb, rate, (unsigned long)s->asks, s->asks == 1 ? "" : "s");
        }
    }
}

/* GET /slice?path=P&offset=N&length=L[&type=T]: bytes N .. N+L-1 of the
   book - an audio file lying in it - as a file of its own, which a player
   asks for by Range, relative to it. Beside the one stream: a book can be
   sent, and the reader's blocks, while it plays. */
static __attribute__((noinline)) err_t do_slice(lconn_t *c, const char *query, bool head) {
    char num[24], type[64];
    err_t e;
    if (!library_here(c, query, &e))
        return e;
    query_value(query, "path", asked_path, sizeof asked_path);
    if (!path_from_root(asked_path, sizeof asked_path))
        return answer_error(c, 404, "Not Found", "no such book");
    if (!catalog_ready())
        return answer_not_now(c);
    int there = catalog_find(asked_path, &asked_book);
    if (there < 0)
        return answer_not_now(c);
    if (!there)
        return answer_error(c, 404, "Not Found", "no such book");
    if (card_filling())
        return answer_error(c, 503, "Service Unavailable", "the card is being filled for a test - try again after");
    query_value(query, "offset", num, sizeof num);
    int64_t from = whole_number(num), size = (int64_t)asked_book.size;
    query_value(query, "length", num, sizeof num);
    int64_t total = whole_number(num);
    /* (a caller's two numbers are never added before they are checked) */
    if (from < 0 || total <= 0 || from > size || total > size - from)
        return answer_error(c, 416, "Range Not Satisfiable", "no such part of the book");
    query_value(query, "type", type, sizeof type);
    for (const char *p = type; *p; p++)
        if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') ||
              strchr("/+-._;= ", *p))) {
            type[0] = '\0';
            break;
        }
    int64_t first = 0, last = total - 1;
    bool ranged = byte_range(c->req, total, &first, &last);
    if (!ranged) {                       /* what it made of one that cannot be given is not used */
        first = 0;
        last = total - 1;
    }
    char id[ID_LEN];
    header_value(c->req, "X-Link-Id", id, sizeof id);
    if (!id[0])
        query_value(query, "id", id, sizeof id);
    lower(id);
    /* room for one more: the same reader's sound that has moved least goes
       first (a player that seeks leaves the old one), another's is never
       taken from it */
    if (!head && slices_going() >= SLICES_MAX) {
        lconn_t *old = NULL;
        for (int i = 0; i < CONNS_MAX; i++) {
            lconn_t *o = &conns[i];
            if (o != c && o->pcb && o->part && !o->aside && strcmp(o->part_id, id) == 0 &&
                (!old || now_ms() - o->moved_ms > now_ms() - old->moved_ms))
                old = o;
        }
        if (!old)
            return answer_error(c, 503, "Service Unavailable", "others are listening already - try again");
        end_conn(old, true);
    }
    card_part_t *part = head ? NULL : card_part_open(asked_book.path);
    if (!head && !part)
        return answer_error(c, 503, "Service Unavailable", "the book could not be opened - try again");
    text_t x = {0};
    text_printf(&x, "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %lld\r\n",
                ranged ? "206 Partial Content" : "200 OK", type[0] ? type : slice_type(asked_book.path),
                (long long)(last - first + 1));
    if (ranged)
        text_printf(&x, "Content-Range: bytes %lld-%lld/%lld\r\n", (long long)first, (long long)last,
                    (long long)total);
    text_printf(&x, "Accept-Ranges: bytes\r\nConnection: close\r\n\r\n");
    if (x.failed) {
        free(x.t);
        card_part_close(part);
        return close_conn(c);
    }
    c->answered = true;
    c->out = x.t;
    c->out_len = x.len;
    c->head_len = x.len;
    c->out_pos = 0;
    c->acked = 0;
    if (part) {
        c->part = part;
        c->part_at = (uint64_t)(from + first);
        c->part_left = (uint64_t)(last - first + 1);
        c->part_sent = 0;
        c->first_bytes = first == 0 || total - first <= (int64_t)SOUND_INDEX_BYTES ? SOUND_INDEX_BYTES
                                                                                   : SOUND_FIRST_BYTES;
        snprintf(c->part_id, sizeof c->part_id, "%s", id);
        /* one line for a sound begun; its seeks, which are many, counted */
        c->sound = sound_for(asked_book.path, id, (uint64_t)from, (uint64_t)total, &c->pcb->remote_ip);
        if (c->sound) {
            c->sound->conns++;
            if (++c->sound->asks <= SOUND_ASKS_SAID)
                printf("link: the sound asked from %.1f of %.1f MB\n", (double)first / 1e6, (double)total / 1e6);
        }
    }
    return pump(c);
}

/* ---- a reader that pairs itself (6a, delivery 60) ------------------------- */

/* The code shown is there and not too old. */
static bool offer_good(void) {
    return offer.code[0] && now_ms() - offer.made_ms <= CODE_MINUTES * 60000u;
}

/* Seconds left of the wait after wrong codes, 0 when none. */
static unsigned offer_wait(void) {
    uint32_t gone = now_ms() - offer.burnt_ms;
    if (offer.wait_ms == 0)
        return 0;
    if (gone < offer.wait_ms)
        return (offer.wait_ms - gone) / 1000u + 1u;
    if (gone - offer.wait_ms > OFFER_WAIT_MAX * 1000u) {   /* long over: the next begins at 30 s again */
        offer.burnt = 0;
        offer.wait_ms = 0;
    }
    return 0;
}

/* The caller's id of a pairing call: id= (webOS, beside its name in
   client=), else client= when that is an id (Vega); "" when neither. */
static void pair_caller(const char *query, char id[ID_LEN + 8]) {
    query_value(query, "id", id, ID_LEN + 8);
    if (!is_id(id))
        query_value(query, "client", id, ID_LEN + 8);
    if (!is_id(id))
        id[0] = '\0';
    lower(id);
}

/* The caller's name of a pairing call: X-Link-Client's, else client= when
   that is no id, else "a reader". One line. */
static void pair_name(const lconn_t *c, const char *query, char name[NAME_LEN]) {
    header_value(c->req, "X-Link-Client", name, NAME_LEN);
    unescape(name, true);                /* URL-encoded (Link-protocol.md 5): the SHIELD's blanks came as + (delivery 92) */
    if (!name[0]) {
        query_value(query, "client", name, NAME_LEN);
        if (is_id(name))
            name[0] = '\0';
    }
    tidy(name);
    if (!name[0])
        snprintf(name, NAME_LEN, "a reader");
}

/* POST /pair: a code is shown on the panel's screen - the one shown
   already while it is good (never a fresh one for the asking: five more
   guesses), none for a while after wrong ones. No card is needed since
   delivery 117: the pairing is the panel's. */
static __attribute__((noinline)) err_t do_pair(lconn_t *c, const char *query) {
    char id[ID_LEN + 8];
    pair_caller(query, id);
    if (!id[0])
        return answer_error(c, 403, "Forbidden", "the reader gave no id - it cannot be paired");
    unsigned wait = offer_wait();
    if (wait) {
        char why[64];
        snprintf(why, sizeof why, "too many wrong codes: ask again in %u s", wait);
        return answer_error(c, 429, "Too Many Requests", why);
    }
    if (!offer_good()) {
        uint32_t r;
        do                               /* no digit likelier than another */
            r = get_rand_32();
        while (r >= 4294000000u);
        snprintf(offer.code, sizeof offer.code, "%06lu", (unsigned long)(r % 1000000u));
        snprintf(offer.id, sizeof offer.id, "%.36s", id);
        pair_name(c, query, offer.name);
        offer.made_ms = now_ms();
        offer.wrong = 0;
        /* (never the code itself: it is on the screen) */
        printf("link: %s at %s asks to pair - its code is on the panel's screen, %d minutes\n", offer.name,
               ipaddr_ntoa(&c->pcb->remote_ip), CODE_MINUTES);
    } else {
        /* said too (delivery 92): an asking with nothing in /log was taken for one that never came */
        char who[NAME_LEN];
        pair_name(c, query, who);
        printf("link: %s at %s asks to pair again - the code on the panel's screen stays, %lu s more\n", who,
               ipaddr_ntoa(&c->pcb->remote_ip),
               (unsigned long)((CODE_MINUTES * 60000u - (now_ms() - offer.made_ms)) / 1000u));
    }
    text_t b = {0};
    text_printf(&b, "{\"ok\":true,\"message\":\"Type the code the screen of %s shows\"}",
                my_nick[0] ? my_nick : my_name);
    err_t e = answer(c, 200, "OK", "application/json; charset=utf-8", &b);
    free(b.t);
    return e;
}

/* POST /pair/confirm with the code typed on the reader: a token made and
   kept under the reader's id, answered this once. */
static __attribute__((noinline)) err_t do_pair_confirm(lconn_t *c, const char *query) {
    char id[ID_LEN + 8], code[16], name[NAME_LEN], token[33];
    query_value(query, "code", code, sizeof code);
    if (!offer_good()) {
        offer.code[0] = '\0';
        return answer_error(c, 403, "Forbidden", "no code is offered now: ask again");
    }
    if (!same_secret(code, offer.code)) {
        if (++offer.wrong < OFFER_TRIES)
            return answer_error(c, 403, "Forbidden", "wrong code");
        offer.code[0] = '\0';
        uint32_t s = offer.burnt < 7 ? OFFER_WAIT << offer.burnt : OFFER_WAIT_MAX;
        offer.burnt++;
        offer.burnt_ms = now_ms();
        offer.wait_ms = (s < OFFER_WAIT_MAX ? s : OFFER_WAIT_MAX) * 1000u;
        return answer_error(c, 403, "Forbidden", "wrong code five times: ask again");
    }
    pair_caller(query, id);              /* this call's id before /pair's, as bookmanagerd */
    if (!id[0])
        snprintf(id, sizeof id, "%s", offer.id);
    pair_name(c, query, name);
    if (strcmp(name, "a reader") == 0)
        snprintf(name, sizeof name, "%s", offer.name);
    random_hex(token, 16);
    keep_pairing(id, token, name);
    offer.code[0] = '\0';
    offer.burnt = 0;
    printf("link: paired with %s by the code on the screen\n", name);
    text_t b = {0};
    text_printf(&b, "{\"ok\":true,\"token\":\"%s\"}", token);
    err_t e = answer(c, 200, "OK", "application/json; charset=utf-8", &b);
    free(b.t);
    return e;
}

/* The request is in: the call answered. */
static err_t handle(lconn_t *c) {
    char method[8] = "", *target, *sp;
    sp = strchr(c->req, ' ');
    if (!sp || sp - c->req >= (int)sizeof method)
        return answer_error(c, 400, "Bad Request", "not a request");
    memcpy(method, c->req, (size_t)(sp - c->req));
    method[sp - c->req] = '\0';
    target = sp + 1;
    sp = strchr(target, ' ');
    if (!sp)
        return answer_error(c, 400, "Bad Request", "not a request");
    *sp = '\0';                          /* the target, as sent */
    static char tgt[REQ_MAX];            /* static: core 0's stack is 4 KB */
    snprintf(tgt, sizeof tgt, "%s", target);
    *sp = ' ';
    char *query = strchr(tgt, '?');
    char doc[128];
    size_t dl = query ? (size_t)(query - tgt) : strlen(tgt);
    if (dl >= sizeof doc)
        dl = sizeof doc - 1;
    memcpy(doc, tgt, dl);
    doc[dl] = '\0';
    const char *q = query ? query + 1 : "";

    if (strcmp(doc, "/info") == 0)
        return do_info(c, q);
    /* a reader that pairs itself (6a, delivery 60) */
    if (strcmp(doc, "/pair") == 0 || strcmp(doc, "/pair/confirm") == 0) {
        if (strcmp(method, "POST") != 0)
            return answer_error(c, 405, "Method Not Allowed", "pairing is asked by POST");
        return doc[5] ? do_pair_confirm(c, q) : do_pair(c, q);
    }
    if (strcmp(doc, "/pair/ticket") == 0)
        return answer_error(c, 404, "Not Found", "this panel takes no tickets - pair by the code");
    char in_address[2] = "", in_header[2];   /* a player's /slice is signed in its address (delivery 62) */
    header_value(c->req, "X-Link-Id", in_header, sizeof in_header);
    if (!in_header[0] && strcmp(doc, "/slice") == 0)
        query_value(q, "session", in_address, sizeof in_address);
    const char *why = in_address[0] ? check_slice(q) : check_call(c->req, method, tgt);
    if (why)
        return answer_error(c, 401, "Unauthorized", why);
    if (strcmp(doc, "/libraries") == 0)
        return do_libraries(c);
    if (strcmp(doc, "/books") == 0)
        return do_books(c, q);
    if (strcmp(doc, "/book") == 0)
        return do_book(c, q);
    if (strcmp(doc, "/slice") == 0)
        return do_slice(c, q, strcmp(method, "HEAD") == 0);
    if (strcmp(doc, "/playing") == 0)
        return strcmp(method, "POST") == 0 ? do_playing(c, q)
                                           : answer_error(c, 405, "Method Not Allowed", "it is said by POST");
    if (strcmp(doc, "/bye") == 0) {
        text_t b = {0};
        text_add(&b, "{\"ok\":true}", 11);
        err_t r = answer(c, 200, "OK", "application/json; charset=utf-8", &b);
        free(b.t);
        return r;
    }
    return answer_error(c, 404, "Not Found", "no such call");
}

/* After a whole book's last line: how long it gave way. */
static void say_held_back(const lconn_t *c) {
    if (c->held_back_ms >= 100u)
        printf("link: (held back %.1f s of that for a player's sound or a reader's pages)\n",
               (double)c->held_back_ms / 1000.0);
}

/* A book's sending is over, have bytes of it with the reader: kept for
   tell_ended. A block under 1 MB is not told. */
static void keep_ended(const lconn_t *c, uint64_t have, double secs) {
    if (!book_done || !c->book || c->body_total < 1024u * 1024u)
        return;
    free(ended.path);                    /* (one a poll at most: the stream waits for it) */
    size_t n = strlen(c->book_path) + 1;
    ended.path = malloc(n);
    if (ended.path)
        memcpy(ended.path, c->book_path, n);
    ended.have = have;
    ended.total = c->body_total;
    ended.secs = secs;
    ended.due = true;
}

/* link_poll, outside lwIP: the book that ended told to the screen and the
   log. due is put back last: what comes in meanwhile waits for it. */
static __attribute__((noinline)) void tell_ended(void) {
    book_done(ended.path ? ended.path : "", ended.have, ended.total, ended.secs, true);
    free(ended.path);
    ended.path = NULL;
    ended.due = false;
}

/* lwIP: bytes acknowledged - more given, or the answer is done. */
static err_t on_sent(void *arg, struct tcp_pcb *pcb, u16_t len) {
    (void)pcb;
    lconn_t *c = arg;
    if (c->sound && c->acked + len > c->head_len) {   /* of the sound, not of its header */
        uint64_t had = c->acked > c->head_len ? c->acked : c->head_len;
        if (c->sound->have == 0)
            c->sound->first_ms = now_ms() - c->sound->begun_ms;
        c->sound->have += c->acked + len - had;
    }
    c->acked += len;
    c->moved_ms = now_ms();
    if (c->book)                         /* the card's buffers the reader has */
        card_stream_acked(c->acked > c->head_len ? c->acked - c->head_len : 0);
    if (!c->out && c->list_next < 0 && (!c->book || c->body_queued >= c->body_total) &&
        (!c->part || c->part_left == 0)) {
        if (tcp_sndqueuelen(c->pcb) == 0) {   /* all acknowledged */
            if (c->sound && !c->sound->filled)
                c->sound->filled = c->sound->have >= c->sound->total;   /* all of it - not only its end,
                                                                           where an .m4b may keep its index */
            if (c->book || c->aside) {
                double secs = (double)absolute_time_diff_us(c->t0, get_absolute_time()) / 1e6;
                double rate = secs > 0 ? (double)c->body_total / secs / 1e6 : 0;
                /* printed as it is made (delivery 51: 400 bytes of line
                   stood on core 0's stack here, under book_done) */
                printf("link: %s - %llu bytes in %.2f s = %.2f MB/s\n", c->book_path,
                       (unsigned long long)c->body_total, secs, rate);
                say_held_back(c);
                keep_ended(c, c->body_total, secs);
            }
            return close_conn(c);
        }
        return ERR_OK;
    }
    return pump(c);
}

/* A book's sending ended before the reader had all of it (it stopped
   the download, or the connection broke): said on the serial port and,
   as its end, to the screen (delivery 24 - until then the screen kept
   "sending ..."). */
static void book_ended_early(lconn_t *c, const char *how) {
    if ((!c->book && !c->aside) || c->acked >= (uint64_t)c->head_len + c->body_total)
        return;
    uint64_t have = c->acked > c->head_len ? c->acked - c->head_len : 0;
    double secs = (double)absolute_time_diff_us(c->t0, get_absolute_time()) / 1e6;
    printf("link: %s %s after %llu of %llu bytes, %.0f s\n", c->book_path, how,
           (unsigned long long)have, (unsigned long long)c->body_total, secs);
    say_held_back(c);
    keep_ended(c, have, secs);
}

/* lwIP: bytes came in - the request gathered until its empty line. */
static err_t on_recv(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err) {
    lconn_t *c = arg;
    if (!p) {
        book_ended_early(c, "stopped by the reader");
        return close_conn(c);
    }
    if (err != ERR_OK) {
        pbuf_free(p);
        return ERR_OK;
    }
    c->moved_ms = now_ms();
    if (!c->answered) {
        size_t room = sizeof c->req - 1 - c->len;
        size_t take = p->tot_len < room ? p->tot_len : room;
        pbuf_copy_partial(p, c->req + c->len, (u16_t)take, 0);
        c->len += take;
        c->req[c->len] = '\0';
    }
    tcp_recved(pcb, p->tot_len);
    pbuf_free(p);
    if (!c->answered && strstr(c->req, "\r\n\r\n"))
        return handle(c);
    if (!c->answered && c->len == sizeof c->req - 1)
        return answer_error(c, 431, "Request Header Fields Too Large", "the request is too long");
    return ERR_OK;
}

/* lwIP: the connection is gone; its pcb is freed. */
static void on_err(void *arg, err_t err) {
    (void)err;
    lconn_t *c = arg;
    if (c) {
        book_ended_early(c, "broken off");
        c->pcb = NULL;
        free_conn(c);
    }
}

/* lwIP: a caller connects - taken into a free slot. */
static err_t on_accept(void *arg, struct tcp_pcb *pcb, err_t err) {
    (void)arg;
    if (err != ERR_OK || !pcb) {
        printf("link: a call got no connection - lwIP has none left (%d)\n", err);
        return ERR_VAL;
    }
    if (down) {                          /* /down: not one byte to a reader (delivery 60) */
        tcp_abort(pcb);
        return ERR_ABRT;
    }
    for (int i = 0; i < CONNS_MAX; i++) {
        if (!conns[i].pcb) {
            lconn_t *c = &conns[i];
            memset(c, 0, sizeof *c);
            c->pcb = pcb;
            c->moved_ms = now_ms();
            c->list_next = -1;           /* no /books list going */
            tcp_arg(pcb, c);
            tcp_recv(pcb, on_recv);
            tcp_sent(pcb, on_sent);
            tcp_err(pcb, on_err);
            knock_made(&pcb->remote_ip, pcb->remote_port);
            return ERR_OK;
        }
    }
    printf("link: %s turned away - all %d connections taken\n", ipaddr_ntoa(&pcb->remote_ip), CONNS_MAX);
    tcp_abort(pcb);                      /* all slots taken */
    return ERR_ABRT;
}

/* ---- announcements (3) --------------------------------------------------- */

/* Sends the announcement to 255.255.255.255 and the network's own
   broadcast address; with bye the goodbye (port 0, "bye":true), which
   makes a listener drop this panel at once. Nothing while down, but the
   goodbye. */
static void announce(bool bye) {
    char msg[288], changes[24];
    if (down && !bye)
        return;
    changes_text(changes, sizeof changes);
    int n = snprintf(msg, sizeof msg,
                     "{\"link\":3,\"app\":\"BookManager\",\"name\":\"%s\"%s%s%s,\"id\":\"%s\",\"port\":%d,\"changes\":\"%s\"%s}",
                     my_name, my_nick[0] ? ",\"nick\":\"" : "", my_nick, my_nick[0] ? "\"" : "", my_id,
                     bye ? 0 : LINK_HTTP_PORT, changes, bye ? ",\"bye\":true" : "");
    ip_addr_t to[2];
    ip_addr_set_ip4_u32(&to[0], 0xFFFFFFFFu);
    struct netif *nif = &cyw43_state.netif[CYW43_ITF_STA];
    uint32_t ip = ip4_addr_get_u32(netif_ip4_addr(nif)), mask = ip4_addr_get_u32(netif_ip4_netmask(nif));
    ip_addr_set_ip4_u32(&to[1], (ip & mask) | ~mask);
    for (int i = 0; i < 2; i++) {
        struct pbuf *p = pbuf_alloc(PBUF_TRANSPORT, (u16_t)n, PBUF_RAM);
        if (!p)
            return;
        memcpy(p->payload, msg, (size_t)n);
        udp_sendto(udp, p, &to[i], LINK_UDP_PORT);
        pbuf_free(p);
    }
}

/* lwIP: an announcement heard - a reader's is listed (or its goodbye
   takes it off). */
static void on_udp(void *arg, struct udp_pcb *pcb, struct pbuf *p, const ip_addr_t *addr, u16_t port) {
    (void)arg;
    (void)pcb;
    (void)port;
    if (down) {                          /* /down: the readers are not heard (delivery 60) */
        pbuf_free(p);
        return;
    }
    static char msg[512];                /* static: core 0's stack is 4 KB */
    size_t n = p->tot_len < sizeof msg - 1 ? p->tot_len : sizeof msg - 1;
    pbuf_copy_partial(p, msg, (u16_t)n, 0);
    msg[n] = '\0';
    pbuf_free(p);
    char app[32], id[ID_LEN + 8], name[NAME_LEN];
    if (!json_str(msg, "app", app, sizeof app) || strcmp(app, "EpubReader") != 0)
        return;
    if (!json_str(msg, "id", id, sizeof id) || !is_id(id))
        return;
    lower(id);
    if (!json_str(msg, "name", name, sizeof name))
        snprintf(name, sizeof name, "a reader");
    tidy(name);
    long rport = json_int(msg, "port", 0);
    bool bye = strstr(msg, "\"bye\":true") != NULL;
    int at = -1, oldest = 0;
    for (int i = 0; i < READERS_MAX; i++) {
        if (readers[i].id[0] && strcmp(readers[i].id, id) == 0)
            at = i;
        if (readers[i].heard_ms < readers[oldest].heard_ms)
            oldest = i;
    }
    if (bye || rport <= 0 || rport > 65535) {
        if (at >= 0 && ip_addr_cmp(&readers[at].addr, addr))
            memset(&readers[at], 0, sizeof readers[at]);
        return;
    }
    if (at >= 0 && !ip_addr_cmp(&readers[at].addr, addr) && now_ms() - readers[at].heard_ms < READER_GONE_MS)
        return;                          /* the same id elsewhere: not while the first is heard */
    if (at < 0) {
        for (int i = 0; i < READERS_MAX && at < 0; i++)
            if (!readers[i].id[0])
                at = i;
        if (at < 0)
            at = oldest;
    }
    reader_t *r = &readers[at];
    snprintf(r->id, sizeof r->id, "%.36s", id);
    snprintf(r->name, sizeof r->name, "%s", name);
    ip_addr_copy(r->addr, *addr);
    r->port = (uint16_t)rport;
    r->heard_ms = now_ms();
}

/* ---- pairing: the Presto asks a reader (6) -------------------------------- */

/* The step's end: its connection closed, done called. */
static void step_end(bool ok, const char *text) {
    if (step.pcb) {
        tcp_arg(step.pcb, NULL);
        tcp_recv(step.pcb, NULL);
        tcp_err(step.pcb, NULL);
        tcp_sent(step.pcb, NULL);
        tcp_poll(step.pcb, NULL, 0);
        if (tcp_close(step.pcb) != ERR_OK)
            tcp_abort(step.pcb);
        step.pcb = NULL;
    }
    step.busy = false;
    printf("link: %s\n", text);
    if (step.done)
        step.done(ok, text);
}

/* The reader's whole answer is in: what it says. */
static void step_answered(void) {
    char text[200], why[NAME_LEN], token[TOKEN_LEN];
    int status = 0;
    if (strncmp(step.answer, "HTTP/1.", 7) == 0)
        status = atoi(step.answer + 9);
    const char *body = strstr(step.answer, "\r\n\r\n");
    body = body ? body + 4 : "";
    bool ok_field = strstr(body, "\"ok\":false") == NULL;
    if (status != 200 || !ok_field) {
        if (!json_str(body, "error", why, sizeof why))
            snprintf(why, sizeof why, "it answered %d", status);
        tidy(why);
        snprintf(text, sizeof text, "%s: %s", step.asked.name, why);
        step_end(false, text);
        return;
    }
    if (!step.confirm) {
        step.asked_ms = now_ms();
        snprintf(text, sizeof text, "%s shows a code: type it with /code/NNNNNN", step.asked.name);
        step_end(true, text);
        return;
    }
    if (!json_str(body, "token", token, sizeof token) || strlen(token) < 16 || !is_token(token)) {
        snprintf(text, sizeof text, "no token in the answer of %s", step.asked.name);
        step_end(false, text);
        return;
    }
    keep_pairing(step.asked.id, token, step.asked.name);
    step.asked_ms = 0;
    snprintf(text, sizeof text, "paired with %s", step.asked.name);
    step_end(true, text);
}

/* lwIP: the reader's answer coming in (kept up to ANSWER_MAX); its close
   ends it. */
static err_t step_recv(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err) {
    (void)arg;
    (void)err;
    if (!p) {
        step_answered();
        return ERR_OK;
    }
    size_t room = sizeof step.answer - 1 - step.len;
    size_t take = p->tot_len < room ? p->tot_len : room;
    pbuf_copy_partial(p, step.answer + step.len, (u16_t)take, 0);
    step.len += take;
    step.answer[step.len] = '\0';
    tcp_recved(pcb, p->tot_len);
    pbuf_free(p);
    return ERR_OK;
}

/* lwIP: connected to the reader - the request goes. */
static err_t step_connected(void *arg, struct tcp_pcb *pcb, err_t err) {
    (void)arg;
    if (err != ERR_OK) {
        step_end(false, "the reader was not reached");
        return ERR_OK;
    }
    if (tcp_write(pcb, step.request, (u16_t)strlen(step.request), TCP_WRITE_FLAG_COPY) != ERR_OK) {
        step_end(false, "the request could not be sent");
        return ERR_OK;
    }
    tcp_output(pcb);
    return ERR_OK;
}

/* lwIP: the connection to the reader failed; its pcb is freed. */
static void step_err(void *arg, err_t err) {
    (void)arg;
    step.pcb = NULL;
    char text[80];
    snprintf(text, sizeof text, "the reader was not reached (lwIP %d)", err);
    step_end(false, text);
}

/* lwIP: every four steps of TCP's clock (0.4 s, /resend/N - lwipopts.h) -
   a step that takes too long is given up. */
static err_t step_poll(void *arg, struct tcp_pcb *pcb) {
    (void)arg;
    (void)pcb;
    if (now_ms() - step.started_ms > STEP_TIMEOUT_MS)
        step_end(false, "the reader did not answer in 30 s");
    return ERR_OK;
}

/* Starts a step: POST path to the reader asked. */
static bool step_start(const char *path, bool confirm, link_done_fn done) {
    char host[24];
    snprintf(host, sizeof host, "%s", ipaddr_ntoa(&step.asked.addr));
    snprintf(step.request, sizeof step.request,
             "POST %s HTTP/1.1\r\nHost: %s:%u\r\nX-Link-Client: %s\r\nContent-Length: 0\r\n"
             "Connection: close\r\n\r\n",
             path, host, step.asked.port, my_name);
    step.len = 0;
    step.answer[0] = '\0';
    step.confirm = confirm;
    step.done = done;
    step.started_ms = now_ms();
    step.pcb = tcp_new_ip_type(IPADDR_TYPE_V4);
    if (!step.pcb)
        return false;
    step.busy = true;
    tcp_arg(step.pcb, NULL);
    tcp_recv(step.pcb, step_recv);
    tcp_err(step.pcb, step_err);
    tcp_poll(step.pcb, step_poll, 4);
    if (tcp_connect(step.pcb, &step.asked.addr, step.asked.port, step_connected) != ERR_OK) {
        tcp_abort(step.pcb);
        step.pcb = NULL;
        step.busy = false;
        return false;
    }
    return true;
}

/* Asks reader n (link.h). */
bool link_pair_ask(int n, link_done_fn done) {
    if (!running || down || step.busy)
        return false;
    int k = 0;
    for (int i = 0; i < READERS_MAX; i++) {
        if (!readers[i].id[0] || now_ms() - readers[i].heard_ms > READER_GONE_MS)
            continue;
        if (++k == n) {
            step.asked = readers[i];
            char path[200];
            snprintf(path, sizeof path, "/pair?client=%s&id=%s", my_name, my_id);
            return step_start(path, false, done);
        }
    }
    return false;
}

/* The readers heard, for the panel's own screen (link.h). */
int link_readers_rows(link_row_t *rows, int cap) {
    int n = 0;
    for (int i = 0; i < READERS_MAX && n < cap; i++) {
        if (!running || !readers[i].id[0] || now_ms() - readers[i].heard_ms > READER_GONE_MS)
            continue;
        memset(&rows[n], 0, sizeof rows[n]);
        heard_words(&readers[i], rows[n].name, sizeof rows[n].name);
        rows[n].slot = i;
        rows[n].paired = token_of(readers[i].id) != NULL;
        n++;
    }
    return n;
}

/* The pairings (link.h). */
int link_pairs_rows(link_row_t *rows, int cap) {
    int n = 0;
    for (int i = 0; running && i < pair_count && n < cap; i++) {
        memset(&rows[n], 0, sizeof rows[n]);
        name_words(pairs[i].name[0] ? pairs[i].name : "a reader", rows[n].name, sizeof rows[n].name);
        rows[n].slot = i;
        rows[n].paired = true;
        snprintf(rows[n].id8, sizeof rows[n].id8, "%.8s", pairs[i].id);
        if (pairs[i].used_us) {
            char hhmm[24];
            clock_format(pairs[i].used_us, false, hhmm, sizeof hhmm);   /* "18:58:07"; "" while the time is not known */
            snprintf(rows[n].when, sizeof rows[n].when, "%.5s", hhmm[0] ? hhmm : "seen");
        }
        n++;
    }
    return n;
}

/* Asks a row's reader (link.h). */
bool link_pair_ask_at(int slot, const char *name, link_done_fn done) {
    char is[LINK_HOME_WHO];
    if (!running || down || step.busy || slot < 0 || slot >= READERS_MAX || !readers[slot].id[0] ||
        now_ms() - readers[slot].heard_ms > READER_GONE_MS)
        return false;
    heard_words(&readers[slot], is, sizeof is);
    if (strcmp(is, name) != 0)           /* another reader's slot by now */
        return false;
    step.asked = readers[slot];
    char path[200];
    snprintf(path, sizeof path, "/pair?client=%s&id=%s", my_name, my_id);
    return step_start(path, false, done);
}

/* Ends a row's pairing (link.h). */
bool link_pair_end(int slot, const char *name) {
    char is[LINK_HOME_WHO];
    if (!running || slot < 0 || slot >= pair_count)
        return false;
    name_words(pairs[slot].name[0] ? pairs[slot].name : "a reader", is, sizeof is);
    if (strcmp(is, name) != 0)           /* the list has changed since the row was drawn */
        return false;
    char gone[ID_LEN];
    memcpy(gone, pairs[slot].id, sizeof gone);
    memmove(&pairs[slot], &pairs[slot + 1], sizeof pairs[0] * (size_t)(pair_count - 1 - slot));
    pair_count--;
    memset(&pairs[pair_count], 0, sizeof pairs[0]);
    save_settings();
    for (int i = 0; i < SESSIONS_MAX; i++)   /* what it has open is over at its next call */
        if (sessions[i].used && strcmp(sessions[i].id, gone) == 0)
            memset(&sessions[i], 0, sizeof sessions[i]);
    printf("link: the pairing with %s ended at the panel - %d left\n", is, pair_count);
    return true;
}

/* "Refuse" on the panel (link.h). */
void link_pair_refuse(void) {
    if (!offer.code[0])
        return;
    printf("link: the code %s asked for was refused at the panel\n", offer.name);
    memset(offer.code, 0, sizeof offer.code);
}

/* Sends the code (link.h). */
bool link_pair_confirm(const char *code, link_done_fn done) {
    if (!running || down || step.busy || !step.asked_ms ||
        now_ms() - step.asked_ms > CODE_MINUTES * 60000u)
        return false;
    size_t n = strlen(code);
    if (n == 0 || n > 12)
        return false;
    for (size_t i = 0; i < n; i++)
        if (code[i] < '0' || code[i] > '9')
            return false;
    char path[220];
    snprintf(path, sizeof path, "/pair/confirm?client=%s&id=%s&code=%s", my_name, my_id, code);
    return step_start(path, true, done);
}

/* The panel's names (link.h). */
void link_names(char *out, size_t cap) {
    if (!running)
        snprintf(out, cap, "the link is not started: no name to show\n");
    else
        snprintf(out, cap, "name %s (readers pair by it)\nnick %s\nid   %s\n", my_name,
                 my_nick[0] ? my_nick : "(none: readers show the name) - /nick/TEXT gives one", my_id);
}

/* Gives the panel its nick (link.h). */
bool link_nick_set(const char *escaped) {
    char t[NICK_LEN * 4];                /* as it came: %XX for a byte */
    if (!running)
        return false;
    snprintf(t, sizeof t, "%s", escaped);
    unescape(t, false);
    nick_clean(t);
    snprintf(my_nick, sizeof my_nick, "%.*s", NICK_LEN - 1, t);
    save_settings();
    announce(false);                     /* the readers hear it at once */
    announced_ms = now_ms();
    printf("link: nick \"%s\" (the name stays %s)\n", my_nick, my_name);
    return true;
}

/* The library's id and name (link.h). */
void link_library_text(char *out, size_t cap) {
    if (cardlib_id()[0])
        snprintf(out, cap, "library %s\nname    %s\n%d book%s%s\n", cardlib_id(),
                 cardlib_name()[0] ? cardlib_name() : "(none) - /library/TEXT gives one", catalog_count(),
                 catalog_count() == 1 ? "" : "s", lib.ready ? "" : " - the list is being read");
    else
        snprintf(out, cap, "no library here - %s\n", cardlib_why() ? cardlib_why() : card_state());
}

/* Names it (link.h). */
bool link_library_name(const char *escaped) {
    char t[NICK_LEN * 4];
    snprintf(t, sizeof t, "%s", escaped);
    unescape(t, false);
    nick_clean(t);
    return cardlib_set_name(t);
}

/* The readers heard (link.h). */
void link_readers_text(char *out, size_t cap) {
    size_t len = 0;
    int k = 0;
    out[0] = '\0';
    for (int i = 0; i < READERS_MAX && len < cap; i++) {
        if (!readers[i].id[0] || now_ms() - readers[i].heard_ms > READER_GONE_MS)
            continue;
        k++;
        len += (size_t)snprintf(out + len, cap - len, "%d %s (%s)%s\n", k, readers[i].name,
                                ipaddr_ntoa(&readers[i].addr), token_of(readers[i].id) ? " - paired" : "");
    }
    if (k == 0)
        snprintf(out, cap, "no reader heard - open the reader's link panel (\"Get books from BookManager\")\n");
}

/* ---- start, poll ---------------------------------------------------------- */

/* The card is another, or gone: its library file read or made; the file from
   before delivery 117 erased. */
static void library_changed(void) {
    char first[8];
    /* 0: certainly not there - else there, or not known */
    if (card_mounted() && (card_text_get(OLD_SETTINGS, first, sizeof first) != 0 ||
                           card_text_get(OLD_SETTINGS ".new", first, sizeof first) != 0))
        printf(card_erase_text(OLD_SETTINGS)
                   ? "link: the card had a panel's id and pairings from before 117 - erased, not taken\n"
                   : "link: the card has a panel's id and pairings from before 117 - they could NOT be erased\n");
    cardlib_look();
    lib_watch();
}

/* Starts the link (link.h). */
bool link_start(const char *version, link_book_fn on_book) {
    if (!sha256_self_test()) {
        printf("link: SHA-256 failed its self-test - LINK 2 IS OFF, the link not started\n");
        return false;
    }

    snprintf(my_version, sizeof my_version, "%s", version);
    book_done = on_book;
    changes_start = get_rand_32();
    load_settings();
    library_changed();

    struct tcp_pcb *listener = tcp_new_ip_type(IPADDR_TYPE_ANY);
    if (!listener || tcp_bind(listener, IP_ANY_TYPE, LINK_HTTP_PORT) != ERR_OK) {
        printf("link: port %d could not be taken\n", LINK_HTTP_PORT);
        return false;
    }
    listener = tcp_listen_with_backlog(listener, CONNS_MAX);
    tcp_accept(listener, on_accept);
    knock_port(LINK_HTTP_PORT);

    udp = udp_new_ip_type(IPADDR_TYPE_V4);
    if (!udp || udp_bind(udp, IP_ANY_TYPE, LINK_UDP_PORT) != ERR_OK) {
        printf("link: UDP %d could not be taken\n", LINK_UDP_PORT);
        return false;
    }
    udp_recv(udp, on_udp, NULL);
    running = true;
    announce(false);
    announced_ms = now_ms();
    printf("link: BookManager \"%s\" (link 3), nick \"%s\", id %s, %d book%s, %d pairing%s; HTTP %d, UDP %d\n",
           my_name, my_nick, my_id, catalog_count(), catalog_count() == 1 ? "" : "s", pair_count,
           pair_count == 1 ? "" : "s", LINK_HTTP_PORT, LINK_UDP_PORT);
    return true;
}

/* Copies the signs out and clears the flags since the last call (link.h). */
void link_book_signs(link_signs_t *out) {
    *out = signs;
    signs.resent = false;
    signs.window_shut = false;
}

/* Looks at a book's connection: resending (nrtx counts the timer's
   resends of the oldest segment, TF_INFR is fast recovery, TF_RTO the
   timer's resend going), or the reader's window under a segment. */
static void watch_book(const lconn_t *c) {
    const struct tcp_pcb *p = c->pcb;
    bool resending = p->nrtx > 0 || (p->flags & (TF_INFR | TF_RTO)) != 0;
    bool shut = p->snd_wnd < TCP_MSS;
    if (resending) {
        signs.resent = true;
        if (!was_resending)
            signs.resends++;
    }
    if (shut) {
        signs.window_shut = true;
        if (!was_shut)
            signs.shuts++;
    }
    was_resending = resending;
    was_shut = shut;
}

/* The card was put in, taken out, swapped or formatted (link.h): THE PANEL STAYS
   WHO IT IS. What is being sent of the card before ends - nothing of the new one
   may follow on such a connection. */
void link_card_changed(void) {
    if (!running)
        return;
    not_now_said = NULL;                 /* the next time the books cannot be had is said again */
    for (int i = 0; i < CONNS_MAX; i++) {
        lconn_t *c = &conns[i];
        if (c->pcb && (c->book || c->part || c->list_it || c->held_query)) {
            if (c->book || c->aside)
                book_ended_early(c, "stopped - the card was changed");
            end_conn(c, true);
        }
    }
    feds_over("the card was changed");
    library_changed();
}

/* Goes down (link_set_down): the readers told goodbye (twice, as the
   link's programs do), every connection of theirs closed - a book being
   sent stopped, its stream freed -, a pairing step ended, a code on the
   screen taken away. From the main loop only. */
static void go_down(void) {
    announce(true);
    announce(true);
    feds_over("the link goes down");
    for (int i = 0; i < CONNS_MAX; i++)
        if (conns[i].pcb) {
            book_ended_early(&conns[i], "stopped (/down)");
            end_conn(&conns[i], true);
        }
    if (step.busy)
        step_end(false, "the panel went down (/down)");
    step.asked_ms = 0;
    offer.code[0] = '\0';
    memset(readers, 0, sizeof readers);
}

/* Down or up (link.h). */
void link_set_down(bool want) {
    if (want == down)
        return;
    down = want;
    printf("link: %s\n", down ? "DOWN - readers are ignored until /up or a restart"
                               : "up (/up) - announced to the readers again");
    if (down) {
        down_due = running;
    } else {
        down_due = false;
        if (running) {
            announce(false);
            announced_ms = now_ms();
        }
    }
}

/* Down now (link.h). */
bool link_is_down(void) {
    return down;
}

/* A pairing code is on the screen (link.h). */
bool link_code_shown(void) {
    return offer_good();
}

/* The panel's line for the screen (link.h). */
void link_panel_line(char *out, size_t cap) {
    if (offer_good()) {
        snprintf(out, cap, "Type %s on %.14s", offer.code, offer.name);
        return;
    }
    if (down) {
        snprintf(out, cap, "DOWN - readers ignored");
        return;
    }
    if (!running || !card_mounted() || cardlib_why()) {
        snprintf(out, cap, "%.29s", !card_mounted() ? card_state()
                                    : !running ? "the link is not started" : cardlib_why());
        return;
    }
    /* the nick when the screen's font has all of it, else the name */
    const char *who = my_nick[0] ? my_nick : my_name;
    for (const char *p = who; *p; p++)
        if ((unsigned char)*p >= 0x80)
            who = my_name;
    char books[16];
    int n = snprintf(books, sizeof books, "  %d book%s", catalog_count(), catalog_count() == 1 ? "" : "s");
    snprintf(out, cap, "%.*s%s", 29 - n, who, books);
}

/* Something is being sent (link.h). */
bool link_serving(void) {
    for (int i = 0; i < CONNS_MAX; i++)
        if (conns[i].pcb && (conns[i].book || conns[i].part || conns[i].held_query))
            return true;
    return false;
}

/* Adds who is sent the book called what, and how - before the reader's name, and
   after it -, to the home screen's entries: once for a reader and a book, what
   is said first of the two stays. whos keeps each entry's reader for that
   ("SHIELD" is not "SHIELD 2"). */
static void home_put(link_home_t *out, char whos[LINK_HOME_TO][LINK_HOME_WHO], const char *what, const char *id,
                     const ip_addr_t *addr, const char *before, const char *after) {
    char who[LINK_HOME_WHO];
    reader_words(id, addr, who, sizeof who);
    for (int i = 0; i < out->n; i++)
        if (strcmp(out->to[i].what, what) == 0 && strcmp(whos[i], who) == 0)
            return;
    if (out->n >= LINK_HOME_TO) {
        out->more++;
        return;
    }
    memcpy(whos[out->n], who, sizeof who);
    snprintf(out->to[out->n].what, sizeof out->to[out->n].what, "%s", what);
    snprintf(out->to[out->n].how, sizeof out->to[out->n].how, "%s%s%s", before, who, after);
    out->n++;
}

/* The same, of the book at path. */
static void home_add(link_home_t *out, char whos[LINK_HOME_TO][LINK_HOME_WHO], const char *path, const char *id,
                     const ip_addr_t *addr, const char *before, const char *after) {
    char what[LINK_HOME_WHAT];
    book_words(path, what, sizeof what);
    home_put(out, whos, what, id, addr, before, after);
}

/* For the home screen (link.h). */
void link_home(link_home_t *out) {
    memset(out, 0, sizeof *out);
    out->paired = pair_count;
    out->books = -1;
    if (down) {
        snprintf(out->state, sizeof out->state, "Readers are ignored (/down)");
    } else if (!running || !card_mounted() || cardlib_why()) {
        char state[sizeof out->state];
        snprintf(state, sizeof state, "%s", !card_mounted() ? card_state()
                                            : !running ? "the link is not started" : cardlib_why());
        plain_words(state, NULL, out->state, sizeof out->state);
    } else {
        out->books = catalog_count();
    }
    if (!running)
        return;
    /* the nick when the screen's font has all of it, else the name */
    const char *name = my_nick[0] ? my_nick : my_name;
    for (const char *p = name; *p; p++)
        if ((unsigned char)*p >= 0x80)
            name = my_name;
    snprintf(out->name, sizeof out->name, "%s", name);
    if (offer_good()) {
        snprintf(out->code, sizeof out->code, "%s", offer.code);
        plain_words(offer.name, NULL, out->code_for, sizeof out->code_for);
    }
    /* WHAT IS PLAYING ON WHICH READER, then who copies a book (delivery 112: the
       owner 2026-12-21 10:20, "Far more useful would be currently playing on
       which reader"). A reader that asks blocks of a book - reading it, or
       looking through the library for its covers: the link cannot tell which -
       is not named any more: it was "SHIELD is reading" for every book in turn.
       BUT ONE THAT TAKES A SOUND BY BLOCKS IS (delivery 119, fed_block). */
    char whos[LINK_HOME_TO][LINK_HOME_WHO];
    for (int i = 0; i < SLICES_MAX; i++) {
        const sound_t *s = &sounds[i];
        if (!s->path || s->conns == 0 || fed_says(s->id))   /* (its own word: below) */
            continue;
        const ip_addr_t *addr = NULL;
        for (int j = 0; j < CONNS_MAX; j++)
            if (conns[j].pcb && conns[j].sound == s)
                addr = &conns[j].pcb->remote_ip;
        home_add(out, whos, s->path, s->id, addr, "playing on ", "");
    }
    for (int i = 0; i < FED_MAX; i++)
        if (fed_plays(&feds[i]))
            home_put(out, whos, feds[i].what, feds[i].id, &feds[i].addr, "playing on ", "");
    for (int i = 0; i < CONNS_MAX; i++) {
        const lconn_t *c = &conns[i];
        if (!c->pcb || !c->book || !c->whole)
            continue;
        char how[32];
        uint64_t have = c->acked > c->head_len ? c->acked - c->head_len : 0;
        snprintf(how, sizeof how, ": %lu of %lu MB", (unsigned long)(have >> 20),
                 (unsigned long)(c->body_total >> 20));
        home_add(out, whos, c->book_path, c->part_id, &c->pcb->remote_ip, "copying to ", how);
    }
    for (int i = 0; i < FED_MAX; i++)    /* after who plays: it may stand so for hours */
        if (feds[i].used && feds[i].said == SAID_PAUSED)
            home_put(out, whos, feds[i].what, feds[i].id, &feds[i].addr, "paused on ", "");
    if (last_sent.what[0]) {
        char hhmm[24];
        clock_format(last_sent.us, false, hhmm, sizeof hhmm);   /* "16:19:20"; "" before the time is known */
        hhmm[5] = '\0';
        snprintf(out->last_what, sizeof out->last_what, "%s", last_sent.what);
        snprintf(out->last_how, sizeof out->last_how, "on %.25s%s%.5s", last_sent.who, hhmm[0] ? ", " : "", hhmm);
    }
}

/* Each time round the main loop (link.h). */
void link_poll(void) {
    if (!running)
        return;
    if (down_due) {                      /* /down, asked a moment ago (delivery 60) */
        down_due = false;
        go_down();
    }
    if (offer.code[0] && !offer_good()) {   /* nobody typed it */
        offer.code[0] = '\0';
        printf("link: the pairing code for %s ran out\n", offer.name);
    }
    if (!down && now_ms() - announced_ms >= ANNOUNCE_MS) {
        announce(false);
        announced_ms = now_ms();
    }
    if (ended.due)                       /* before a book held for the stream begins */
        tell_ended();
    for (int i = 0; i < CONNS_MAX; i++) {
        lconn_t *c = &conns[i];
        /* nothing in or acknowledged for STALL_MS: given up, the card's
           stream freed (delivery 35) */
        if (c->pcb && now_ms() - c->moved_ms >= (c->part && !c->aside ? SLICE_STALL_MS : STALL_MS)) {
            if (c->book || c->aside) {
                book_ended_early(c, "given up - nothing acknowledged for 30 s");
            } else {
                char what[80];
                req_path(c, what, sizeof what);
                printf("link: a connection from %s given up - nothing for 30 s (%s)\n",
                       ipaddr_ntoa(&c->pcb->remote_ip), what[0] ? what : "no request");
            }
            end_conn(c, true);
            continue;
        }
        /* a /book held for the card's stream (delivery 36): sent once the
           stream is free, refused after BOOK_HOLD_MS */
        if (c->pcb && c->held_query) {
            uint32_t held = now_ms() - c->held_ms;
            if (!card_stream_busy() && !ended.due) {
                char *q = c->held_query;
                c->held_query = NULL;
                printf("link: the card's stream free after %lu ms held - the book asked is sent\n",
                       (unsigned long)held);
                do_book(c, q);
                free(q);
            } else if (held >= BOOK_HOLD_MS) {
                free(c->held_query);
                c->held_query = NULL;
                printf("link: held %u s - the card's stream still busy\n", BOOK_HOLD_MS / 1000u);
                answer_error(c, 503, "Service Unavailable", "another book is being sent - try again");
            }
            continue;
        }
        if (c->pcb && c->book)
            watch_book(c);
        if (c->pcb && c->book && !c->out && c->body_queued < c->body_total)
            pump(c);
        /* an answer's text or a /books list with more to give and NOTHING
           in flight (delivery 51): lwIP short of memory at a tcp_write
           left it waiting for an acknowledgement that could not come (30
           s, then given up) - asked again here. With bytes in flight
           on_sent goes on, as before. */
        else if (c->pcb && c->answered && (c->out || c->list_next >= 0 || (c->part && c->part_left)) &&
                 tcp_sndqueuelen(c->pcb) == 0)
            pump(c);
        /* a book's progress, each second, for the screen (a block of a
           streamed book under 1 MB: not told) */
        if (c->pcb && c->book && book_done && c->body_total >= 1024u * 1024u &&
            now_ms() - c->told_ms >= 1000u) {
            c->told_ms = now_ms();
            uint64_t have = c->acked > c->head_len ? c->acked - c->head_len : 0;
            book_done(c->book_path, (unsigned long long)have, (unsigned long long)c->body_total,
                      (double)absolute_time_diff_us(c->t0, get_absolute_time()) / 1e6, false);
        }
    }
    sound_ahead();
    sounds_look();
    feds_look();
    if (cardlib_step())
        printf("link: the card's library looked at again\n");
    lib_watch();
}
