# Handover - 2026-12-19, delivery 69 (written at 66; brought up to date)

For a session starting cold. Read README.md, CLAUDE.md (its rules; its
"Where things stand" and delivery log have every step's why), then
notes/spike.md - this file only says where things stand, what is waiting,
and what the last deliveries left to be seen. Written again at delivery 65
(the owner 23:48: "Lets do a session handover"): the session of 2026-12-18
10:00 - 00:05 made deliveries 59 - 66.

## First thing: what is going on as this is written

1. THE RESTOUCH IS FILLING the 128 GB card (/fill, build 59) since about
   17:04:50: done about 09:55 on 2026-12-19. SEEN at 23:43: 50.5 of 128.0
   GB, 2.11 MB/s at every mark, nothing wrong (the Presto's: 2.17). Nothing
   installed on it, its card left in, until then; broken off, /fill goes on
   where it stopped.
   AT THE END: its /log ("complete"), then the card in the PC and
   verify_fill <drive> (some 22 minutes) - as the Presto's (spike.md 18).
2. THEN 64 OR LATER ONTO THE RESTOUCH, left in the same place (the bad one:
   0.14 - 0.16 MB/s at -65), and THE STEP TEST there: spike.md 31's script
   with the ResTouch's address. Some 2 minutes a run there, 50 in all. It
   is the test that says what 100 ms is worth where much is lost; the good
   place is done (the Presto: the silence halved, 5% of speed not shown).
3. THE WIFI SET FROM A PHONE IS MADE (68; spike.md 32): 68 starts, joins
   and serves books on the Presto (01:27); /SETUP ITSELF IS UNSEEN ON A
   BOARD: 32's eight steps on the Presto, with his iPad and Pixel 10a. NOT on
   the ResTouch before its fill is done (1). NEXT: 70, /factory-reset
   (spike.md 13), with his "Resetting" message, 5 seconds counted down, then a
   blank screen.
4. THE SHIELD'S READER FROZE on Play of a streamed book (01:29) and Android
   closed it: the reader's fault (handoff-epubunum.md 9; in Epubunum's zip
   809 with all of that file - the owner 01:43: "I'll get a session to fix
   epubunum in the AM"). 69 puts the sound before a copy and says in /log
   what each sound got: spike.md 33, "To see".
5. WHEN IT SUITS, "To see on a board", below: of 60 - 63 only the start, the
   signal line and the panel's line have been seen.

## Where things stand, in one screen

- GITHUB'S HEAD WAS 68 (e6ad65b, 2026-12-19 01:19, the owner's): the same as
  68 here, file for file. 69 goes on top; look again before starting.
- THE PRESTO RUNS 68 (its /log of 01:32), THE RESTOUCH 59.
- THE SIDE-BY-SIDE DAY (spike.md 26): the panels are alike - the card reads
  and writes within a few hundredths. THE WIFI'S PLACE IS ALL: 1.7 MB/s by
  the router; in one bedroom 0.08 to 1.3, by a few metres, the hour, a
  mirror, a fan, the two beside one another (which of them: not separated).
  rssi alone does not say the speed.
- LOST DATA SENT AGAIN SOONER (63; 30, 31): THE DEFAULT IS 100 ms, SET IN
  THE CODE (main.c's TCP_STEP_MS; lwIP's own is 500) and kept after the
  owner's test. /resend/N changes it until a restart, for tests. In the bedroom's best
  place the time with nothing getting through halved, the longest gap 1.5 s
  to 0.5; the rest of the time is the radio's speed (0.96 MB/s), which no
  setting mends.
- THE CODE REVIEW IS DONE (notes/code-review.md), its fixes delivery 51;
  two of them have not been tried on any board (below).
- EVERY PAIRING MADE BEFORE BUILD 56 IS UNDER THE OLD NAME "PicoPanel":
  each reader pairs again with a panel once it runs 56 or later (the
  owner 09:06: "breaking pairings isn't an issue at this stage").
- FOR EPUBUNUM'S SESSION: notes/handoff-epubunum.md, all of it in that
  repository since its zip 809 (notes/picopanel.md). The owner
  means to work on the reader's library store next ("it should be
  possible to find out which server(s) had a book as there may be
  multiple copies").

## The session's deliveries

| Zip | What |
|---|---|
| 59 read-failed | catalog.c, catalog.h, link.c, link.h, main.c: spike.md 24. The fill's end, exFAT's patents (25). |
| 60 down-pair | link.c, link.h, main.c: /down, /up, the panel's line, a reader that pairs itself (27). |
| 61 live-signal | main.c: 28. |
| 62 slice | link.c, link.h, card.c, card.h: a reader's player fed by the panel (29). |
| 63 resend | lwipopts.h, one setting: 30. |
| 64 resend-step | main.c, lwipopts.h: /resend/N, the "waits:" line (31). |
| 65 handover | Notes only: this file; 31's result and script; MEASURING's rule. |
| 66 setup-plan | Notes only: 13's plan - the WiFi from a phone, /factory-reset. |
| 67 licenses | licenses/: what the firmware holds from elsewhere. |
| 68 wifi-setup | The WiFi from a phone (32); the SD driver's GPL 3 half out. |
| 69 sound-first | link.c, link.h: a copy gives way to a player's sound; a sound's lines in /log (33). |

68 alone has CMakeLists.txt. The deliveries before: CLAUDE.md's log.

## To see on a board, in this order

With 64 or later, on either panel (the Presto has it now):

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
   servers shows the nick. (/nick SEEN on 59; a nick set: not yet.)
4. PAIR A READER (/readers, /pair/N, /code/NNNNNN) - under the new
   name; a book opens. SEEN on 59 on both panels, 2026-12-18 12:55 - 12:59.
5. WITH A READER OPEN, THE CARD OUT FOR A MINUTE AND BACK: its books
   stay, and /log has no "link: sending" lines but those he asks for
   (56: /books answers 503 "no card in the panel now", logged once).
   SEEN once on 59, 2026-12-18 11:58.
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
   screen (60). Covers, text, and the book PLAYED: a seek deep in it, a
   pause of some minutes (62). Then two readers playing at once, and one downloading
   beside them.
10. TWO PANELS ON AT ONCE, each paired, each streaming to one reader -
   what 56's names are for. SEEN on 59: two whole-book downloads at once
   (4c, spike.md 26); two players: not yet.

59's OWN FIX SHOWS ONLY ON THE PICO 2 W WITH 100 BOOKS OR MORE (the
others, and 7 books, list from memory): a reader open, the card pulled
several times, its books staying each time (spike.md 24).

Then a start, a book and step 5 on the Pico 2 W (the least memory: 11 KB of
C heap since 68, 4.5 of it taken while the hotspot is up - the one to watch).

ANY TEST THAT EMPTIES OR ERASES SOMETHING is written whole first, with
a copy taken and the way back (CLAUDE.md's rule; spike.md 21 has the
empty-file test in seven steps as the pattern).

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
  it, builds, tests, and commits and pushes himself (check GitHub's head
  against the delivery log). The session never commits or pushes. Every
  delivery sets PICOPANEL_BUILD in version.h and adds its entry to
  CLAUDE.md's delivery log.
- NO BOARD SWITCHES: each board has its own pico-build-<board>.ps1 (the
  owner 2026-12-19 00:36) - never say "Switch Board" in a delivery.
- He tests from /log and /grab on port 8000 (no serial). His /log
  files come from PowerShell as UTF-16. He says "next" to go on, "y"
  for yes.
- SAY ONLY WHAT WAS CHECKED - he has caught guesses stated as fact.
  Every delivery says what was built and checked here and what only
  the boards can show. His words are quoted as he typed them.
- A WEAK SIGNAL IS A REAL PLACEMENT (CLAUDE.md MEASURING, his 00:42):
  never call such a timing invalid - its own result, with its place
  and rssi, and the harder test.
- TWO SETTINGS ARE COMPARED ON A PANEL NOT TOUCHED (CLAUDE.md MEASURING,
  his 23:15): an endpoint changes the setting, the two in turn - never two
  firmwares, which need the panel moved.
- IN HIS POWERSHELL $p (the Presto) and $r (the ResTouch) HOLD THE WHOLE
  ADDRESS, "http://...:8000": "$p/log", not "http://$p/log" (the session got
  that wrong all evening). One command for one panel at a time; say where.
- ASK WHERE A PANEL STANDS before reading a number: the session took a test
  at his desk for the bedroom, and a cause from two panels in two places.
- A TEST THAT CAN DESTROY SOMETHING is written whole before he begins
  it (CLAUDE.md, his 01:24).
- Secrets: never logged or repeated (tokens, pairing codes, keys, the
  WiFi password) - picopanel-link.txt is never pasted; no WiFi names in
  notes or messages; no absolute paths, user or machine names in
  tracked files. NO EXFAT, EVER.

## The boards now

| Board | Runs | State |
|---|---|---|
| Plus 2 W on the ResTouch 3.5 | build 59 | In the bedroom's bad place, FILLING the 128 GB card (formatted about 17:00). That card was PicoPanel-08ea with MONSTER paired; a format keeps the id and pairings in memory - so it should be still: not seen. |
| Presto | build 64 | In the bedroom, its best place there (-58). Has the 30 GB Harry Potter card: 8 books, PicoPanel-fc40, the SHIELD paired with it. |
| Pico 2 W | - | To try (it fits the ResTouch too). |
| NVIDIA SHIELD | epubunum's reader, on cable | Paired with PicoPanel-fc40 12:59. |
| MONSTER (Windows, Win64) | epubunum's reader, on cable | Paired with PicoPanel-08ea 12:55 - the card now being filled. |
| An LG TV (webOS) | ReaderWebOS | Could not pair before 60 (spike.md 27); to be tried with 64. |
| Ember32 (Amazon Ember 32" TV, Fire OS 8) | epubunum's reader, Android 32-bit | Will not hold an 800 MB book - handoff-epubunum.md 7. THE OWNER'S REAL TEST (2026-12-18 16:05): "ResTouch + Ember32 in same room both using Wifi". Not known to have been paired with a panel. |

## Waiting on the owner

0. "First thing", above. (The two lines assumed in spike.md 13's plan:
   "1 + 2 are correct", 2026-12-19 00:23.)
1. OFFERED 2026-12-18, not answered: a "TRY IT HERE" check on the screen (a
   few seconds sent, then good / OK / poor - the signal alone misleads); the
   signal's mean over a timing in its line (now one reading at its end); the
   signal bars drawn, not "###.." (he asked what they were; then "Oh, fine").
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
- The two panels read and write cards alike (26); one reader paired with
  both shows a book once, by epubunum's design (26).
- The resend step: 100 ms. In a good place 50 has a few hundredths to gain
  at most (31).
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
- /factory-reset (the WiFi set from a phone is made - 32): the next
  thing (spike.md 13 - numbered delivery 70; his answers of 2026-12-19 in it).
- NO .uf2 FROM BEFORE 68 TO BE GIVEN TO ANYONE: GPL 3 code in them (licenses/
  README.md). GitHub's history has those files too.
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
  (epubunum first); parental controls; OTP at the end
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
- FOR THE PRODUCT'S INSTRUCTIONS (26): away from mirrors and big metal
  things, not beside other electronics; a few centimetres can be worth 8 dB.
- MORE THAN THREE LISTENERS at once: he is content with three (15:41).
- A book's line in /log still counts its resends in one number; only the
  /N/ timings split them and say the silence (31).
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

OF THE SESSION OF 2026-12-18, the same kind: link.c whole over sockets with
ReaderWebOS's own code as the reader (60, 62); and LWIP ITSELF IN SIMULATED
TIME (30, 31) - the SDK's lwIP core compiled for the PC with our lwipopts.h
(DHCP, DNS and SNTP off, MEM_ALIGNMENT 8, an arch/cc.h of a few lines),
sys_now() a variable moved on from event to event, one netif whose output
puts each packet on a made-up radio (a rate, a delay, spells in which all is
lost), and a made-up reader that acknowledges. main.c's clock and /resend
were cut out of main.c by a script and run in it. A room that fits two
figures is still made up: it foretold +60% where the board gave 5.
