# The code review - 2026-12-18, of build 50; fixed in delivery 51

The look at the whole that notes/handover.md asked for (the owner
2026-12-17 23:39). What was read: spike/speedtest_c/ (main.c, link.c,
card.c, catalog.c, sqlport.c, clock.c, sha256.c, restouch_screen.c,
presto_screen.c, their headers, lwipopts.h, ffconf.h, CMakeLists.txt)
and tools/verify_fill.c - not lib/, but where our code leans on it
(FatFs's settings and its long-name and file-object rules, the SD
library's get_fattime, the SDK's start-up). Of the two screen files the
hand-over between the cores was read; the Presto's PIO feed and the
panels' timing were not reviewed.

The owner's answer to the short list (00:07): "fix all". Each finding
below says what delivery 51 did. Line numbers are build 50's.

HOW EACH IS KNOWN: READ - followed in the code; REASONED - from the
code and a rule of the chip or the SDK, not seen happen; RUN - by a
program on the PC here. NOTHING WAS RUN ON A BOARD: every "when" below
is what the code says would happen.

## 1. Findings, the most serious first

### 1.1 A refused /N/card stops a link book's stream (READ)

main.c:1528 sets conn.source to SRC_CARD before the checks that refuse
the request (1530 - 1537); finish_conn (558) and on_err (1695) call
card_stream_stop() for any SRC_CARD connection, whoever started the
stream. WHEN: `curl.exe http://IP:8000/64/card` while a reader is being
sent a book (or while the catalogue is still being scanned - card_ready
is false then, the same path). The PC is told "the card is sending a
book"; when that answer is acknowledged the book's file is closed and
core 1 stops reading. The book's connection gets no more bytes and is
given up after 30 s. Worse: the stream is now "free", so the next
/book starts a new one while the first connection still pumps - both
take slots from the one ring, and the first sends the second book's
bytes as its own, its Content-Length kept.
FIXED (51): conn.stream_mine, set only when this connection's own
card_stream_start succeeded; only then is the stream stopped, its
buffers given back, or the slot watch held off.

### 1.2 /N/read and a link /book read one file from both cores (READ)

card_stream_busy (card.c:787) was `streaming || filling` - false during
a /N/read, whose file core 0 holds open. link.c:1029 (do_book) asks
only that, so a book asked meanwhile goes ahead: card_stream_start_at
(card.c:655) closes the read's file and opens the book in the same FIL;
read_step then calls card_read (card.c:628) on core 0, with no
card_lock, on the FIL core 1 is streaming from. WHEN: a /N/read (20 s
or more for 64 MB) with a paired reader asking a book or a block. The
reader gets a book with pieces missing (the bytes core 0 took), FatFs
is entered from two cores at once, and at the read's end card_close()
closes the file under the stream.
FIXED (51): card_stream_busy counts the open file too; main.c asks it
before card_open (it would otherwise refuse its own read);
card_stream_start_at refuses while core 0's read has the file. The
book is then held 5 s and refused 503, as beside another book.

### 1.3 Core 0's stack went well past its 2 KB (REASONED, from a build)

CLAUDE.md's rule was "core 0's stack is 2 KB: big arrays static" - but
several functions kept hundreds of bytes on it: book_done 800 (main.c:
1283), the link's on_recv 864 with handle, do_info and check_call
inlined (link.c:1194), main itself 624 (read_step and the status lines
inlined), the link's on_sent 456 (a 400-byte line, link.c:1163). The
deepest path found: main -> lwIP -> the link's on_sent -> book_done ->
printf -> the log's time stamp, about 3.1 KB (gcc 13.2's -fstack-usage
here, added up by hand; the owner's gcc is 15.2 - its numbers will
differ somewhat). WHEN: at every book's end. It worked because the
SDK's start-up sets the stack limit register to 0 (pico_crt0/crt0.S:
424 - 427: MSPLIM is not used for the main stack) and the 4 KB below
the stack happened to hold nothing; after that comes core 1's stack.
Nothing would have said so.
FIXED (51): PICO_STACK_SIZE 0x1000 (CMakeLists.txt) - each core's stack
is the whole of its 4 KB scratch bank, no SRAM taken from the heap;
main.c's stack_guard sets MSPLIM at core 0's stack bottom, so an
overflow is a crash that /log names; the big frames cut without new
statics (stream_waits and the link's book line print directly; the
status and answer functions are never inlined). The same sum is now
about 2.4 KB at its worst (a /fill's start), 1.7 KB at a book's end.
Core 1's stack is 4 KB too, with no limit set (its worst was reckoned
at 1.6 KB).

### 1.4 The crash handler could not report a stack overflow (REASONED)

crash_isr (main.c:944) ran with MSPLIM still set. After SQLite's stack
overflows (sqlport.c sets the limit at sql_stack's bottom) the stack
pointer is at or just above the limit, and crash_note begins with a
push (seen in the .elf): by the ARMv8-M rules a stack-limit fault
inside the HardFault handler locks the core up. WHEN: the one case
sqlport.c's comment promised "the crash handler says it: CFSR bit 20".
The watchdog would restart the board 8 s later saying only that the
main loop stopped. Not seen happen (spike.md 19: "NOT SEEN: the stack
switch under load").
FIXED (51): crash_isr's first two instructions take the limit off; the
restart's line adds "A STACK OVERFLOWED" when CFSR bit 20 is set.

### 1.5 An empty or damaged picopanel-link.txt wiped the id and pairings (READ; the fix RUN)

link_card_changed (link.c:1588) took the card's settings file if it was
there at all: load_settings (530) emptied the id and pairings in memory
first, so a file of no bytes gave a new id and no pairings - written
back at once. And card_write_text (card.c:804) emptied the file before
writing it. WHEN: a card pulled, or the power gone, in the moment
between those two (the file is written at a pairing and when a card
without one is put in); or the file emptied on a PC. Every reader must
then pair again.
FIXED (51): the card's file is taken only when it has a valid "id"
line, else it is written over from memory as on a card with none;
card_write_text writes "<path>.new", then deletes the old file and
renames; card_read_text takes a .new left alone. RUN here with the real
FatFs and our ffconf.h on a FAT32 image in memory: a write cut at each
point, and a card full to the last cluster (written the old way).

### 1.6 A pairing step's answer went to whatever connection was there (READ)

pair_done (main.c:1269) answered `if (conn.pcb)`. WHEN: the PC that
asked /pair/N or /code/NNNNNN gives up (Ctrl-C) and another request is
taken before the reader answers (up to 10 s): the pairing's text is
written into that request's answer - in the middle of a /64's bytes -
and it is closed.
FIXED (51): connections are numbered (conn.serial); the answer goes
only to the one that asked.

### 1.7 A send could wait for ever after lwIP ran short (READ)

Every pump stops at a failed tcp_write "until on_sent comes" (link.c:
771, 806, 994; main.c:755, 1115, 1161). With nothing of that connection
in flight no acknowledgement comes. On the link the answer sat 30 s and
was given up; on port 8000 the stall check (main.c:2013) asked for
bytes in flight, so the port was held until the PC closed. WHEN: lwIP's
heap or its 64 segments used up by another connection at that moment -
seldom since 49 holds the memory test gentle, but the log of 2026-12-17
had thousands of nomem.
FIXED (51): the main loop and link_poll pump again a connection that
has more to give and nothing in flight; port 8000's stall check covers
a body not all given. With bytes in flight nothing changed - the
timings are made as before.

### 1.8 A reader's token went into the settings file as it came (READ; the check RUN)

step_answered (link.c:1373) checked only the token's length, and
json_str turns \n into a line end: a token with a blank or a line end
broke its "pair" line or added lines - another id, other pairings.
WHEN: only a reader the owner chose to pair with could send one; a
faulty one as well as a hostile one.
FIXED (51): is_token - visible ASCII only, no blank; refused as "no
token in the answer"; the same on reading the file. (Not narrowed to
hex: link.h takes tokens "up to 128".)

### 1.9 The card's files had no date; every card of one size the same serial (READ)

FatFs asks the vendored library's get_fattime (lib/.../src/my_rtc.c:
113), which reads the SDK's always-on timer - never started by our
code, so it answered 0. WHEN: always. Every file the panel wrote
(the catalogue, picopanel-link.txt, FILL*) had the date 0, and f_mkfs
makes the volume's serial number from the size and the time (ff.c:
6022): every card of one size made by /format had the same serial -
which card_watch compares to tell a swapped card (card.c:409). (A swap
is still seen today: the new card fails the read until it is set up.)
FIXED (51): NTP's time starts the timer and sets it at each answer;
the C library's zone is set to clock.h's rule, so FAT's dates are local
time. Before NTP has answered the date is still 0.

### 1.10 Books left out of the catalogue with nothing said (READ; the name check RUN)

catalog.c:483 and 502 passed over a path past 511 bytes, a book's path
past 319 (CARD_BOOK_PATH - some 106 Chinese or Japanese characters for
folders and name together), a folder past 8 deep; and a name past 255
bytes of UTF-8 comes from FatFs as its 8.3 name ("ABCDEF~1.EPU",
ffconf.h:156 FF_LFN_BUF), which is no .epub. WHEN: such a library; the
reader's list is simply short.
FIXED (51) AS FAR AS SAYING SO: each is counted, the first 8 of a scan
named in /log with why, and the scan's last line says how many. The
limits themselves are not raised: FF_LFN_BUF 765 and a longer
CARD_BOOK_PATH cost SRAM (the name's buffer 510 bytes more; each
connection and book record by what the path grows) and the Pico 2 W
has 14 KB of heap - the owner's to choose.

## 2. For the product - not bugs today, by the spike's own decisions

- PORT 8000 has no authentication (handover: by design on a home LAN).
  /fill fills the card and refuses books for hours, /reset restarts,
  the pairing calls pair, /log and /grab show what the panel shows -
  for anyone on the network. A product build should not have the port
  at all, or only behind a pairing; /fill and /reset at least behind
  the screen's code, as /format.
- /info GIVES A SESSION TO ANYONE WHO NAMES A PAIRED ID (link.c:597,
  869) - the ids are in the readers' own announcements. Eight calls
  put out every session there is; a reader's next call is "session
  gone". The caller can do nothing with the sessions, but can keep a
  reader out. This is the link's own design (12a): a change belongs in
  epubunum's Link-protocol.md first - a limit of sessions for each id
  would at least keep one id from putting out the others'.
- THE TOKENS ARE ON THE CARD IN PLAIN TEXT, and the card goes into
  computers by design; a card's file also brings its id and pairings
  into the panel (51 takes only a file with a valid id - no more). The
  board's flash (16 MB, 4 on the Pico 2 W) would keep them off the
  card; with the open question "is the id the board's or the card's".
- LINK 1'S TOKEN is still taken (X-Link-Token, ?token=): whoever has a
  token needs no session or proof. The token itself crosses the WiFi
  once, in the reader's answer to /pair/confirm.
- THE READERS' LIST takes any announcement that says "EpubReader":
  eight made-up ones push the real ones out, and a made-up name can be
  paired with by mistake (it would then hold a token of its own
  making - a pairing, nothing more).
- THE WIFI is asked as WPA2 only (main.c:1801): a WPA3-only network is
  "Password refused". Spike.md 13's setup is where this goes.

## 3. Smaller things seen, not changed

- link.c:1333 step_end: when tcp_close fails it aborts the connection
  but its callers return ERR_OK to lwIP (ERR_ABRT is the rule). Only
  when lwIP cannot make the closing segment.
- link.c:605 new_session compares last_ms without the wrap (49.7 days
  up): the oldest session may be misjudged once. The differences
  elsewhere (now - then) are right across the wrap.
- link.c:1058: an offset past the book's end is taken as 0, not
  refused - left as it is; it may be bookmanagerd's rule.
- main.c:486 parse_request: a request that is not "GET /..." is
  answered as /64.
- link.c:931 do_books walks the whole catalogue once inside lwIP's
  callback to count the answer's length: fine at hundreds of books,
  a pause at tens of thousands.
- do_info's frame is 728 bytes (its texts and keys): within the 4 KB,
  the largest left.
- catalog.c: the biggest file of the card (/N/card's) can be the
  catalogue itself on a card with no books.
- -Wshadow: six names shadow a file's own (fb, sector, slot) - none
  wrong.

## 4. Looked at and found right

- THE RING (card.c): slots written by core 1 only, counts by one core
  each, a barrier before each count that hands a slot over; the stop
  (streaming cleared, then core1_reading waited for) against core 1's
  set-then-check is sound; a slot is not read into again before it is
  given back.
- lwIP's CALLBACKS: every abort inside one returns ERR_ABRT up to lwIP
  (but 3's step_end); a connection's slot is not touched after it is
  freed; the pairing step's poll is safe where it closes a connection
  still connecting.
- THE STATIC BUFFERS in functions (tgt, path, text, list_book, msg):
  none is used again before its first use ends - core 0 only, and no
  call that fills one is entered from inside another.
- NUMBERS: sizes and offsets are 64 bits throughout; each cast to
  u16_t for tcp_write is of a number already cut to tcp_sndbuf;
  strtoull's results are clamped before use; parse_request's number
  cannot overflow.
- WHAT A CALLER SENDS: a book is served only by a path found in the
  catalogue, whose rows the scan makes only from .epub files; headers,
  queries and JSON are copied with their bounds; the request line's
  path is logged without its query.
- SECRETS: no token, proof, nonce, pairing code or format code is
  printed or logged anywhere read; same_secret is constant-time;
  proofs are compared before a nonce is used up.
- THE CATALOGUE: a scan is one transaction, rolled back when dropped; a
  catalogue closed under a /books list (the card pulled, a format) is
  safe - the list's statement fails cleanly, because FatFs refuses a
  file object of a volume mounted again.
- SQLite's port: every FatFs call under card_lock, lock then bus
  everywhere (never the other way); the stack switch keeps and puts
  back the caller's limit.

## 5. What was run here, and with what

- BUILT: the three firmwares (pimoroni_presto,
  pimoroni_pico_plus2_w_rp2350, pico2_w), SDK 2.3.1, arm-none-eabi-gcc
  13.2 (the workspace's; the owner's is 15.2), -Wall -Wextra on ours,
  no warnings - build 50 as it was, and 51. NOT the extension's layout
  (CMakeLists.txt changed in 51, below its block): the workspace
  refused the made-up home folder that check needs.
- EXTRA PASSES on build 50's own files: -Wshadow (3's six names);
  gcc -fanalyzer - two reports, both read and wrong (text_add's
  buffer is made before it is written; sha256_add's pointer is set).
  Not run: -Wconversion, cppcheck.
- clock.c against the PC's C library: eight zones (the UK's, Europe's,
  two of America's, Sydney's, Auckland's, India's, a <+03> one), every
  20 minutes of 2024 - 2030 - no difference.
- sha256.c: its self-test (FIPS 180-4, RFC 4231, the link's two
  vectors) passes on the PC.
- tools/verify_fill.c with a small fill made here: passes whole; names
  a wrapped block, a zeroed block and a short last file.
- 51's text-file writes, settings check, token check and 8.3-name check
  with the real FatFs on a FAT32 image in memory (1.5, 1.8, 1.10).

## 6. What only the boards can show

Everything in 51 is unseen on a board. In the order it matters:
1. It starts and runs a book as 50 did - the stack limit is new: a
   start that restarts at once, with "A STACK OVERFLOWED" in /log,
   means core 0 needs more than 4 KB somewhere (not expected: 2.4 KB
   reckoned).
2. /64/card beside a book: refused, and the book goes on (1.1).
3. /64/read with a reader asking a book: the book waits 5 s, 503, and
   the read ends as alone (1.2).
4. A file made by the panel after NTP has a date (the catalogue's, on
   the PC); a card formatted has its own serial (`vol E:`) (1.9).
5. The always-on timer started from NTP (the RP2350's POWMAN timer, by
   the SDK's aon_timer_start) - new on these boards.
6. A card with picopanel-link.txt emptied on the PC keeps the panel's
   id and pairings and gets them written back (1.5).

## 7. Found after the review, in use (2026-12-18)

- MISSED BY THE REVIEW: /books answered 200 with an empty list while
  the card was out (link.c's do_books, no catalogue open), and /book
  404 "no such book" - true to the code, wrong for a reader: its books
  went and came back as new at every card change (the owner 08:57).
  Section 4's "what a caller sends" looked at what is served, not at
  what "nothing to serve" tells a reader. Fixed in delivery 56 (503).
- MISSED BY THE REVIEW: every panel announced the one name "PicoPanel",
  and the readers find their token by the name (epubunum's Link-
  protocol.md 6 - not read until 2026-12-18). Section 2 had the
  readers' list and the tokens, not this. Fixed in delivery 56 (a name
  from the id; a nick).
- 51 ON THE PLUS 2 W (the owner's results, spike.md 21): it starts; a
  book to its end at the desk; the empty settings file kept the id and
  pairings; the settings file dated, no .new left. A gap of 1.9's fix:
  what is written at a power-on before NTP answers was still undated
  - delivery 57 dates such files once the time is known.
- MISSED BY THE REVIEW AND BY 56: a FAILED READ of the catalogue was taken
  for the end of the list - 200 with no books, 404 for a book that is
  there (section 4 looked at a catalogue closed under a list, not at one
  that could not be read). Found by reading 56, RUN on the PC, fixed in
  delivery 59 (spike.md 24) - with a nick that was not UTF-8, and nicks
  and pairings taken while the card was out.
- THE EMPTY-FILE TEST'S FIRST TRY LOST THE PAIRINGS - the session's
  instructions, not the code (spike.md 21; CLAUDE.md's rule for a test
  that can destroy something).
