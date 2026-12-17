# Handover - 2026-12-17 23:45, after delivery 50

For a session starting cold. Read README.md, CLAUDE.md (its rules; its
"Where things stand" and delivery log have every step's why), then
notes/spike.md - this file only says where things stand, what is
waiting, and (first) the job the owner has asked for next.

## FIRST: A CODE REVIEW (the owner 2026-12-17 23:39)

"I want Fable to do Code Review." Nobody has reviewed this code as a
whole: it grew delivery by delivery, each checked for what it changed.
The review is that look at the whole.

WHAT: our own code - spike/speedtest_c/ (main.c, link.c, card.c,
catalog.c, sqlport.c, clock.c, restouch_screen.c, presto_screen.c,
sha256.c, their headers, lwipopts.h, ffconf.h, CMakeLists.txt,
presto_st7701.pio) and tools/verify_fill.c, tools/make_splash.py -
about 10,000 lines. NOT lib/ (vendored: FatFs and Carl Kugler's SD
driver, SQLite - VENDORED.txt in each), except where our code leans on
them (crash.c takes the HardFault vector - main.c puts its own over it;
the SD driver's spi_t mutex, which the ResTouch's LCD shares; FatFs's
settings are ours). Not the splash and font headers (data), not
spike/speedtest.py (MicroPython, throwaway).

WHAT IT IS: a spike that is turning into the product - the link (a
BookManager to epubunum's readers), the card's SQLite catalogue, the
card watched and formatted are product code now; the test port 8000
(/N/mode timings, /grab, /log, /reset, /format, /fill, /readers,
/pair/N, /code/NNNNNN) is the spike's tooling. Review for correctness
and safety first, then for what would hurt as a product.

WHERE TO LOOK HARDEST (where this code can go wrong on a board - areas
to check, NOT findings; nothing here has been reviewed):
1. TWO CORES. Core 0 runs lwIP by polling, the link, port 8000, SQLite;
   core 1 draws the screen and reads the card ahead into a ring
   (card.c: CARD_SLOTS slots of 32 KB; card_stream_get / _acked,
   card_core1_step). lwIP sends from the ring's slots without its own
   copy flag (a slot given back when acknowledged - on_sent). Shared:
   the ring, card_lock (both cores), the SPI1 bus mutex on the ResTouch
   (card_bus_take/give - the lock order is in spike.md 20), the screen's
   frame. Look for: missing barriers or volatile, a slot reused before
   lwIP is done with it, a card swapped or pulled mid-stream, the lock
   order kept everywhere.
2. UNTRUSTED INPUT. The link's HTTP on 47821 (link.c: on_recv, handle,
   check_call, do_book's path / offset / length, query_value, unescape,
   header_value), its UDP on 47820 (on_udp, json_str), port 8000
   (main.c: parse_request, the pairing calls, /format's code). CLAUDE.md:
   "what a caller says is checked before it is used" - a path served
   only when it is an .epub inside the book folder. Port 8000 has no
   authentication at all, by design for the spike on a home LAN (/format
   erases the card after an on-screen code; /fill, /reset do not ask):
   say what a product must change, not as a bug.
3. PAIRING AND AUTH. sha256.c and hmac, same_secret, sessions and
   nonces (new_session, find_session, SESSIONS_MAX's eviction,
   SESSION_NONCES), link 1's X-Link-Token, the pairing steps
   (link_pair_ask / _confirm, step_*), tokens kept on the card
   (picopanel-link.txt). Rule: a token, pairing code or key is never
   logged or printed (delivery 49's refused_detail prints an id's first
   8 characters at most).
4. MEMORY. Core 0's stack is 2 KB - so big buffers are static inside
   functions: check none is used again before its first use ends
   (lwIP's callbacks, the two cores). lwIP's heap 48 KB, every send
   copied into it (TX_SINGLE_PBUF); two senders at once ran it out
   (delivery 49). The Pico 2 W: no PSRAM, 14 KB of C heap left - every
   malloc's failure handled? SQLite's memsys5 pools (sqlport.c).
5. THE CARD AND ITS FILES. FatFs over SPI; SQLite's VFS over FatFs
   (sqlport.c: locking, sync, the journal, a card pulled mid-write);
   the catalogue's scan and rollback (catalog.c); /format and /fill's
   writes (card.c, fill_pattern.h, tools/verify_fill.c); the card
   watched every 3 s, swapped while running, its id and pairings taken
   from it.
6. STAYING UP. The watchdog (main.c WATCH_MS) - every long loop or wait
   must feed it or be short; the crash handler; a silent reader given
   up (STALL_MS, 30 s); lwIP callbacks after tcp_abort returning
   ERR_ABRT, and nothing touched after (on_err frees the connection).
7. NUMBERS. Books up to 4 GB: uint64 offsets and sizes; casts to u16_t
   for tcp_write; strtoull on a caller's text; ms counters wrapping
   (now_ms differences; 49.7 days).

HOW TO REPORT: findings first, before any fix - most serious first, each
with file:line, what goes wrong, when it would on a board, and how it
is known: read in the code, reasoned, or run (a PC harness here). Say
plainly which need a board to show. Write them into notes/code-review.md
(new) and deliver it as the next zip; a short list in the chat as well.
THE OWNER CHOOSES WHAT IS FIXED; fixes come after, as deliveries (the
rules below). Do not argue settled decisions again - CLAUDE.md's
LANGUAGES, NO EXFAT, the SDK's libraries only, STREAMING FIRST, the
link's texts belong to epubunum - but a risk they carry may be named.

HELPS: the workspace builds the firmware (CLAUDE.md's recipe; the end
of this file); the PC checks of the catalogue in spike.md 19 - 20 show
how FatFs, sqlport.c and catalog.c were run on a card image here
(those programs were not kept). -Wall -Wextra are clean today; more
warnings (-Wshadow, -Wconversion, cppcheck, gcc -fanalyzer) are a
cheap first pass - say which you ran.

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
  session never commits or pushes. Every delivery sets PICOPANEL_BUILD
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
| Plus 2 W on the ResTouch 3.5 | build 49 | The 30 GB Harry Potter card, its own id b304f604-..., 3 pairings at 23:10 (1 at 18:13; the SHIELD and MONSTER among them - the third not said). 23:10 - 23:36 by the router: the same book in DRAW 1.21 MB/s, STILL 1.22, back to back (47's DRAW 0.33) - spike.md 20. |
| Pico 2 W | - | 49 to try after the Plus 2 W (it fits the ResTouch too). |
| NVIDIA SHIELD | epubunum's reader | Paired with both panels (each pairing kept on its card). The Presto's token was pasted into the chat at 15:40 - re-pairing was asked; not confirmed. |
| MONSTER (Windows, Win64) | epubunum's reader | Paired with the ResTouch (said at 23:31) - only after its old reader config was moved aside (handoff-epubunum.md 6). |

## Waiting on the owner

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
  phone (spike.md 13 - numbered delivery 51).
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
