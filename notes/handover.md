# Handover - 2026-12-18 15:50, after delivery 62

For a session starting cold. Read README.md, CLAUDE.md (its rules; its
"Where things stand" and delivery log have every step's why), then
notes/spike.md - this file only says where things stand, what is
waiting, and (first) what the last deliveries left to be seen. Written
anew at delivery 58 (the owner 09:18: "Update session handover is
needed"): the session of 2026-12-17 23:45 - 2026-12-18 09:20 made
deliveries 51 - 58; the next one 59 - 62 (brought up to date here).

## Where things stand, in one screen

- THE CODE REVIEW IS DONE (notes/code-review.md) and its fixes are
  delivery 51. 51 has run on the Plus 2 W: it starts, sent a whole book,
  kept its id and pairings through an emptied settings file, dates its
  files. Two of its fixes have not been tried on any board (below).
- BOTH PANELS RUN 59 (the owner 10:54), and the two were measured side by
  side in a bedroom (spike.md 26): cards read alike, the WiFi there far
  slower than by the router until the Presto was moved a few metres and a
  fan out of the way (0.13 to 0.96 MB/s). 60 - 62 ARE UNSEEN ON A BOARD:
  /down and /up, the panel's line on the screen, a reader that pairs
  itself (spike.md 27); the signal live on the screen (28); /slice,
  a reader's player fed by the panel (29).
- WAITING AS 62 WAS MADE: one book
  to two readers (MONSTER from the Presto, the SHIELD from the ResTouch),
  alone and at once; then the 128 GB card filled in the ResTouch
  overnight. 60 goes onto the ResTouch only when its fill is done.
- EVERY PAIRING MADE BEFORE BUILD 56 IS UNDER THE OLD NAME "PicoPanel":
  each reader pairs again with a panel once it runs 56 or later (the
  owner 09:06: "breaking pairings isn't an issue at this stage").
- THE PRESTO'S FILL IS DONE AND VERIFIED (09:29, 10:19): 127.97 GB, every
  block right (spike.md 18's end). Its card is full: /format it or delete
  the FILL files before books go on.
- FOR EPUBUNUM'S SESSION: notes/handoff-epubunum.md 5 - 8. The owner
  means to work on the reader's library store next ("it should be
  possible to find out which server(s) had a book as there may be
  multiple copies").

## The session's deliveries

| Zip | What |
|---|---|
| 51 review-fixes | The review and its ten fixes. CMakeLists.txt changed (the stack 4 KB) - his map showed it took. |
| 52 notes | 51's first start on the Plus 2 W; a weak signal is a real placement. |
| 53 notes | For epubunum: a download that keeps nothing; /slice for readers that only stream. |
| 54 notes | 51's first book (0.86 MB/s at the desk). |
| 55 notes | The empty-file test's first try lost the pairings (the session's instructions); the test written whole; the rule. |
| 56 names-nick | link.c, link.h, main.c: the name from the id, the nick, 503 with no card. |
| 57 file-dates | card.c, card.h, main.c, ffconf.h: undated "picopanel-" files dated once the time is known. |
| 58 notes | This file. |
| 62 slice | link.c, link.h, card.c, card.h: spike.md 29. |
| 61 live-signal | main.c: spike.md 28. Sets B and C, the Presto's better place (26). |
| 60 down-pair | link.c, link.h, main.c: spike.md 27. The side-by-side results (26). |
| 59 read-failed | catalog.c, catalog.h, link.c, link.h, main.c: spike.md 24. The fill's end, exFAT's patents (25). |

52 - 55 and 58 change no code (version.h only). None but 51 has
CMakeLists.txt. 52 - 58 are applied and pushed (GitHub's head 82dae73,
09:22, is 58): 59 goes on top of it.

## To see on a board, in this order

On the Plus 2 W first (it has 51's history), with 62 built:

1. IT STARTS. /log's link line now reads `link: BookManager
   "PicoPanel-xxxx" (link 2), nick "", id ...`. A restart at once with
   "A STACK OVERFLOWED" in /log's first line would be the stack limit
   (51) - not expected: 2.7 KB of the 4 reckoned at the worst.
2. A FEW SECONDS AFTER THE "time:" LINE: "card: /picopanel-books.db had
   no date - dated now" (57) - once, and not at later starts. The card
   to the PC: the catalogue has a "Date modified" ("Date created" stays
   empty - FatFs cannot write it).
3. `curl.exe http://<panel>:8000/nick` - the name, no nick, the id;
   `/nick/Kitchen` (or `/nick/Bed%20room`) - then a reader's list of
   servers shows the nick.
4. PAIR A READER (/readers, /pair/N, /code/NNNNNN) - under the new
   name; a book opens.
5. WITH A READER OPEN, THE CARD OUT FOR A MINUTE AND BACK: its books
   stay, and /log has no "link: sending" lines but those he asks for
   (56: /books answers 503 "no card in the panel now", logged once).
   Until 56 the reader fetched every book again (his 08:57).
6. 51's TWO UNTRIED FIXES: during a book, `curl.exe
   http://<panel>:8000/64/card` - refused "the card is in use", THE
   BOOK GOES ON; and `curl.exe http://<panel>:8000/64/read` with a
   reader asking a book meanwhile - /log "held up to 5 s", then 503,
   the read ends as alone.
7. THE CARD OUT: `curl.exe http://<panel>:8000/nick/Test` - 409 "no card in
   the panel"; the card back, `/nick` - the nick as it was (59).
8. THE PANEL'S LINE on the screen, as the card goes out and in; `/down` with
   a reader open - its books unavailable, not gone -, then `/up` (60).
9. THE LG TV: Look on this network, the panel, the code from the PANEL'S
   screen (60). Covers, text, and the book PLAYED: a seek deep in it, a pause of some
   minutes (62). Then two readers playing at once, and one downloading
   beside them.
10. TWO PANELS ON AT ONCE, each paired, each streaming to one reader -
   what 56's names are for; never tried.

59's OWN FIX SHOWS ONLY ON THE PICO 2 W WITH 100 BOOKS OR MORE (the
others, and 7 books, list from memory): a reader open, the card pulled
several times, its books staying each time (spike.md 24).

Then the same start, a book and step 5 on the Presto (59
there since 10:54) and on the Pico 2 W (the least
memory: 14 KB of C heap - the one to watch; 51 - 60 took some 270 bytes of it).

ANY TEST THAT EMPTIES OR ERASES SOMETHING is written whole first, with
a copy taken and the way back (CLAUDE.md's rule; spike.md 21 has the
empty-file test in seven steps as the pattern).

## What the owner saw of 51 on the Plus 2 W (spike.md 21's end)

- 00:30 his map: `0x20081000 __StackBottom` - core 0's stack 4 KB. His
  three scripts needed no change.
- 00:32 a clean start: card, catalogue (7 books, nothing left out),
  WiFi (rssi -71), the link, NTP.
- 00:37 - 00:54 a book to its end AT HIS DESK: 797 MB in 972.8 s = 0.86
  MB/s, rssi -67, resent 201, nomem 0, no restart; the card as 49's.
  Its place's own number - 49's by the router were 1.21 - 1.22.
- 01:23 THE PAIRINGS LOST: the empty-file test as the session first
  gave it (no "the panel stays powered", no "copy the file first") -
  he had switched off for the card work. His words: "If instructions
  were clear I would have done it right".
- 08:44 the test as written whole: "completed and passed"; 08:46 "No
  .new file date set correctly"; 08:57 the catalogue "timestamped
  after adding a book".
- 08:57 "every ejection/insertion cycle causes the reader to re-fetch
  the books" - the panel's part was the empty /books (56). What the
  reader reads again (blocks, or whole books) is not known: ask for
  the /log of a cycle on a build before 56 if it matters, or look in
  epubunum (handoff 8).

## What the review left for the product (code-review.md 2), and what use added

- Port 8000 has no authentication - by the spike's own decision
  (/fill and /reset need no code; now /nick too).
- /info gives a session to anyone naming a paired id - the link's own
  design: epubunum's to change.
- THE ID AND PAIRINGS HAVE ONE COPY, ON THE CARD, in plain text - and
  last night showed the cost: a second copy in the board's flash would
  have kept them. Whether the id is the board's or the card's is the
  owner's to say.
- Link 1's token still taken; the readers' list takes any announcement;
  WPA2 only.
- Missed by the review, found in use, fixed in 56: the empty /books
  with no card; one name for every panel (code-review.md 7).

## How the owner works

- He builds on Windows only: the VS Code Pico extension, or the command
  line - his pico-build-presto.ps1, pico-build-plus2w.ps1 and
  pico-build-pico2w.ps1, kept outside the repository
  (notes/toolchain.md's end; each passes -DPICO_BOARD itself, the Plus
  2 W's -DPICOPANEL_ROTATE_180=ON as of 00:26). Commands written for
  him are PowerShell (curl.exe).
- Each delivery is a zip, PicoPanel-NN-topic.zip, of the files changed
  since the one before, paths from the repository's root. He applies
  it, builds, tests, and commits and pushes himself (50 was pushed,
  4210b25 "0.0.50" - check GitHub's head against the delivery log for
  what came after). The session never commits or pushes. Every
  delivery sets PICOPANEL_BUILD in version.h and adds its entry to
  CLAUDE.md's delivery log.
- A zip with CMakeLists.txt resets the extension's board choice: say
  SWITCH BOARD at the top of the delivery (his scripts are not
  affected).
- He tests from /log and /grab on port 8000 (no serial). His /log
  files come from PowerShell as UTF-16. He says "next" to go on, "y"
  for yes.
- SAY ONLY WHAT WAS CHECKED - he has caught guesses stated as fact.
  Every delivery says what was built and checked here and what only
  the boards can show. His words are quoted as he typed them.
- A WEAK SIGNAL IS A REAL PLACEMENT (CLAUDE.md MEASURING, his 00:42):
  never call such a timing invalid - its own result, with its place
  and rssi, and the harder test.
- A TEST THAT CAN DESTROY SOMETHING is written whole before he begins
  it (CLAUDE.md, his 01:24).
- Secrets: never logged or repeated (tokens, pairing codes, keys, the
  WiFi password) - picopanel-link.txt is never pasted; no WiFi names in
  notes or messages; no absolute paths, user or machine names in
  tracked files. NO EXFAT, EVER.

## The boards now

| Board | Runs | State |
|---|---|---|
| Plus 2 W on the ResTouch 3.5 | build 59 (the owner 10:54) | In the bedroom for the side-by-side test. THE CARDS WERE SWAPPED 11:58: it has the 30 GB Harry Potter card (8 books, PicoPanel-fc40, the SHIELD paired 12:59). To have the 128 GB card back for the fill. |
| Presto | build 59 (the owner 10:54) | Beside it. Has the 128 GB card (7 books, two FILL files of a stopped fill, PicoPanel-08ea, MONSTER paired 12:55). |
| Pico 2 W | - | To try after the Plus 2 W (it fits the ResTouch too). |
| NVIDIA SHIELD | epubunum's reader | Paired with PicoPanel-fc40 2026-12-18 12:59. |
| MONSTER (Windows, Win64) | epubunum's reader | Paired with PicoPanel-08ea 2026-12-18 12:55; its library 28 books before that one's 7. |
| An LG TV (webOS) | ReaderWebOS | Could not pair before 60 (spike.md 27). |
| Ember32 (Amazon Ember 32" TV, Fire OS 8) | epubunum's reader, Android 32-bit | Named by the owner 00:49 as a reader that will not hold an 800 MB book - handoff-epubunum.md 7. Not known to have been paired with a panel. |

## Waiting on the owner

0. "To see on a board" above, with build 62.
1. The books to two readers, the fill in the ResTouch (spike.md 26).
2. THE REST OF 49 ON THE RESTOUCH (spike.md 20): a /8/still partway
   through a book - its line ends "held gentle beside a book", nomem
   0; a refused call's why in /log (curl.exe
   http://<panel>:47821/books with no headers shows one). DRAW's two
   near-stalls and 5x resends (one run) - again if he wants them
   explained.
3. Asked, not answered: did the SHIELD list all 115 books (build
   45/46)?
4. Offered, not answered: a progress BAR for /format (and /fill) on
   the screen (CLAUDE.md NEXT 2e).
5. HIS TO CHOOSE (code-review.md 1.10): CARD_BOOK_PATH (319 bytes) and
   FF_LFN_BUF (255) - longer costs the Pico 2 W's SRAM; today a book
   past them is named in /log as left out.

## Settled (each with its record in spike.md)

- Speed: builds 17 - 32 cost nothing; the WiFi moves 10 - 25 % with the
  hour - compare builds back to back. A book from the card to the
  SHIELD: about 1.2 - 1.5 MB/s by the router, the card never the limit
  (10); 0.86 at the owner's desk at -67 (21).
- No-copy (lwIP's TX_SINGLE_PBUF 0): no gain - dropped, and never built
  for a delivery (the owner 2026-12-17 22:07) (10).
- The Cancel trouble was the reader's: a 60 s Cancel and hidden
  downloads - notes/handoff-epubunum.md is for epubunum's session (16).
- A crash or hang restarts the board by the watchdog; /log says why
  (16) - a stack overflow too since 51 (21).
- /format works (every write closed - 42); swaps keep the card's own id
  and pairings (42); a card Windows copied 72 GB onto was marked clean
  (45).
- The catalogue: SQLite 3.55.0, one per card (/picopanel-books.db),
  found set a bitmap, 1 KB pages on the Pico 2 W; checked on the PC to
  40000 books on the Pico 2 W's memory (19, 20). A path is UNIQUE in
  it: no book twice.
- The 128 GB card is the size it says, and the panel's FAT32 and 16.4
  hours of its writing are right to the last block (18).
- exFAT: US patents seen run to 2028-06-24, and the OIN's cover is for
  Linux packages - the rule stands (25).
- The first open of a new catalogue on a card Windows had filled took
  10.3 s once (likely FatFs's free-cluster search) - not again after.
- The ResTouch's card slot is wired for SPI as shipped; the card shares
  the LCD's bus (47, spike.md 20).
- DRAW on the ResTouch: 47 starved the card (0.33 MB/s - one read a
  picture); 48 reads between strips - DRAW now costs a book about 3 s
  in 690 (49's runs, spike.md 20). nomem came from /1/ sends beside a
  book, not DRAW - 49 holds them gentle.
- Core 0's stack: 4 KB with a limit since 51; 3.1 KB was reckoned at a
  book's end in build 50, 1.7 now, 2.7 the worst (a /nick/TEXT writing
  the settings) - gcc 13.2's -fstack-usage, added up by hand.
- An emptied picopanel-link.txt put into a RUNNING panel keeps the id
  and pairings (51; the owner 08:44). At a POWER-ON there is nothing
  in memory to keep: a new id, no pairings.

## Open, in no order (CLAUDE.md NEXT 3 - 4)

- /slice IS THERE SINCE 62 (spike.md 29), unseen on a board. STILL ASKED OF
  THE READERS: a download that keeps nothing, to time a whole book to a
  device that cannot hold it (the owner 00:49, the Ember32) - handoff-
  epubunum.md 7.
- WHICH SERVERS HAVE A BOOK (the owner 09:04, the reader's library
  store): /books gives path, name, folder, size, modified - no book id,
  no hash. A hash from the panel would cost some six minutes of card
  reading for an 800 MB book, once, kept in the catalogue - if the
  reader wants one (handoff-epubunum.md 8).
- Books moved from one server to another can be hidden from a reader
  (the owner 2026-12-17 23:31: "needs investigation") -
  handoff-epubunum.md 6.
- The SHIELD's /slice refused 401 "not paired" while its /book calls
  passed, then the book asked from 0 four times while it was being
  sent - handoff-epubunum.md 5; since 49 /log says why a call fails.
- The WiFi set by QR code at the first start, the time zone from the
  phone (spike.md 13 - numbered delivery 63).
- A panel's id travels with its card: two panels given copies of one
  card share an id - and, since 56, a name. Whether the id should be
  the board's or the card's - for the owner (with the second copy in
  flash, above).
- An eject (a command or on the touch screen) - the owner asked "How
  do I eject card from panel?"; today: take it out when no book is
  being sent (the catalogue is committed after each scan).
- The rotation as a default or a /rotate call (offered 2026-12-17
  22:19, not answered).
- The free-cluster hint noted once in the background, so a first
  create is never slow (19).
- Duplicate books folded; the link's list paged or "changed since"
  (epubunum first); the signal meter; parental controls; OTP at the end
  (11).
- AUDIOBOOKS ARE TO BE LISTED AND SERVED TOO (the owner 2026-12-18 11:53:
  "it should also see AudioBooks as we're going to allow serving those as
  well" - "for later"). Nothing written yet. Today the panel lists .epub
  files alone (catalog.c's is_epub, the one place that chooses), and /book
  serves only what is listed. ASK: which files (.m4b alone, or .mp3 and
  folders of .mp3 as one audiobook), and whether EPUB-wrapped ones are
  wanted as well (the two ways set out 2026-12-16 20:32). THE LINK FIRST:
  /books does not say what KIND a book is, and a reader that expects
  EPUBs must not be given others unasked - epubunum's Link-protocol.md.
  CLAUDE.md's rule "a path served only when it is an .epub" changes with
  it. To look at then: the catalogue needs the kind kept, and FAT32's
  4 GB a file.
- C++ is allowed where something wants it (CLAUDE.md LANGUAGES).

## The cloud workspace (does not carry over)

Everything here is rebuilt from CLAUDE.md's recipe (apt's ARM toolchain
- gcc-arm-none-eabi, libnewlib-arm-none-eabi and
libstdc++-arm-none-eabi-newlib, gcc 13.2; the Pico SDK 2.3.1 cloned
with its lwip, cyw43-driver and tinyusb submodules; PICO_SDK_PATH set;
a made-up WiFi: -DWIFI_SSID=test -DWIFI_PASSWORD=testtest). Build all
three firmwares before a delivery (pimoroni_presto,
pimoroni_pico_plus2_w_rp2350, pico2_w) with -Wall -Wextra on ours and
no warnings - never the no-copy build (the owner 2026-12-17 22:07) -
and the extension's layout once (a fake .pico-sdk) when CMakeLists.txt
changes: THIS SESSION'S WORKSPACE REFUSED the made-up home folder that
check needs, so 51 went without it (said in its entry). A cold build took
some 4 minutes a board on this session's two cores (SQLite most of
it); after that, under a minute.

STACK SIZES: `CFLAGS=-fstack-usage` in the environment at the first
cmake (not -DCMAKE_C_FLAGS - that drops the SDK's -mcpu), then the .su
files beside the objects.

THE PC CHECKS of this session were programs in the workspace, not in
the repository - written again from these lines if needed: the real
FatFs (lib/.../ff15/source/ff.c, ffunicode.c) with our ffconf.h on a
FAT32 image in memory, the functions under test CUT OUT OF card.c /
link.c / catalog.c BY A SCRIPT so the code itself is run
(card_write_text and card_read_text with a write cut at each point and
a full card; settings_has_id; is_token; is_cut_epub; nick_clean and
name_from_id with the announcement read as JSON; card_date_files with
a file held open); clock.c against the PC's C library over eight
zones; verify_fill with a small fill and three faults put in. The
catalogue's own checks (sqlport.c, catalog.c and SQLite on a card
image - spike.md 19, 20) are older and the same kind.
