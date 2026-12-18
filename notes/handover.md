# Handover - 2026-12-18 01:30, after delivery 55

For a session starting cold. Read README.md, CLAUDE.md (its rules; its
"Where things stand" and delivery log have every step's why), then
notes/spike.md - this file only says where things stand, what is
waiting, and (first) what the last delivery left to be seen.

## BUILD 51 ON THE PLUS 2 W: STARTED (00:32), A BOOK TO ITS END (00:54); THE FIXES' OWN PATHS NOT YET RUN

THE OWNER'S /LOG, 2026-12-18 00:32 (spike.md 21's end has it whole):
build 51 from his own script - his map shows core 0's stack at 4 KB -
starts clean on the Plus 2 W and ResTouch: the card, the catalogue (7
books, nothing left out), the WiFi (rssi -71, where the panel sits
now), the link (the same id, 3 pairings), NTP. The stack limit held
through all of it. A BOOK TO ITS END, 00:37 - 00:54 (spike.md 21's end;
4): 797 MB in 972.8 s = 0.86 MB/s at the owner's desk, rssi -67,
resent 201, nomem 0, no restart - the deepest stack path passed with
the limit set; one clean transfer; the card as 49's. STILL TO RUN, in
this order: a
/64/card beside a book (refused, the book goes on); a /64/read beside
a reader's /book (the book waits 5 s, 503); a file's date on the PC
(nothing was written yet - a pairing or a new book makes one); a card
with picopanel-link.txt EMPTIED, not deleted, put back into a running
panel - spike.md 21's end has the test WRITTEN WHOLE: follow it to the
letter (below).

THE PLUS 2 W'S ID AND PAIRINGS ARE VERY LIKELY GONE (01:23), AND THE
SESSION'S INSTRUCTIONS LOST THEM: the empty-file test was given without
"the panel stays powered throughout" and without "copy the file
first"; the owner emptied the file with the panel off, started it with
no card and put the card in - by the code a new id and no pairings (no
/log of it seen). His words: "If instructions were clear I would have
done it right". THE RULE FROM IT is in CLAUDE.md (a test that can
destroy something). IN THE MORNING (his 01:25): pair the readers again,
then the test as written. Ask for the /log first - it says what the
panel has now. Then the Presto (after its fill) and
the Pico 2 W.

A WEAK SIGNAL IS A REAL PLACEMENT (the owner 00:42; CLAUDE.md's
MEASURING has his words): the session said -71 was "fine for these
checks, but not for timings" and was put right - a panel beside a TV
in a room far from the router is home use. Never call such a timing
invalid; keep it apart from the by-the-router numbers, with its place
and rssi, two or three rounds. It is also the harder test of 51.

## The code review is done; its fixes are delivery 51

The owner 2026-12-17 23:39: "I want Fable to do Code Review"; to its
short list, 2026-12-18 00:07: "fix all". notes/code-review.md has the
whole of it: ten findings (how each is known - read, reasoned or run),
what 51 did about each, what was left for the product on purpose (port
8000 with no code, /info's sessions, the tokens on the card), what was
looked at and found right, what was run on the PC.

THE TWO THAT MATTERED: a /N/card refused beside a book stopped the
book's stream; a /N/read and a link book read one file from both cores.
Both were the test port breaking the link - neither seen on a board,
both read in the code. THE ONE TO WATCH: core 0's stack is now 4 KB
WITH A LIMIT (it was 2 KB with none, and reckoned at 3.1 KB at a book's
end). If 51 restarts at once, /log's first line says "A STACK
OVERFLOWED" and where - then PICO_STACK_SIZE and stack_guard (main.c)
are the two places.

TO SEE ON A BOARD, in this order (code-review.md 6; spike.md 21 has
each new /log line): it starts and sends a book as 50 did; /64/card
beside a book is refused and the book goes on; /64/read beside a
reader's /book - the book waits 5 s, 503; a file the panel made after
NTP has a date on the PC; a card with picopanel-link.txt emptied keeps
the panel's id and pairings.

NOT DONE: the build by the extension's layout (CLAUDE.md's check when
CMakeLists.txt changes) - the workspace refused the made-up home
folder; the three firmwares were built the plain way. CMakeLists.txt
changed (one compile definition, below the extension's block): SWITCH
BOARD after this zip.

## How the owner works

- He builds on Windows only: the VS Code Pico extension, or the command
  line - his pico-build-presto.ps1, pico-build-plus2w.ps1 and
  pico-build-pico2w.ps1, kept outside the repository
  (notes/toolchain.md's end). Commands written for him are PowerShell
  (curl.exe).
- Each delivery is a zip, PicoPanel-NN-topic.zip, of the files changed
  since the one before, paths from the repository's root. He applies
  it, builds, tests, and commits and pushes himself (48 is pushed,
  8f577f6 "0.0.48"; check GitHub's head against the delivery log). The
  session never commits or pushes (50 was pushed, 4210b25 "0.0.50"). Every delivery sets PICOPANEL_BUILD
  in version.h and adds its entry to CLAUDE.md's delivery log.
- A zip with CMakeLists.txt resets the extension's board choice: say
  SWITCH BOARD at the top of the delivery (his scripts are not affected).
- He tests from /log and /grab on port 8000 (the board sits by the
  router or the bed, no serial). He says "next" to go on.
- SAY ONLY WHAT WAS CHECKED - he has caught guesses stated as fact.
  Every delivery says what was built and checked here and what only the
  boards can show.
- Secrets: never logged or repeated (tokens, pairing codes, keys, the
  WiFi password); no WiFi names in notes or messages; no absolute paths,
  user or machine names in tracked files. NO EXFAT, EVER.

## The boards now

| Board | Runs | State |
|---|---|---|
| Presto | build 46 | ON /fill since 17:04:56: the 128 GB card (formatted by the panel), 2.17 MB/s, about 16.3 h - due about 09:30 2026-12-18. At the end of the bed, weak WiFi (fine for a fill). |
| Plus 2 W on the ResTouch 3.5 | build 51 (00:32 started clean; 00:54 a book to its end at the desk, 0.86 MB/s; SINCE 01:23 VERY LIKELY A NEW ID AND NO PAIRINGS - above, its /log not seen) | Before, on 49: The 30 GB Harry Potter card, its own id b304f604-..., 3 pairings at 23:10 (1 at 18:13; the SHIELD and MONSTER among them - the third not said). 23:10 - 23:36 by the router: the same book in DRAW 1.21 MB/s, STILL 1.22, back to back (47's DRAW 0.33) - spike.md 20. |
| Pico 2 W | - | 49 to try after the Plus 2 W (it fits the ResTouch too). |
| NVIDIA SHIELD | epubunum's reader | Paired with both panels (each pairing kept on its card). The Presto's token was pasted into the chat at 15:40 - re-pairing was asked; not confirmed. |
| MONSTER (Windows, Win64) | epubunum's reader | Paired with the ResTouch (said at 23:31) - only after its old reader config was moved aside (handoff-epubunum.md 6). |

## Waiting on the owner

0. BUILD 51's OWN PATHS ON THE PLUS 2 W (above: a book to its end
   first), then 51 on the Presto and the Pico 2 W - before anything
   else is built on it.
1. THE FILL'S END (about 09:30 2026-12-18): /log says "fill: COMPLETE";
   the card to the PC; `verify_fill.exe <drive>` (sent at delivery 43;
   tools/verify_fill.c; spike.md 18). A fake or failing card shows as
   blocks that are not their own.
2. THE REST OF 49 ON THE RESTOUCH (spike.md 20): a /8/still partway
   through a book - its line ends "held gentle beside a book", nomem 0;
   a refused call's why in /log (curl.exe http://<panel>:47821/books
   with no headers shows one; the SHIELD's /slice the real one); the
   picture turned (-DPICOPANEL_ROTATE_180=ON in his script - he expected
   49 to turn it: the option is OFF by default). Then the Pico 2 W (14
   KB of C heap - the tightest). DRAW's two near-stalls and 5x resends
   (one run) - again if he wants them explained.
3. Asked, not answered: did the SHIELD list all 115 books (build 45/46)?
4. Offered, waiting for "now or after the fill": a progress BAR for
   /format (and /fill) on the screen (CLAUDE.md NEXT 2e).

## Settled (each with its record in spike.md)

- Speed: builds 17 - 32 cost nothing; the WiFi moves 10 - 25 % with the
  hour - compare builds back to back. A book from the card to the
  SHIELD: about 1.2 - 1.5 MB/s, the card never the limit (10).
- No-copy (lwIP's TX_SINGLE_PBUF 0): no gain - dropped, and never built
  for a delivery (the owner 22:07) (10).
- The Cancel trouble was the reader's: a 60 s Cancel and hidden
  downloads - notes/handoff-epubunum.md is for epubunum's session (16).
- A crash or hang restarts the board by the watchdog; /log says why (16).
- /format works (every write closed - 42); swaps keep the card's own id
  and pairings (42); a card Windows copied 72 GB onto was marked clean
  (45).
- The catalogue: SQLite 3.55.0, one per card (/picopanel-books.db),
  found set a bitmap, 1 KB pages on the Pico 2 W; checked on the PC to
  40000 books on the Pico 2 W's memory (19, 20).
- The first open of a new catalogue on a card Windows had filled took
  10.3 s once (likely FatFs's free-cluster search) - not again after.
- The ResTouch's card slot is wired for SPI as shipped; the card shares
  the LCD's bus (47, spike.md 20).
- DRAW on the ResTouch: 47 starved the card (0.33 MB/s - one read a
  picture); 48 reads between strips - DRAW now costs a book about 3 s in
  690 (49's runs, spike.md 20). nomem came from /1/ sends beside a
  book, not DRAW - 49 holds them gentle.

## Open, in no order (CLAUDE.md NEXT 3 - 4)

- /slice IS WHAT A STREAMING-ONLY READER NEEDS FOR SOUND (the owner
  2026-12-18 00:49: the Ember32 TV "will not be able to download an
  antire 800M book"; 00:52: webOS, Vega, tvOS the same). epubunum's
  reader leaves 1 GiB free - Download book wants about 1.8 GiB free for
  the 798 MB book, the cache's copy about 2.6 - and the "other" readers
  keep no copies at all; without a copy the audio is played through the
  server's /slice, which PicoPanel does not have (link.h: "Not here
  yet"). Read in epubunum's notes and code (3d47395), not tried on a
  device. And a DOWNLOAD THAT KEEPS NOTHING, to time a whole book to
  such a device: asked of epubunum and the other readers' repositories
  - notes/handoff-epubunum.md 7. With no code: the panel's /log already
  times each 512 KiB block a reader asks.
- Books moved from one server to another can be hidden from a reader;
  MONSTER paired only after its old config was moved aside (the owner
  23:31: "needs investigation") - notes/handoff-epubunum.md 6. /books
  sends no book id (path, name, size, modified); the server's id moved
  with the card until 17:55.
- The SHIELD's /slice refused 401 "not paired" while its /book calls
  passed, then the book asked from 0 four times while it was being sent
  (18:39 - 18:41) - notes/handoff-epubunum.md 5; 49's /log will say why
  such a call fails.
- The WiFi set by QR code at the first start, the time zone from the
  phone (spike.md 13 - numbered delivery 56).
- A panel's id travels with its card: two panels given copies of one
  card share an id (seen 17:55). Whether the id should be the board's
  or the card's - for the owner.
- An eject (a command or on the touch screen) - the owner asked "How do
  I eject card from panel?"; today: take it out when no book is being
  sent (the catalogue is committed after each scan).
- The rotation as a default or a /rotate call (offered 22:19, not
  answered).
- The free-cluster hint noted once in the background, so a first create
  is never slow (19).
- Duplicate books folded; the link's list paged or "changed since"
  (epubunum first); the signal meter; parental controls; OTP at the end
  (11); audiobooks (his choice not given); /slice.
- C++ is allowed where something wants it (CLAUDE.md LANGUAGES).

## The cloud workspace (does not carry over)

Everything here is rebuilt from CLAUDE.md's recipe (apt's ARM toolchain;
the Pico SDK 2.3.1 cloned with its submodules; PICO_SDK_PATH set; a
made-up WiFi: -DWIFI_SSID=test -DWIFI_PASSWORD=testtest). Build all
three firmwares before a delivery (pimoroni_presto,
pimoroni_pico_plus2_w_rp2350, pico2_w) with -Wall -Wextra on ours and
no warnings - never the no-copy build (the owner 2026-12-17 22:07) -
and the extension's layout once (a fake .pico-sdk) when CMakeLists.txt
changes. A cold build of the three takes about 3 - 4 minutes on the
workspace's two cores. The PC checks of the catalogue (the real FatFs,
sqlport.c, catalog.c and SQLite on a card image - spike.md 19, 20) were
programs in the workspace, not in the repository: written again from
those sections if needed.
