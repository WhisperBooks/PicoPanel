# Handover - 2026-12-17, after delivery 47

For a session starting cold. Read README.md, CLAUDE.md (its rules; its
"Where things stand" and delivery log have every step's why), then
notes/spike.md - this file only says where things stand and what is
waiting.

## How the owner works

- He builds on Windows only: the VS Code Pico extension, or the command
  line - his pico-build-presto.ps1 and (from 47) pico-build-restouch.ps1
  [plus2w|pico2w], kept outside the repository (notes/toolchain.md's
  end).
  Commands written for him are PowerShell (curl.exe).
- Each delivery is a zip, PicoPanel-NN-topic.zip, of the files changed
  since the one before, paths from the repository's root. He applies
  it, builds, tests, and commits and pushes himself (46 is pushed,
  d578290 "0.0.46"; check GitHub's head against the delivery log). The
  session never commits or pushes.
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
| Plus 2 W on the ResTouch 3.5 | build 9 | 47 to try: its first card, link and catalogue. |
| Pico 2 W | - | 47 to try after the Plus 2 W (it fits the ResTouch too). |
| NVIDIA SHIELD | epubunum's reader | Paired with the Presto (the pairing kept on the card). Its token was pasted into the chat at 15:40 - re-pairing was asked; not confirmed. |

## Waiting on the owner

1. THE FILL'S END (about 09:30 2026-12-18): /log says "fill: COMPLETE";
   the card to the PC; `verify_fill.exe <drive>` (sent at delivery 43;
   tools/verify_fill.c; spike.md 18). A fake or failing card shows as
   blocks that are not their own.
2. DELIVERY 47 ON THE RESTOUCH (CLAUDE.md NEXT 2d3, spike.md 20): the
   Plus 2 W first - "card: ... SPI at 25 MHz", "sqlite: ... started",
   the catalogue's scan, the link's books, a book streamed, /64/card,
   the screen right with the card busy (/64/draw during /64/card). Then
   the Pico 2 W (14 KB of C heap left - the tightest). If the card will
   not start: the slot's pads (H1 - H6) may be set to SDIO - a photo.
3. Asked, not answered: did the SHIELD list all 115 books (build 45/46)?
4. Offered, waiting for "now or after the fill": a progress BAR for
   /format (and /fill) on the screen (NEXT 2e).

## Settled (each with its record in spike.md)

- Speed: builds 17 - 32 cost nothing; the WiFi moves 10 - 25 % with the
  hour - compare builds back to back. A book from the card to the
  SHIELD: about 1.2 - 1.5 MB/s, the card never the limit (10).
- No-copy (lwIP's TX_SINGLE_PBUF 0): no gain - dropped (10).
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

## Open, in no order (CLAUDE.md NEXT 3 - 4)

- The WiFi set by QR code at the first start, the time zone from the
  phone (spike.md 13 - numbered delivery 48).
- An eject (a command or on the touch screen) - the owner asked "How do
  I eject card from panel?"; today: take it out when no book is being
  sent (the catalogue is committed after each scan).
- The free-cluster hint noted once in the background, so a first create
  is never slow (19).
- Duplicate books folded; the link's list paged or "changed since"
  (epubunum first); the signal meter; parental controls; OTP at the end
  (11); audiobooks (his choice not given).
- C++ is allowed where something wants it (CLAUDE.md LANGUAGES).

## The cloud workspace (does not carry over)

Everything here is rebuilt from CLAUDE.md's recipe (the SDK, the
toolchain, a made-up WiFi). Build all four firmwares before a delivery
(pimoroni_presto, pimoroni_pico_plus2_w_rp2350, pico2_w, the no-copy
Presto) with -Wall -Wextra on ours and no warnings, and the extension's
layout once (a fake .pico-sdk) when CMakeLists.txt changes. The PC
checks of the catalogue (the real FatFs, sqlport.c, catalog.c and
SQLite on a card image - spike.md 19, 20) were programs in the
workspace, not in the repository: written again from those sections if
needed.
