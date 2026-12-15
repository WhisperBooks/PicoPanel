# The spike - before deciding anything

Where it began: fpcBookManager's notes/kickstarter.md section 14 (the
Pico model, the Presto 14.7, the ResTouch on the Plus 2 W 14.8). What is
there is not repeated here; this note is where the spike's plan and its
results now live. The owner, 2026-12-15 14:09: a repository of its own,
C/C++ after the MicroPython tests (Free Pascal can target a Pico, but the
WiFi's stack - cyw43, lwIP, mbedTLS - and the boards' drivers are C and
C++).

## 1. The boards (with the owner since 2026-12-15)

| | Presto | Pico Plus 2 W | Pico Plus 2 (no W) on the ResTouch 3.5 | Pico 2 WH (coming 2026-12-16) |
|---|---|---|---|---|
| Chip | RP2350B, 8 MB PSRAM, 16 MB flash | the same | the same | RP2350A, 520 KB, 4 MB flash |
| Radio | RM2 (CYW43439), gSPI by PIO | the same | NONE | CYW43439, the same driver and pins |
| Screen | 480 x 480 ST7701, fed by the chip every frame | none | the ResTouch's 480 x 320 ILI9488, its own memory | the ResTouch's, once on it |
| Touch | capacitive | - | resistive (XPT2046) | resistive |
| Card | SD slot | - | the ResTouch's, SDIO pins: GPIO 5 CLK, 18 CMD, 19 - 22 D0 - D3 - a PIO driver | the same |
| Pico SDK board | `pimoroni_presto` | `pimoroni_pico_plus2_w_rp2350` | `pimoroni_pico_plus2_rp2350` | `pico2_w` |
| Headers | - | being soldered on (the owner 18:28): then onto the ResTouch | yes | yes (the H) |

THE PLUS 2 HAS NO W (the owner 16:32: "it's not a W - no wonder it didn't
work"): the C test on it said "[CYW43] Failed to start CYW43" - no radio
chip to answer. Nothing of the ResTouch was at fault. The Plus 2 W was
found upstairs (16:44), without headers - timed on USB alone that day
(4). THE OWNER 18:28: headers go onto the Plus 2 W (a "WH") and IT goes on
the ResTouch - the Presto's twin but for the screen (the same RP2350B,
RM2 and 8 MB PSRAM): question 2.2 answered board against board. The
Pico 2 WH (tomorrow) is the cheaper board beside them: RP2350A, 520 KB,
no PSRAM - on the ResTouch its screen is drawn in strips; built here for
`pico2_w`, no warnings. The Plus 2 (no W) keeps what needs no WiFi: the
card's own speed, touch.

Cards: a 32 GB (SDHC: FAT32 as it comes) in the ResTouch now; two
128 GB come 2026-12-15 evening (SDXC: exFAT as they come - FAT32 them on
Windows with Rufus - toolchain.md 7). FAT32 for good: no exFAT in the
firmware (CLAUDE.md - Microsoft's licence).

## 2. The questions

1. SPEED: a large book from the card to a reader over WiFi.
2. WHAT THE PRESTO'S SCREEN COSTS: the same chip and radio with a screen
   fed all the time (Presto) and one that is not (ResTouch).
3. MEMORY: several readers at once (a list, a book, audio slices).
4. THE SCREEN: smooth, and touch answered, while a book goes out.
5. DOWNLOADING WHILE PLAYING: a /slice playing while 1 MB blocks of the
   same book go out on a second connection - does the audio stall?
   (fpcBookManager notes/download-while-playing.md 8.)

## 3. The order

1. DONE 2026-12-15 (4): the Presto in MicroPython ("off") and in C; the
   Plus 2 W in C - desk, end of the bed, by the router.
2. THE PRESTO'S SCREEN FED WHILE SENDING, in C - a version of
   speedtest_c that starts the screen (still, drawing): question 2.2 on
   one board. Then the Plus 2 W on the ResTouch (headers soldered; a
   screen that keeps its picture) - the same chip, radio and PSRAM as the
   Presto, so the two screens are the only difference. The Pico 2 W
   (tomorrow) after it: the cheaper board, the same tests.
3. THE PLUS 2 W IN MICROPYTHON, "off" (optional): MicroPython's cost on
   one board exactly - 4 already has it within two boards.
4. THE RESTOUCH'S SCREEN, TOUCH AND CARD - on the Plus 2 (no WiFi
   needed): Waveshare's demo (its SPI line settles SPI0 or SPI1); the
   card by a PIO SDIO driver, its read speed timed on the board.
5. THE REAL SPIKE in C: /info, /books, /book (link 1) from the card,
   announced by UDP, a real reader (the Boox) - a real book from the card
   timed in the hall against the Zero's 2.47; then questions 3 - 5.

Every timing: two or three runs, the best kept (4); never on the desk -
the monitors' noise (4); the board where it would sit and by the router;
its RSSI written down where it can be seen (USB serial).

## 4. Results

2026-12-15, the owner's house. 64 MB from memory to a wired Windows PC
(curl.exe; the PC's route checked: Ethernet). No screen started in any
run ("off"; the Presto's started from main.py at power-on - the launcher
never ran). MB/s = 10^6 bytes a second, curl's.

| Board | Code | Desk (by a laptop and 2 monitors) | End of the bed (same room) | Hall, by the router (the Zeros' spot) |
|---|---|---|---|---|
| Presto | MicroPython | 0.41 (-72 dBm) | 0.46 | 0.62 |
| Presto | C | 0.71 | 0.77, 0.85; 0.93 turned 90 degrees | 1.60 standing, 1.57 lying flat |
| Plus 2 W | C | 0.24 (-70 / -63 dBm) | 1.38 | 1.45 |
| Zero 2 W (12 Dec) | Linux, bookmanagerd, a real 842 MB book to the SHIELD | | | 2.47 |

What it says:

- A PICO IN C SENDS 1.5 - 1.6 MB/s in clean air, wherever it lies -
  the top of the 1 - 2 MB/s that the RM2's one-line gSPI allowed
  (kickstarter.md 14.7.4): the radio's wire is the ceiling. About
  two-thirds of the Zero 2 W's 2.47 in the same spot. The owner's 842
  MB book: about 9 minutes (the Zero's 5.7).
- MICROPYTHON IS ABOUT A THIRD OF C (0.46 against 1.38 at the bed, 0.62
  against 1.60 in the hall): its lwIP keeps few segments in flight. A
  measurement tool only - never the product (CLAUDE.md).
- PLACEMENT COUNTS MORE THAN ANYTHING: the bare Plus 2 W by the desk's
  laptop and monitors made a sixth of its speed at the end of the bed
  (0.24 / 1.38), at a "good" RSSI - the noise, not the signal. The
  product's manual must say: away from screens, computers and chargers.
- THE PRESTO'S STAND: in the noise it held up better than the bare board
  (0.71 against 0.24 at the desk); where the signal is weaker it cost a
  third (0.77 - 0.93 against 1.38 at the bed) and turning it 90 degrees
  was worth 15 %; by the router it cost nothing (1.60 - the best run of
  all) and how it lay made no difference. The stand makes the WiFi
  directional where the signal is weak.
- STREAMING IS NEVER THE PROBLEM: a book's audio is 8 - 16 KB/s; even
  the worst run (0.24) carries 15 such streams. Speed is for whole-book
  downloads and a library's first look (covers - 6).
- The house in use (a TV streaming) takes airtime: runs vary 10 - 20 %
  (0.77 - 0.85 at the same spot). A board's figure is its best of two
  or three runs - other traffic only ever slows one.

NOT YET: the Presto's screen fed while sending ("still", "draw" - in C
that needs the screen started; a version of the test with it, next); the
Plus 2 W in MicroPython (its exact cost on one board); the card's speed
(the Plus 2 on the ResTouch); the Pico 2 W.


## 5. Not known yet - to check on the boards

- Waveshare's page says the LCD is on SPI0; GPIO 10 - 12 are SPI1's.
- WHY the Presto's MicroPython and C differ less at the desk (0.41 /
  0.71) than the Plus 2 W's C falls there (0.24): the stand's shielding,
  likely - not measured.
- Whether carlk3's no-OS-FatFS-SD-SDIO-SPI-RPi-Pico takes the ResTouch's
  SD pins (CLK 5 is far from D0 19).
- The Plus 2 W's A2 silicon (erratum RP2350-E9) and the touch IRQ (GPIO
  17): expected fine, the XPT2046 drives it low; else poll.
- Range: a W board behind the ResTouch's board (the Presto's stand: 4).

## 6. Covers - a library's first look (the owner 17:36, not decided)

The owner: "Might it not be wise to send covers as JPG in that
situation?" Today a reader takes title, author and cover from each book
itself (fpcBookManager's uLibrary: "A book is never opened here"): the
zip's directory, the OPF and the WHOLE cover image, by ranges, book by
book. Epubunum's notes/ui-design-1.md 6d: 24 books took 21 s on a Mac's
server. At 1.5 MB/s, and less where the box sits badly, a library of a
hundred books with covers of hundreds of KB each is minutes.

- A small JPEG (about 300 pixels wide, tens of KB) in place of the cover
  sent whole: 10 - 30 times fewer bytes; and ONE call for every book's
  title, author and thumbnail in place of several ranges each
  (fpcBookManager's README lists "an index sent ahead" as BookManager's,
  not yet built).
- Who makes the thumbnail: the box, once per book, kept on the card under
  a dot-name (a JPEG can be shrunk 1/2 - 1/8 while it is decoded; a
  PNG is heavy on a Pico); or whatever puts the book on the card
  (Creator, BookManager's send, a PC tool); or EpubBuilder writing one
  into every book it makes.
- A change to what readers see: epubunum's notes/Link-protocol.md first
  (CLAUDE.md), with readers falling back to today's way where a server
  does not offer it - fpcBookManager would serve it too.

