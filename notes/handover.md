# Handover - the older part (written at 65; put right 2026-12-19, delivery 83)

START WITH CLAUDE.md'S "SESSION HANDOVER": where things stand after delivery 115,
what is waiting, what comes next. THIS FILE keeps what is older and still holds:
the deliveries from 59, the checks on a board not done yet, what the review left,
how the owner works, what is settled, what is open. Where they differ, CLAUDE.md's
is right.

## Where things stand, in one screen

- THE LINK SITE: "probably a premium option" (the owner 2026-12-19 18:21). The
  panel needs none of it: its tickets stay unmade; pairing is by the code on the
  panel's screen (6a, since 60). The reader's side: handoff-epubunum.md 13, 14.
- THE PANEL'S OWN UI HAS ITS HOME SCREEN SINCE 98 (spike.md 55) AND PAIRING SINCE 100
  (57). THE PRESTO IS THE MAIN PANEL, THE RESTOUCH THE BACKUP (the owner 2026-12-20
  19:12). The rest of this point as it was written:
  THE PANEL'S OWN UI IS STILL TO BE MADE, WITH PAIRING IN IT (the owner 18:22:
  "picopanel has a UI to do yet and that will have pairing"). Touch, the keys and
  the smooth letters for it are 80 and 81. Its pairing, both ways round: a reader's
  6a code shown large, with Refuse; and the readers heard, one touched, the code IT
  shows typed on digits - what /readers, /pair/N and /code do from a PC now, so it
  works with today's reader. Who is paired, and ending it.

- BOTH PANELS RUN 85 since the evening of 2026-12-19, updated over the WiFi (45).
- THE PRESTO WAS RESET at 16:25 (77): a new id and name, NO PAIRINGS - each reader
  pairs with it again. Audiobooks on both cards,
  opened and heard from both (75).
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
- FOR EPUBUNUM'S SESSION: notes/handoff-epubunum.md; 0 - 9 are in that
  repository since its zip 809 (notes/picopanel.md), 10 - 14 ARE NOT. The owner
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
| 70 stack-crash | link.c, main.c, CMakeLists.txt: a reader that goes away restarts nothing; a block beside a copy (34). |
| 71 setup-sound | setup.c, portal.c, portal.h, portal_page.html/.h, link.c: a look around that sees, the portal's end, a sound at a book's speed (35). |
| 72 setup-steps | setup.c, portal.c, portal_page.html/.h: the setup in two steps, its quick end (36). |
| 73 audiobooks | catalog.c, catalog.h, card.h, link.c: .m4b and .mp3 listed and served (37). |
| 74 m4a | catalog.c: .m4a too; what epubunum needs to play one from a panel (handoff-epubunum.md 11). |
| 75 sound-memory | link.c: a sound leaves lwIP memory for the rest (38). |
| 76 index-speed | link.c: a connection its player left open no longer halves an .m4b's index (39). |
| 77 factory-reset | factory.c, factory.h (new), main.c, setup.c, portal.c, portal_page.html/.h, store.c, card.c, catalog.c, link.c: /factory-reset (40). |
| 78 android-setup | setup.c, portal.c, portal.h: an Android phone is told of "Sign in to network", not given the second code (41). |
| 79 wifi-notes | Notes only: wifi-network.md, the limits. |
| 80 touch | touch.c, touchtest.c, canvas.c (new), both screens, store.c, main.c: /touch (42). |
| 81 keyboard | keys.c, font_roboto.h, tools/make_font.py (new), canvas.c, touchtest.c: the keyboard, a phone's (43). |
| 82 wifi-on-panel | wifiui.c, aim.c (new), setup.c, portal.c, touchtest.c, store.c: the network chosen and typed on the panel (44). |
| 83 handover | Notes only: CLAUDE.md's beginning, this file put right. |
| 84 no-pico2w | Notes only: the Pico 2 W given up. |
| 85 wifi-update | update.c, update.h, tools/partitions.json (new), main.c, store.c: new firmware over the WiFi, /update (45). |
| 86 handover | Notes only: CLAUDE.md's beginning brought up to 85. |
| 87 brightness | store.c, store.h, screen.h, both screens, main.c: /brightness; the USB left properly before a restart (46). |
| 88 presto-brightness | presto_screen.c: the Presto's backlight by a slow PWM - 87's did nothing on it (47). |
| 89 brightness-floor | both screens: the percents count up from where each backlight begins to light (48). |
| 90 restouch-proof | touch.c, touch.h, aim.c, touchtest.c: the calibration's proof by the middle of its readings; the last readings of a touch held back (49). |
| 91 notes | notes only: handoff-epubunum.md 15 (the SHIELD's pairing, 2026-12-20), the ResTouch's touch seen. |
| 92 sound-first | link.c: blocks beside a waiting sound two segments, not four; a second ask to pair logged; 15 put right, 16 new (50). |
| 93 sound-pieces | card.c, card.h: a sound's bytes read from the card 8 KB at a time, whole sectors (51). |
| 94 sound-ahead | card.c, card.h, link.c: a sound's next pieces read while the last are on the way; "its card:" in /log after a sound (52). |
| 95 notes | notes only: handoff-epubunum.md 17, the panel's word on epubunum's open questions. |
| 96 sound-core1 | card.c, card.h, link.c: a sound's card read ahead by core 1, core 0 only sends (53). |
| 97 sound-asked | card.c, card.h, link.c: core 1 asked for the next piece as the bytes go; 16 segments of a sound on the way (54). |
| 98 home-screen | home.c, home.h new; main.c, link.c, link.h, touch.c, touch.h, CMakeLists.txt: the home screen; the screen dark while a reader is sent something and after two minutes, a touch lights it (55). |
| 99 home-seen | touch.c: a reading with no pressure is no touch, the line asked three times; home.c, home.h, main.c: the log says why the screen is lit or dark, dark at once when a reader comes, the brightness written when the screen rests; link.c, link.h: readers' names (56). |
| 100 pairing | pairui.c, pairui.h new; home.c, home.h, main.c, link.c, link.h, CMakeLists.txt: pairing on the panel - the readers heard, the reader's code typed on digits, the pairings and ending one, "Refuse" under a reader's own code (57). |
| 101 pairs-used | link.c, link.h, pairui.c: each pairing's row says when it was last used, and the question before ending one its id's beginning - two pairings of one name told apart (58). |
| 102 backspace | pairui.c: the digits' backspace has the keyboard's sign; "Code on <reader>:" fits the Presto's line (58's end). |
| 103 settings | menu.c, menu.h, library.c, library.h new; home.c, home.h, main.c, catalog.c, catalog.h, canvas.c, screen.h, CMakeLists.txt: the home screen has one button, "Settings"; its menu - the library (the books by name, scrolling; a book's page), pairing, the brightness, the details, "System" (About with developer mode's seven touches, the factory reset; Licenses, Account, Update, Send Log to come) (59). |
| 104 rename | spike/speedtest_c is PicoPanel/ (`git mv` first), speedtest.uf2 / .bin are PicoPanel.uf2 / .bin; CMakeLists.txt, main.c, tools/, VENDORED.txt for it. No behaviour changed, but a book in no folder says "root" (60). |
| 105 count | count.c, count.h new; factory.c, factory.h, main.c, menu.c, CMakeLists.txt: ten seconds counted down with "Cancel" before the factory reset erases and before new firmware is written (61). |
| 106 about-taps | menu.c, menu.h: developer mode's seven touches count anywhere on "About" (its first line alone before), a line counts them down, the log says each (61's end). |
| 107 paired-readers | pairui.c, pairui.h, menu.c, menu.h: one list, "Paired Readers" - the readers heard and not paired first ("Pair"), then the pairings; the two lists and their "Paired" / "Nearby" button are gone (62). |
| 108 updating | count.c, count.h, main.c, factory.c: after the count, "Updating" on the count's own page for the 2 s before the dark (the timings' text lines before); the reset's one message after its count too (61's end). |
| 109 caps | main.c: "DO NOT PULL THE PLUG." in capitals on the update's two pages; toolchain.md: a delivery unpacked with `tar -xmf` is always compiled. |
| 110 handover | No code: CLAUDE.md's handover written anew at the session's end; notes/customer-support.md new; the portrait question (63). |
| 111 pair-help | pairui.c, pairui.h: how a reader is paired in the owner's six lines - under the list's rows with none or one, else on a "Help" page (foot's right) with "Back" to the list (64). |
| 112 screens | textui.c, textui.h, licenses.c, licenses.h, licenses_data.h (made by tools/make_licenses.py, new), whatsnew.h new; home.c, home.h, menu.c, menu.h, pairui.c, link.c, link.h, store.c, store.h, main.c, CMakeLists.txt: a reader has 30 s to show its code; "Screen Blank" kept in flash, a touch counts with a page open; the home screen says what is playing where; "Device" under "System", "Details" in it; the licenses listed and shown; after an update the version and what is new (65). |
| 113 not-seen | pairui.c, pairui.h, link.c, link.h: a pairing whose reader has not asked since the panel started says "not seen" in its row ("unused" before - it read as never used, and after a restart every pairing said it), and "Not seen / Last seen / Seen since ..." on the page before ending one (66). whatsnew.h. |
| 114 notes | Notes only: Screen Blank and the reader rule written for the FAQ (customer-support.md 3); the Zero 2 W's limits read from fpcBookManager's code and PicoPanel's screens listed for its UI (handoff-fpcBookManager.md 5, 6); three at once (spike.md 66's end). |
| 115 handover | Notes only: the session's handover at CLAUDE.md's head (2026-12-21); a board of our own, WiFi 5 and the antenna (spike.md's end); the Pi 3B+ and compute modules (handoff-fpcBookManager.md 5). |
| 116 card-check | fatcheck.c, fatcheck.h, tools/card_check.c new: a FAT32 card checked by our own code, read-only, on the PC first; not in the firmware yet (67). |

68, 70, 77, 80, 81, 82, 85, 87, 98, 100, 103, 104, 105 and 112 have CMakeLists.txt. The deliveries before: CLAUDE.md's log.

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
| Presto | 77 or later | Reset 2026-12-19 16:25: PicoPanel-6ca5, nick "presto", the 30 GB card, 9 books. |
| Plus 2 W on the ResTouch 3.5 | 75 or later | PicoPanel-08ea, nick "ResTouch", the 128 GB card (its fill done and right, 09:56), 8 books, 2 pairings. |
| Pico 2 W | - | GIVEN UP (the owner 2026-12-19 22:02). |
| NVIDIA SHIELD | epubunum's reader 0.0.820, on cable | Forgot everything 17:30; paired with the pi5 18:18. |
| MONSTER (Windows, Win64) | epubunum's reader, on cable | Paired with PicoPanel-08ea 2026-12-18 12:55. |
| An LG TV (webOS) | ReaderWebOS | Could not pair before 60 (spike.md 27); not heard since. |
| Ember32 (Amazon Ember 32" TV, Fire OS 8) | epubunum's reader, Android 32-bit | Will not hold an 800 MB book - handoff-epubunum.md 7. THE OWNER'S REAL TEST (2026-12-18 16:05): "ResTouch + Ember32 in same room both using Wifi". Not known to have been paired with a panel. |

## Waiting on the owner

0. CLAUDE.md's "SESSION HANDOVER": the /touch logs first.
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
- A panel to be given away: a build without wifi.cmake's network (spike.md 40).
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
- AUDIOBOOKS ARE LISTED (73, 74, spike.md 37): .m4b, .m4a and .mp3 by name; the
  Delphi reader plays an .m4b from a panel since 2026-12-19 15:10
  (handoff-epubunum.md 11). Open: readers that do not know them are
  given them too; the link's /books has no kind. FAT32's 4 GB a file holds.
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
a made-up WiFi: -DWIFI_SSID=test -DWIFI_PASSWORD=testtest). Build
both firmwares before a delivery (pimoroni_presto,
pimoroni_pico_plus2_w_rp2350; not pico2_w any more) with -Wall -Wextra on ours and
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
