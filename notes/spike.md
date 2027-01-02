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
2. THE SCREENS WHILE SENDING, in C - DONE 2026-12-16 (deliveries 06 -
   09; 4, 7, 8): neither the Presto's nor the ResTouch's (on the Plus 2
   W) costs the sending anything that can be measured. The Presto's
   costs memory (450 KB of SRAM); the ResTouch's next to none. STILL
   OPEN: the Pico 2 W on the ResTouch (the cheaper board, the same
   test - its build is pico2_w); the Presto's "off" by the router (lwIP
   in PSRAM against 04's 1.60).
3. THE PLUS 2 W IN MICROPYTHON, "off" (optional): MicroPython's cost on
   one board exactly - 4 already has it within two boards.
4. THE CARD - BUILT FOR THE PRESTO (delivery 12), TO TIME (9): its read
   speed on the board, and card to WiFi. Then the ResTouch's card (its
   SDIO pins awkward - 5) and touch on the Plus 2 (no WiFi needed).
5. THE REAL SPIKE in C - BUILT FOR THE PRESTO (delivery 15), TO TIME
   (10): /info, /books, /book - LINK 2, as the Zero (the owner
   2026-12-16 17:03) - from the card, announced by UDP, a real reader -
   THE SHIELD (the owner 2026-12-16
   10:46 - 10:48: the Boox is broken; the SHIELD is the reader the
   Zero's 2.47 was timed to) - a real book from the card timed in the
   hall, the Zero timed the same way the same day; then questions 3 - 5.

Every timing: two or three runs, the best kept (4); never on the desk -
the monitors' noise (4); the board where it would sit and by the router;
its RSSI written down where it can be seen (USB serial).

## 4. Results

2026-12-15, the owner's house. 64 MB from memory to a wired Windows PC
(curl.exe; the PC's route checked: Ethernet). No screen started in any
run ("off"; the Presto's started from main.py at power-on - the launcher
never ran). MB/s = 10^6 bytes a second, curl's.

| Board | Code | Desk (by a laptop and 2 monitors) | End of the bed (same room) | Hall, by the router |
|---|---|---|---|---|
| Presto | MicroPython | 0.41 (-72 dBm) | 0.46 | 0.62 |
| Presto | C | 0.71 | 0.77, 0.85; 0.93 turned 90 degrees | 1.60 standing, 1.57 lying flat |
| Plus 2 W | C | 0.24 (-70 / -63 dBm) | 1.38 | 1.45 |
| Zero 2 W (12 Dec) | Linux, bookmanagerd, a real 842 MB book to the SHIELD - a different test, the place not written down (the owner 2026-12-16: the Zero usually sits at the end of the bed) | | | 2.47 (?) |
| Zero 2 W (16 Dec) | Linux, python3's http.server, the same 64 MB by curl | | | 3.13, 3.07, 2.99 |

What it says:

- A PICO IN C SENDS 1.5 - 1.6 MB/s in clean air, wherever it lies -
  the top of the 1 - 2 MB/s that the RM2's one-line gSPI allowed
  (kickstarter.md 14.7.4): the radio's wire is the ceiling. AGAINST THE
  ZERO 2 W, the same test by the router (2026-12-16: 3.13): ABOUT HALF
  (the best Pico, 1.73, 55 %; 04 had "two-thirds", from the Zero's 2.47
  - a book to the SHIELD, another test, its place not known). The
  owner's 842 MB book at 1.6: about 9 minutes.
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

THE PRESTO'S SCREEN (2026-12-16 09:24 - 09:39, delivery 07's code, the
owner's room - not the hall; the Presto moved during the first "off";
RSSI -57 to -59 dBm in the second round). MB/s, curl's:

| Round | off | still | draw | half |
|---|---|---|---|---|
| 1 | 0.58 (moved during it - not a result) | 1.28 | 1.18 | 1.23 |
| 2 | 1.10 | 1.16 | 1.21 (157.2 pictures/s drawn, 47.4 fed) | - |

- THE SCREEN COSTS THE SENDING NOTHING THAT CAN BE MEASURED: still, draw
  and half lie within the house's 10 - 20 % from run to run, and draw -
  core 1 redrawing all 480 x 480 157 times a second - was not the
  slowest. Question 2.2 answered for the Presto: what its screen costs
  is MEMORY (the picture's 450 KB of SRAM, everything else to PSRAM -
  7), not speed.
- 1.1 - 1.3 MB/s in that room against 04's 1.60 by the router: the spot
  or lwIP in PSRAM - not known until "off" is timed by the router.

THE RESTOUCH'S SCREEN, on the Plus 2 W (2026-12-16 10:00 - 10:43,
delivery 09; MB/s, curl's; three rounds of off, still, draw by the loop,
the board untouched):

| Where (RSSI) | off | still | draw |
|---|---|---|---|
| End of the bed, one run each (-66 to -68) | 1.11 | 0.79 | 0.85 |
| End of the bed, 3 rounds | 0.96, 0.75, 0.83 | 1.00, 0.64, 0.77 | 1.09, 0.74, 0.75 |
| Hall, by the router, 3 rounds | 1.65, 1.58, 1.60 | 1.73, 1.69, 1.54 | 1.70, 1.68, 1.55 |

- THE RESTOUCH'S SCREEN COSTS NOTHING THAT CAN BE MEASURED: no mode
  wins round after round in either place. The first single runs
  (1.11 off against 0.79 still) looked like the backlight's boost
  converter (CAT6219) near the aerial - three rounds undid it: at the
  end of the bed one mode's runs spread over 0.64 - 1.09.
- THE RESTOUCH DOES NOT SHADE THE RADIO: by the router the Plus 2 W on
  it made 1.73, the best Pico figure yet (04's bare Plus 2 W 1.45, the
  Presto 1.60 - other days and traffic; within what the hall gives).
- WHERE THE SIGNAL IS WEAK, ONE RUN SAYS LITTLE: 40 % between rounds at
  the end of the bed against under 10 % by the router. A comparison
  between modes or boards is made by the router, rounds in turn.

THE PRESTO BY THE ROUTER (2026-12-16 10:59 - 11:37, delivery 07's code -
lwIP in PSRAM; three inches from the router; three rounds of the four
modes, the board untouched, three ways round):

| Facing | off | still | draw | half |
|---|---|---|---|---|
| Screen to the router | 1.23, 1.12, 1.15 | 1.11, 1.13, 1.17 | 0.99, 1.15, 1.07 | 1.03, 1.15, 1.11 |
| Turned 180 degrees | 1.07, 1.23, 1.25 | 1.04, 1.25, 1.29 | 1.24, 1.26, 1.26 | 1.15, 1.25, 1.31 |
| Turned 90 degrees (lined up with the router) | 1.28, 1.39, 1.35 | 1.22, 1.36, 1.31 | 1.25, 1.27, 1.11 | 1.30, 1.27, 1.28 |

- The screen's modes level with off in every way round: the screen's
  cost nil, a second place.
- Which way it faces matters little this close (90 degrees best, 10 %).
- BUT THE PRESTO TOPS OUT AT 1.3 - 1.4, against 1.60 in 04 (lwIP in
  SRAM then) and the Plus 2 W on the ResTouch's 1.73 that morning (lwIP
  in SRAM): LWIP IN PSRAM, likely - or three inches being too close.
  speedtest_sram.uf2 (delivery 11 - 7) settles which.

THE PRESTO WITH LWIP IN SRAM (2026-12-16 ~12:00, speedtest_sram.uf2 of
delivery 11 - the picture 240 x 240; by the router, the distance not
written down; three rounds, the board untouched):

| Mode | Three rounds |
|---|---|
| off | 1.88, 1.94, 1.86 |
| still | 1.96, 1.86, 1.80 |
| draw | 1.97, 2.00, 1.86 |
| half | 1.91, 1.86, 1.84 |

- LWIP IN PSRAM COST THE PRESTO A THIRD: 1.9 - 2.0 with lwIP in SRAM
  against 1.2 - 1.4 with it in PSRAM that morning by the router. 2.00
  MB/s: the best Pico yet - the top of the RM2's one-line gSPI (1 - 2
  MB/s, kickstarter.md 14.7.4), two-thirds of the Zero's 3.13.
- So on the Presto LWIP STAYS IN SRAM, and the picture is 240 x 240
  doubled (the owner 2026-12-16 12:09, "OK" - 7): what bookpanel shows
  is codes, a QR code, lists and a status line, on a screen that
  sleeps; its smallest screen, the Display HAT Mini, is 320 x 240.

THE ZERO 2 W AND THE PI 5 (2026-12-16 11:41 - 11:49, python3's
http.server, the same 64 MB by curl): the Zero 2 W by the router 3.13,
3.07, 2.99; the Pi 5 wired 115.8, 116.9, 117.7 (gigabit, full) and on
its WiFi 15.4, 21.5, 26.3 (802.11ac, 5 GHz likely). The Pi 5 wired
shows THE PC AND ITS WIRE ARE NEVER THE LIMIT in these timings: the
board's WiFi is. The Zero is the fair match - the Pico's radio's
sibling (CYW43438, 2.4 GHz, one stream) - and its 4-bit SDIO to the
radio against the Pico's one-line gSPI is most of the gap.

THE PICO 2 WH ON THE RESTOUCH (2026-12-16 16:57, delivery 09's code,
pico2_w; by the router; three rounds, untouched): off 1.60, 1.56, 1.54;
still 1.62, 1.65, 1.73; draw 1.64, 1.65, 1.75. THE CHEAPEST BOARD IS AS
FAST AS THE PLUS 2 W (1.73): no PSRAM and less flash cost the WiFi
nothing; the screen nothing either. Step 2 is done on all three boards.

A REAL BOOK TO THE SHIELD (10, 2026-12-16): 797 MB in 628.6 s = 1.33 MB/s
(build 15, 16 KB reads); 495.3 s = 1.61 MB/s (build 16, 32 KB reads).
The read-ahead alone 2.42, the card alone 2.43: neither side alone is
the limit - they overlap only in part (10).

A REAL BOOK FROM THE OWNER'S DESK, A WEAK SIGNAL (21's end, 2026-12-18
00:37, build 51, the Plus 2 W on the ResTouch, STILL): 797 MB in 972.8
s = 0.86 MB/s, rssi -67 (the owner's; -71 at the join, -61 on the
screen at the end), resent 201, nomem 0. Its place's own number - not
one to set against the by-the-router books (CLAUDE.md MEASURING, the
owner 2026-12-18 00:42): 49's there were 1.21 - 1.22.

NOT YET: the Plus 2 W in MicroPython (its exact cost on one
board); the card's speed (the Plus 2 on the ResTouch); the Pico 2 W.


## 5. Not known yet - to check on the boards

- SETTLED 2026-12-16: the LCD is on SPI1 (Waveshare's demo code uses
  spi1 on GPIO 10 - 12) - 8.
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


## 7. The Presto's screen while sending (deliveries 06 - 08, timed: 4)

speedtest_c on the Presto starts its screen at power-on (still, with
the address on it) and the address chooses what the screen does from
that timing on - one .uf2, every mode timed in the same spot within
minutes, so the house's other traffic weighs on all of them alike:

| Address | The screen |
|---|---|
| `/64/off` | not fed: PIO and DMA stopped, dark |
| `/64/still` | 480 x 480 from SRAM, sent to the panel every frame; one picture |
| `/64/draw` | the same, the whole picture redrawn by core 1 as fast as it goes (a moving band and the text - speedtest.py's draw) |
| `/64/half` | 240 x 240 (the same SRAM, its first quarter), each pixel 2 x 2; redrawn as draw |

`/64` alone keeps the last mode. Anything else after the number is
refused (400). On the other boards: `/N` or `/N/off` only.

DELIVERY 06 SMEARED (the owner 2026-12-16 08:49, a photo: "Messy
screen"): the text there, but each bright pixel dragged to the right in
streaks, lines shifted. The picture was in PSRAM, and PSRAM could not
keep the panel fed: the pixel machine ran dry and held its last pixel.
The sums: the panel takes 960 bytes a line every 42.4 us - about 25
MB/s while a line is drawn. The SDK runs PSRAM at 75 MHz at 150 MHz
(its limit 133); a fresh 8-byte read costs 30 of its clocks (command 2,
address 6, wait 6, data 16) - 20 MB/s; only unbroken runs of reads skip
the first 14, and every fetch of code from the flash (the same bus, the
QMI) breaks the run. Pimoroni's MicroPython keeps its 480 x 480 picture
in SRAM for this. A FINDING FOR THE PRODUCT: a Presto showing 480 x 480
in 16 bits gives the picture 450 KB of its 512 KB SRAM; everything else
- the network's buffers, the card's, the books' - lives in PSRAM.

DELIVERY 07: the picture in SRAM (450 KB; half uses its first 112.5
KB); lwIP's heap and pools in PSRAM (lwipopts.h - Pimoroni's MicroPython
does the same on the Presto); the bytes sent repeat every 8 KB, not 64
(SRAM again; lwIP points at them a segment at a time, so no change to
the speed). About 40 KB of SRAM is left free. The other boards are as in
delivery 04. SO "OFF" IS NOT DELIVERY 04's PRESTO: its lwIP is in PSRAM
now - off against 04's 1.60 MB/s (by the router) is what PSRAM costs the
network; still, draw and half against off are what the screen costs.

HOW IT IS BUILT. Core 1 does all of the screen: the panel's setup, the
interrupts that feed it, the drawing; core 0 sends. So what is timed is
what the screen costs the SENDING through what both share (the SRAM's
bus; the QMI that PSRAM and the flash share), not the drawing's CPU
time (MicroPython's draw timed both together). The feed is Pimoroni's
ST7701 driver written again in C (their presto repository,
drivers/st7701, MIT - the licence is in presto_screen.c and
presto_st7701.pio): the panel's commands, the PIO programs, the timing
words (checked here word for word against theirs, two frames) and the
DMA chain are theirs; not the palette mode, nor PicoGraphics (C++).
Text by an 8 x 8 font (font8x8.h, Daniel Hepper's, public domain).

THE CLOCK: 150 MHz, the SDK's for the Presto (delivery 04's C test ran
there too); Pimoroni's MicroPython runs it at 200. At 150 the panel is
fed 47.4 frames a second at 480 x 480 and 56.8 at 240 x 240.

WHAT TO WRITE DOWN, by the router and where a box would sit, two or
three runs of each mode, the best kept: the board's line on USB serial
(or its screen) -

    64 MB in 40.03 s = 1.60 MB/s (12.8 Mbit/s), rssi -58 dBm, screen draw, 21.0 pictures/s drawn, 47.4 frames/s fed

"frames/s fed" is the feed alive (about 47 or 57; 0 in off); "pictures/s
drawn" is how fast core 1 redraws the whole screen while the WiFi sends
- a first look at question 4 (smooth while a book goes out).

WHAT THE SCREEN SHOWED (photos, 2026-12-16 09:19 - 09:34): the text
clean; red, green, blue and yellow bands - the colours and bit order
right; off dark ("0.0 fed"), still back after it - the feed stops and
starts again. In draw and half the band shows as several stripes at
once and the text flickers or is gone: core 1 blanks and redraws the
one picture the panel is being fed (157 a second in draw, about four
times that in half, against 47 or 57 frames), so the panel shows parts
of several. Expected of the test; a real screen draws only what changes
- at 480 x 480 there is no SRAM for a second picture to draw out of
sight.

IF THE SCREEN STILL COSTS A LOT, the levers to try next (none tried):
lwIP's hot buffers back in SRAM (fewer of them); the WiFi driver's and
lwIP's hot code in SRAM; 200 MHz as Pimoroni's MicroPython (PSRAM and
flash faster too); 8 bits a pixel with Pimoroni's palette (225 KB of
SRAM at 480 x 480).

## 8. The ResTouch's screen while sending (delivery 09, timed: 4)

The same test for the W boards on Waveshare's Pico-ResTouch-LCD-3.5:
the Plus 2 W's build and the Pico 2 W's drive its screen (an ILI9488,
480 x 320), started at power-on with the address on it. The panel KEEPS
ITS PICTURE - nothing is sent while it does not change:

| Address | The screen |
|---|---|
| `/64/off` | the backlight off, nothing sent |
| `/64/still` | one picture sent at the start of the timing, then nothing |
| `/64/draw` | the whole picture drawn and sent over SPI again and again, as fast as it goes |

No half (refused, 400). On a bare board the same goes out on GPIO 8 -
15 with nothing on them - harmless; off is then delivery 04's test.

HOW. Waveshare's board puts the ILI9488's 16-bit parallel bus behind two
shift registers (74HC4094) and a counter, fed by SPI1 - so pixels go as
RGB565, two bytes each, at SPI speed (Waveshare: 60 MHz tested; here 40
asked for, 37.5 given at 150 MHz - the 74HC parts at 3.3 V - printed on
the board's first lines). A command goes as one byte, its data as two
(0, then the byte) - as Waveshare's demo driver (LCD_Driver.c in their
Pico-ResTouch-LCD-X_X_Code; their setup values, not their code). Core 1
draws the picture in 10 strips of 32 lines into two 30 KB buffers in
turn while DMA sends the other: no framebuffer, so the Pico 2 W (520
KB, no PSRAM) fits. A picture is 300 KB: about 65 ms at 37.5 MHz, so
draw sends about 15 pictures a second. lwIP stays in SRAM on these
boards; the pattern stays 64 KB.

Pins (Waveshare's): SPI1 - GPIO 10 clock, 11 data; 8 DC, 9 the panel's
CS, 13 backlight, 15 reset; 16 the touch's CS and 22 the card's CS held
high. Landscape, as Waveshare's U2D_R2L - upside down or mirrored: say.

WHAT TO WRITE DOWN: as 7 - two or three rounds of off, still, draw in
the same spot (7's loop with 'off','still','draw'), by the router; the
board's line, with pictures/s drawn and fed (the ResTouch's "fed" is
whole pictures sent). AGAINST: delivery 04's Plus 2 W, bare, 1.45 by
the router.

WHAT IT SHOWED (photos, 2026-12-16 09:57 - 10:07): white text on
black, the right way up; draw's band red, green, blue, yellow; 37.5 MHz
clean. In draw the band's edge is often slanted or two colours: the
ILI9488 refreshes from its own memory on its own clock, across the way
the picture is written, so a half-written band shows - a real screen
would write in step with the panel's TE line, which the board does not
bring to the Pico.

DELIVERY 11 - WHAT LWIP IN PSRAM COSTS. Its heap cannot shrink to fit
beside the 450 KB picture: with LWIP_NETIF_TX_SINGLE_PBUF lwIP copies
every byte not yet acknowledged into it (16 segments, 23 KB, and more),
and fewer in flight would change the test. So Compile on the Presto now
makes two firmwares: speedtest.uf2 as before, and speedtest_sram.uf2 -
lwIP in SRAM with the other boards' settings, the picture 240 x 240 in
every mode to make room (half's picture; about 290 KB of SRAM left
free). The pattern is 8 KB in both, so where lwIP lives is the only
difference. Its first lines say "lwIP in SRAM". HOW: the same spot,
untouched; speedtest.uf2's off three times, then speedtest_sram.uf2's
off three times (still and draw too, if there is time) - by the router
at a metre or two, not three inches.

## 9. The card (deliveries 12 - 13 - to time)

The Presto's speedtest mounts the SD card at power-on and picks the
BIGGEST FILE on it (three folders deep) to time - on the owner's card
(the Harry Potter books, FAT32, a slow card) the biggest book. Two new
words in the address:

| Address | What is timed |
|---|---|
| `/64/read` | 64 MB of the file read on the board and thrown away: THE CARD ALONE. The answer is a line of text with the speed |
| `/64/card` | 64 MB of the file sent over WiFi: CARD AND WIFI TOGETHER - what a reader would get, the link aside |

The number is MB as before, the file's size the most; /card alone is
64. The screen's mode stays as it was. The board's first lines name the
card (its size, FAT32), the file and its size; a card that is exFAT is
reported, not read (CLAUDE.md), with the way to make it FAT32.

HOW. Carl Kugler's no-OS-FatFS-SD-SDIO-SPI-RPi-Pico (v3.6.2, Apache 2.0)
with ChaN's FatFs R0.15, vendored in lib/ (VENDORED.txt) - CLAUDE.md's
"a PIO SDIO driver", named. FatFs's settings are spike/speedtest_c/
ffconf.h: FF_FS_EXFAT 0 (checked here: no exFAT code in the build). BY
SPI FOR NOW, not SDIO: the card is on SPI0 (GPIO 34 clock, 35 out, 36
in, 39 CS - as Pimoroni's MicroPython reads it), and the driver's SDIO
keeps to PIO 0 and 1 below GPIO 32 - the card's pins are above it. SPI
at 25 MHz (a card's top in SPI mode) carries about 3 MB/s at most; the
card is read 32 KB at a time (one f_read, many sectors). If /read comes
out near the WiFi's 2 MB/s, the card would be the limit, and SDIO (four
lines, about 4 times SPI) the next step - a change to the driver, or a
PIO SDIO of our own.

WHAT TO WRITE DOWN: the board's lines (the card, the file); /64/read
three times (the card alone); then /64/card three times by the router
(card and WiFi), the same spot as the 2.0 rounds; with the card's make
and class if known. AGAINST: the WiFi alone, 1.9 - 2.0 (4).

FIRST RUNS (2026-12-16 12:50 - 13:03, delivery 12, the owner's desk -
to check it works, not a timing place): the card at first not mounted
(the 39-byte answers were the refusal); then /64/read 2.43 MB/s (the
screen's line) - THE CARD ALONE, the slow card, SPI at 25 MHz: faster
than the WiFi's 2.0. At the desk /64/card 0.56 against /64/off 1.03:
card to WiFi HALF the WiFi alone - below even the two taking turns
(1 / (1/1.03 + 1/2.43) = 0.72), because core 0 read the card itself:
13 ms a 32 KB read with lwIP and the WiFi unserved, the segments in
flight drained, the link idle.

DELIVERY 13 - THE CARD READ AHEAD ON CORE 1: /N/card now has core 1
read the file into a ring of four 16 KB buffers while core 0 sends from
it (card.h's stream; core 1 is otherwise idle on the Presto bar its
screen's interrupts). Card to WiFi should then come near the slower of
the two - the WiFi's 2.0 by the router. /N/read is as before (core 0,
the card alone). TO TIME, by the router, untouched: off and card in
turns, three rounds (the loop with 'off','card').

BY THE ROUTER (2026-12-16 13:11 - 13:24, the same spot for both builds;
off and card in turns, three rounds, untouched):

| Build | off | card |
|---|---|---|
| 12 - the card read on core 0 | 1.30, 1.34, 1.22 | 0.86, 0.90, 0.85 |
| 13 - read ahead on core 1 | 1.16, 1.29, 1.46 | 1.19, 1.17, 1.20 |

- READ AHEAD, THE CARD COSTS THE SENDING LITTLE OR NOTHING: card was
  two-thirds of off in 12 - exactly the two taking turns (1 / (1/1.30
  + 1/2.43) = 0.85) - and 90 - 100 % of it in 13.
- TO WATCH: card stayed at 1.17 - 1.20 in all three rounds while off
  went 1.16 - 1.46 - the air, or a ceiling near 1.2 in the stream (16 KB
  reads, against /read's 32 KB; core 1 also serving the screen's
  interrupts). It shows only where the WiFi can do better: by the
  router when the air is good (1.9 - 2.0 in the morning). If card stays
  near 1.2 while off reaches 2, the ring's buffers grow next.
- off at 1.2 - 1.5 here against 1.9 - 2.0 for the same layout in the
  morning: the hour's traffic, or not the same spot - not known.

## 10. A real book to the SHIELD over the link (delivery 15 - timed 2026-12-16)

The Presto is a BookManager to a reader, LINK 2 - what the Zero does
with pairing by the code on (the owner 2026-12-16 17:03; Link-protocol
12d: a reader of link 2 refuses a server of link 1). Written again in C
from bookmanagerd's rules (fpcBookManager server/uServer.pas,
uReaders.pas, common/uLinkCommon.pas) and epubunum's
notes/Link-protocol.md:

- ANNOUNCED every 2 s on UDP 47820: "app":"BookManager", "link":2, name
  "PicoPanel", its id, "port":47821.
- HTTP ON 47821, one call a connection, "Connection: close": /info (with
  ?client=&nonce=: the pairing proved, bound to the address the call
  came in on, and a session of 600 s - 12a); /books (the card's .epub
  files, three folders deep, as bookmanagerd lists them; listed again
  at most every 15 s), /book (whole from an offset, or a block of at most
  16 MiB - read from the card by core 1's read-ahead, one at a time),
  /bye - signed calls (12b; a nonce used again refused; link 1's
  X-Link-Token still taken). /pair from a reader (6a) is refused: the
  Presto pairs from its side.
- PAIRING BY THE READER'S CODE (6), FROM THE PC FOR NOW (a touch keypad
  later - the owner left it open; assumed): readers announcing on 47820
  are listed; on the test port (8000):

      curl.exe -s http://PRESTO:8000/readers        the readers heard, numbered
      curl.exe -s http://PRESTO:8000/pair/1         reader 1 shows a code
      curl.exe -s http://PRESTO:8000/code/123456    the code it shows

  The token the reader answers is kept under its id ON THE CARD
  (/picopanel-link.txt, with the Presto's own id, made at its first
  start) - assumed (the owner left it open). The card's file holds the
  tokens: whoever has the card can read them.
- THE HASHES: our own SHA-256 and HMAC (sha256.c, from FIPS 180-4 and
  RFC 2104), checked at each start against FIPS's "abc", RFC 4231's
  case 2 and Link-protocol 12a's and 12c's vectors - passed here on the
  PC; on a failure the link does not start. Random ids, nonces and
  sessions from pico_rand (the RP2350's TRNG).
- NOT HERE: /slice (a book's audio streamed - the SHIELD playing needs
  it; downloading does not), the link site's tickets, Bonjour, 6a.

HOW TO TIME IT (the step's question - a real book, card to reader):
1. The Presto by the router, the card in, flashed; its serial lines say
   "link: BookManager "PicoPanel" (link 2), id ..., N books".
2. On the SHIELD, open the reader's link panel ("Get books from
   BookManager"); /readers lists it; /pair/1; type the code the SHIELD
   shows with /code/NNNNNN. "paired with ... - kept on the card".
3. The SHIELD should then show PicoPanel's books. DOWNLOAD BOOK on the
   biggest. The serial line at its end: "link: <path> - N bytes in S s =
   R MB/s" (and on the screen).
4. The same book from the Zero to the SHIELD, the same spot, the same
   hour - the comparison the spike is for.

TIMED (the owner 2026-12-16 17:20 - 17:59, build 15, the Presto by the
router on a PSU, no serial): PAIRED FIRST TIME - the SHIELD took the
link-2 proof and listed 7 books under PicoPanel. One book of 797 MB
downloaded whole: 628.6 s = 1.33 MB/s by the SHIELD's log, steady all
the way; the Presto's screen said the same. The Zero 2 W: 842 MB in
5.7 min (about 2.5 MB/s), from the owner's earlier downloads, its usual
spot (the end of the bed) - not yet the same book at the same spot.

WHAT HOLDS IT (likely, delivery 16 measures it): not the WiFi - the
Presto sent 1.88 - 2.00 from memory (4) - and not the card alone (/read
2.43, 9). The read-ahead in build 15 read 16 KB at a time, 4 slots: a
card command and its wait for every 16 KB. Delivery 16 makes it 4 x 32
KB and adds /N/stream, the read-ahead timed alone with no WiFi:

    curl.exe -s http://PRESTO:8000/64/stream     the read-ahead alone
    curl.exe -s http://PRESTO:8000/64/read       the card alone (core 0)

If /stream comes near /read (2.4) the link should reach the WiFi's 1.9
- 2.0; if it stays near 1.3, the cost is core 1 sharing with the
screen's interrupts, and the next try is the card on core 0 between
polls. A download now shows "sending <book>" and "N / M MB  R MB/s",
redrawn each second without waiting; at its end the rate and the time.

TIMED AGAIN (the owner 2026-12-16 18:25 - 18:57, build 16, the same
spot by the router): the same 797 MB book in 495.3 s = 1.61 MB/s by
the SHIELD's log (1.5 - 1.6 every 80 MB), 21 % faster than build 15.
Then, the book done:

    /64/stream   2.42, 2.42, 2.42 MB/s (27.76 s each)
    /64/read     2.43, 2.43, 2.43 MB/s (27.67 s each)

THE CARD IS NOT THE LIMIT, AND CORE 1 COSTS IT NOTHING: the read-ahead
on core 1, the screen's interrupts beside it, reads as fast as core 0.
The same time to 10 ms three times: the card runs at its clock's pace -
SPI at 25 MHz carries at most 3.1 MB/s; 2.42 is 78 % of it, the rest
the commands between reads.

THE SUM DOES NOT ADD UP: card 2.42 and WiFi 1.88 - 2.00 overlapping
fully would send at about 1.95; taking turns, at 1/(1/2.42 + 1/1.95) =
1.08. 1.61 is between - they overlap in part. Either core 0 finds the
ring empty at times (the WiFi waiting for the card) or the ring sits
full while the sending goes slower than from memory (the card waiting
for the WiFi). Delivery 17 counts both - how often and how long - and
prints them at a book's end (serial) and on the screen:

    ring: empty N times, S s (the WiFi waiting for the card); full N
    times, S s (the card waiting for the WiFi); card reading S s, R MB/s
    while reading

MANY EMPTY SECONDS: more read-ahead (a bigger ring - in PSRAM, where
there is room) or a faster card (SD high speed, 50 MHz). MANY FULL
SECONDS: the sending path - the copy into lwIP's buffers
(LWIP_NETIF_TX_SINGLE_PBUF), the window, the poll loop.

COUNTED (the owner 2026-12-16 20:03, build 17, the screen): the same
book 797 MB in 741 s = 1.13 MB/s (rssi -35; build 16's 1.61 was at -28
- placement, likely); card reading 364 s (2.2 MB/s while reading);
EMPTY 0.0 s, once; FULL 375.9 s, 18902 times. THE CARD WAITS FOR THE
SENDING HALF THE TIME; the WiFi never waits for the card. A bigger
read-ahead would change nothing.

WHY THE SENDING IS SLOWER THAN FROM MEMORY: the memory test (1.88 -
2.00) gives lwIP its pattern without TCP_WRITE_FLAG_COPY - lwIP points
at it, and the driver's TX_SINGLE_PBUF copies it once as it goes out.
The book was given WITH the copy flag: every byte copied into lwIP's
48 KB heap by tcp_write, then again by TX_SINGLE_PBUF from that same
heap - twice the copying, and a heap that runs short (tcp_write
failing until acknowledgements free it) - which fits 18902 short
waits. DELIVERY 19: the book sent from the card's buffers without the
copy (the link's /book and /N/card), each buffer given back to core 1
only once the reader has acknowledged all of it (card_stream_acked);
more than one buffer may be held at once (the ring's 128 KB against
TCP_SND_BUF's 23 KB); a reader that stops mid-book is aborted, not
closed, so lwIP sends nothing more from buffers the next book reads
into. MEMP_NUM_PBUF 32 (lwIP's default 16 - one is used per segment
written without the copy). The pump asks for a buffer only when lwIP
has room, so "empty" counts only the WiFi truly waiting. Checked on
the PC: card.c's own get / release / acked run through 114 MB of
random acknowledgements - every byte right when acknowledged, every
buffer given back. If it works the book should come near the memory
test's 1.9 - 2.0 at the same spot, and FULL should fall.

BUILD 19 (the owner 20:38): "That looks faster (without timing)";
20:42 "It looked faster at the start but apears to have slowed down
now" - and asked for a graph: "Nothing fancy just speed as time
progresses With max Y = fastest transfer rate and X = time"; 20:44
"Max speed may increase so the Y then needs recalculating". DELIVERY
20: THE SPEED GRAPH under the status lines, drawn during a link book
(each second, with the progress) and kept at its end until another
result: a column of the bytes acknowledged in each stretch of time,
up to 240 columns (when a long book fills them, pairs are merged and
each covers twice the time); every redraw scaled to the fastest column
so far ("max N.NN MB/s" over its left end - so a new fastest second
rescales the rest), the seconds over its right end; the rates printed
on the serial port at the end ("graph, MB/s each N s: ..."). The
Presto's 92 rows high, the ResTouch's 46 (its lines leave less room).
A book fetched in blocks would start a new graph at each block (none
of the readers downloads so today - the SHIELD takes the book whole).
DELIVERY 21 (the owner 20:46, "Maybe max + min values?"): the label
"max N.NN  min N.NN" - the slowest column with time in it.
SEEN (the owner 21:04, build 21 or 22): "the graph has the same values
for Max + Min - always = curent". The column width started at 0 and
nothing reset the graph before the first book since power-on: the
column was time / 0, which the RP2350 answers with 0, not a fault -
every second fell in column 0 (the average so far). A second book
would have drawn right. The PC check had called graph_reset() first,
hiding it. DELIVERY 23: the width starts at 1000 and the first sample
resets the graph; the PC check run again without the reset.
SEEN (the owner 21:07 - 21:08, build 22's /grab - it works): the book
stopped by him at 235 MB, and the screen still said "sending ..." - a
stopped or broken download never reached the screen. DELIVERY 24: the
link tells it (book_ended_early: the reader's close, or lwIP's error)
- "stopped at N / M MB", "R MB/s for S s", the waits and the graph
kept.

THE GRAPH SEEN (the owner 21:13 - 21:16, build 23, /grab mid-book):
seconds from 0.90 to 1.59 MB/s from the very start (no fast start), and
HOLES - whole seconds with nothing acknowledged (min 0.00). The first
at 17 s, the moment of his first /grab; others where he grabbed
nothing.

THE WHOLE BOOK (the owner 21:26, build 23, /grab at the end): 797 MB in
698 s = 1.20 MB/s, rssi -28 (the good spot); card reading 378 s; empty
0.0 s twice; full 318.3 s 17537 times; the graph (4 s columns by then)
FLAT FROM START TO END, bumpy between 0.58 and 1.43 - no slowing with
time; the one-second holes merged into dips. A steady ceiling near 1.2
with stalls on it.

BUILD 19'S "NO COPY" DID NOTHING (found 21:20): with
LWIP_NETIF_TX_SINGLE_PBUF 1, lwIP's tcp_write sets TCP_WRITE_FLAG_COPY
itself ("Always copy to try to create single pbufs for TX",
tcp_out.c) - the book was copied once, before and after 19, as the
memory test is; my "copied twice" and "a bigger window is now cheap"
were both wrong. What IS so: every unacknowledged byte of a book (up to
TCP_SND_BUF, 23 KB) and of a /grab (another 23 KB) sits in lwIP's 48 KB
heap - a grab can leave a book's packets with no heap, lost, and
resent only by lwIP's timer a second later: a hole. And the cyw43
driver does not need TX_SINGLE_PBUF - it copies each packet into its
own SPI buffer, pieces and all (cyw43_ll.c, pbuf_copy_partial).

WHAT A SEND IS (the owner 21:22 asked): packets of 1460 bytes
(TCP_MSS); at most 23360 bytes (16 packets, TCP_SND_BUF) out before
an acknowledgement - so at most 23 KB / the round trip: 2.3 MB/s at
10 ms, 1.2 at 20 ms (an Android reader delaying its acknowledgements).
The card's ring (4 x 32 KB, a circular buffer - the owner 21:24) is
lwIP's send buffer only when nothing copies.

DELIVERY 25 - TO SEE WHICH: the graph's columns coloured by what
happened in their time - MAGENTA lwIP short of memory (its TCP memerr or
heap err counts rose: lwIP's statistics on, TCP and heap only), RED a
resend (the pcb's nrtx, fast recovery or the timer's resend), BLUE the
reader's window under a segment (it took no more), amber nothing; a
hole drawn at least 2 rows high so its colour shows. The totals
"resent N shut N nomem N" on the screen (live, and at the end) and the
serial port; "empty S s  full S s" on one line. /grab GENTLE: at most
3 packets of it unacknowledged. THE TRIAL: CMakeLists.txt's option
SPEEDTEST_NO_COPY (off by default) - TX_SINGLE_PBUF 0, so tcp_write
without the copy flag really points into the ring (and the memory
test's pattern); the fourth line says "copy" or "no copy". Both built
side by side from the command line (notes/toolchain.md has the
commands).
DELIVERY 26 (the owner 21:28, "some columns may get overwritten due to
width of graph"): the Presto's graph is 224 pixels wide, not 240 - 16
of 240 columns were never drawn (index 14 the first), a hole among
them lost. SCREEN_GRAPH_MAX 224: one pixel a column on the Presto, two
on the ResTouch (448); and where columns ever share a pixel, it shows
the lowest of them in the weightiest colour (no memory, resent, shut,
nothing). Checked on the PC: 1:1, 2:1, 240 on 224 with a hole at 14,
10 stretched across - every hole shown.
DELIVERY 27 (the owner 21:32, "slow grab?"): 25's gentle /grab kept 3
packets unacknowledged - few, and odd: Windows acknowledges every
second packet, so each round's third waited for its delayed
acknowledgement (up to ~200 ms; about 40 rounds for 172 KB). Now 8
packets (12 KB): even, and beside a book's 23 KB still inside lwIP's
48 KB heap.

BUILD 19 COUNTED (the owner 20:50, the screen): 797 MB in 729 s = 1.15
MB/s, rssi -27; card reading 363 s; empty 0.0 s twice; full 364.1 s
15379 times. THE COPY WAS NOT THE CAUSE (1.13 -> 1.15): the sending
still runs at about 1.15 to the SHIELD, the card waiting half the time.
Build 16 sent the same book at 1.61 (18:25, rssi -28). Open, to tell
apart (asked of the owner 20:55): the WiFi busier in the evening (the
memory test /64/still now, the same spot), the SHIELD's side (/64/card
to the PC - the same path without the copy - against the book), or
something added in 17 (build 16 flashed again, the same book). "link
book N MB/s" and the progress line are AVERAGES over the book so far
(the owner 20:56 asked) - the graph (20) is the speed of each stretch.
Kept from 19 whatever the cause: lwIP no longer holds copies of what
is unacknowledged, so the send window (TCP_SND_BUF, 23 KB) can grow at
little cost - a slow-acknowledging reader is the classic limit of a
small one; the next try.

TONIGHT'S COMPARISON - THE FIRMWARE CLEARED, THE EVENING SUSPECTED (the
owner 2026-12-16 22:25 - 23:30, by the router, the memory test /64/MODE
from the PC, MB/s; build 11 rebuilt from git's build 5 and deliveries
06 - 11 - its speedtest_sram.uf2):

| Build, time | Runs | About |
|---|---|---|
| 28, 22:25 | still 1.33; /64/card 1.15 | - |
| 16, 22:40 | still 1.50, 1.62, 1.37 | 1.50 |
| 11, 23:05 | off 1.50 1.51 1.50, still 1.50 1.49 1.32, draw 1.45 1.24 1.47, half 1.45 1.44 1.36 | 1.44 |
| 11, 23:25, 2.4 GHz fixed at channel 1 | off 1.69 1.48 1.36, still 1.66 1.48 1.48, draw 1.51 1.46 1.51, half 1.40 1.50 | 1.50 |
| 11, ~12:00 the same day (4) | 1.80 - 2.00 | 1.9 |

- THE SAME FIRMWARE, A QUARTER SLOWER AT NIGHT: builds 11 and 16 alike
  tonight - 12 - 16 (the card's read-ahead, the link) cost nothing; the
  drop is outside the firmware. 28's one run (1.33) is within the
  scatter; 17 - 30 to be cleared the same way (the loop on the current
  build, back to back).
- THE SHIELD IS NOT THE LIMIT: card to the PC 1.15, card to the SHIELD
  1.11 (and the SHIELD is wired - 21:47).
- THE CARD PATH COSTS ABOUT 14 % (1.15 against 1.33 from memory, the
  same evening): the card waits for the sending half the time, and
  reads at 2.17 MB/s against 2.42 alone - the card's and the WiFi's
  transfers likely compete in the chip. Later.
- THE ROUTER (the owner 23:15 - 23:18): 2.4 GHz was "Smart" (automatic -
  it may move); on channel 1 then, set to 1 by hand. The PC's scan
  (23:11): on 2.4 GHz only two networks on channel 11 and a printer's
  on 6 - none on 1. Fixing the channel changed little (1.44 -> 1.50).
  Left: the house's own evening traffic on the router's 2.4 GHz, and
  noise that is not WiFi.
- THE TEST (the owner: "can't be tested until noon tomorrow"): build 11
  at noon, the same spot, the same loop; then the current build; then
  the no-copy build and a book. Back near 1.9 at noon: the evening.
- LESSON: compare builds back to back in one sitting - the hour moves
  the WiFi by a quarter.

THIS MORNING'S COMPARISON - 17 - 32 CLEARED (the owner 2026-12-17 09:28
- 10:10, the Presto by the router, the memory test /64/MODE from the PC
by the loop, three rounds each, MB/s, curl's; medians of the three, the
best in brackets):

| Build, time (rssi) | off | still | draw | half |
|---|---|---|---|---|
| 32, 09:28 - 09:37 (-28 to -36) | 1.61 (1.64) | 1.56 (1.57) | 1.34 (1.49) | 1.42 (1.50) |
| 11, ~09:46 - 09:57 (not seen) | 1.71 (1.79) | 1.74 (1.76) | 1.81 (1.84) | 1.76 (1.90) |
| 32, 10:02 - 10:10 (-27 to -30) | 1.67 (1.71) | 1.71 (1.88) | 1.66 (1.81) | 1.70 (1.73) |

- BUILDS 17 - 32 COST NOTHING THAT CAN BE MEASURED: 32's second run is
  11's within the scatter. 32's first run, 10 - 25 % under 11, was a
  slow spell - TWENTY MINUTES MOVED THE WIFI as much as a firmware
  might. Two runs of the current build round the old one (32, 11, 32)
  are what tell.
- Draw: 32 redraws about 880 pictures/s in draw and 850 in half (its
  log); its draw median 1.66 against 11's 1.81 is inside the scatter
  (32's best draw 1.81). Not chased.
- One run in 36 was bad (32's second off: 59.96 s, 1.12, rssi -27) -
  what the best of three is for.
- The morning against yesterday's noon: 11 about 1.75 now against 1.9
  then. The house's WiFi moves through the day; only runs in one
  sitting compare.
- Build 11 has no /log: its rssi is not seen (the same spot as 32's).
- So the evening's book at 1.11 - 1.20 against 16's 1.61 was the
  evening, not 17 - 28. Next: the no-copy build (10's delivery 25),
  the same way - round the current build.
- A /grab during the loop is turned away (one connection at a time on
  port 8000) - see 14.

THIS MORNING'S BOOKS (the owner 2026-12-17, build 32, the Presto by
the router, Order of the Phoenix - the 797 MB book - to the SHIELD;
/log):

| Start, screen | Book | Resends | Columns mostly | Memory beside it |
|---|---|---|---|---|
| 10:14, HALF (left from the loop) | 624 s, 1.34 MB/s | 38 | 1.3 - 1.55 | /64/still 1.73 (10:25) |
| 10:47, STILL (/1/still first) | 563 s, 1.49 MB/s | 5 | 1.45 - 1.65 | (the 1 MB runs say nothing) |

- THE SCREEN'S DRAWING LIKELY COST THE FIRST BOOK: in half, core 1
  draws a whole picture (850 a second) between every card read-ahead
  step (presto_screen.c's loop); the smooth stretches ran about a tenth
  lower, and it had far more resends. One run each. A book is timed
  in STILL from now on (/1/still before it).
- The card path against memory: 1.49 against 1.73, about 14 % - as
  last night (1.15 against 1.33). The ring: the card waiting for the
  WiFi 188 s of 563, the WiFi for the card 0.0 s - the card is never
  the limit; the sending is.
- AN ACCIDENT, KEPT (10:40 - 10:41:28): a /64/still started by mistake
  during a book and stopped by Ctrl-C ("dropped (lwIP error -14) after
  13869141 bytes") - for those 90 s lwIP was short of memory 8892
  times (the graph's first magenta, "m"), the book's columns down to
  0.0 - 0.2. Two sends copying into lwIP's one 48 KB heap (TX_SINGLE_
  PBUF, delivery 25's finding) run it dry: the no-copy build's case.

NOON - THE NO-COPY BUILD, FIRST HALF (the owner 2026-12-17 11:58 -
12:17, by the router, -29 to -34 dBm; build 37's code with
-DSPEEDTEST_NO_COPY=ON - the screen's fourth line "no copy"):

| | off | still | draw | half |
|---|---|---|---|---|
| No-copy loop, 12:09 - 12:17: median (best) | 1.60 (1.63) | 1.58 (1.59) | 1.56 (1.67) | 1.63 (1.72) |
| For reference only - build 32, 10:02 | 1.67 | 1.71 | 1.66 | 1.70 |

- A book (Order of the Phoenix from 21 MB - the reader's .part):
  777 MB in 600 s = 1.36 MB/s, resent 6, nomem 0, columns mostly
  1.25 - 1.55 - against build 32's 1.49 in still at 10:47.
- NO SIGN OF A GAIN: the loop about 5 % under 32's, the book 9 %;
  inside the scatter, and two hours apart - not a comparison. Build 38
  (with the copy) in the same spot is the other half; then no-copy
  once more if there is time.
- No magenta - but the copy's book this morning had none either (the
  heap ran dry only with two sends at once).
- In the same book, 11:58:28: the reader's background preparation
  asked a block of another book - held 5 s, then 503 (the case
  delivery 36 does not mend); the book itself not slowed.
- THE GRAPH'S MAX (the owner 12:10 - 12:12): "1.72 max at start ...
  now says 1.6" - a long book's columns merge in pairs, each the
  average of the two, so the tallest column falls as the book goes on.
  "So the max is not the max speed but the max graph - that sounds
  dumb". DELIVERY 38: "max" is the book's best stretch between two
  samples (about a second, 0.5 s at least - not the last, cut short),
  kept whole while the columns merge; the bars are drawn against it.
  /log: "max 1.72 - the best second; columns 0.87 - 1.48". "min" is
  still the lowest column (the owner 13:24: "Min is, arguably, less of
  a concern as it'll nearly always be 0" - left as it is; a book's last
  column, part-filled, is often it: 0.18 at 13:18). Checked on the PC (the graph's code with a
  made-up 600 s book, 1.72 for one second, 1.40 else): max 1.72 with
  4 s columns topping 1.48; the next book starts its own.

## 11. OTP - an optional enhancement for the very end (the owner 2026-12-16 17:12)

"leave OTP for the very end as an optional enhancement". The RP2350 has
8 KB of one-time-programmable memory: bits set once, never cleared;
pages that can be locked against reading by the code that follows.
Today the pairing tokens sit in a plain file on the card (10): whoever
has the card has them. Two designs, both assumed, neither decided:

- ONE KEY IN OTP, A SEALED FILE: a random device key written once into
  a locked OTP page at the first start; the card's file kept encrypted
  and authenticated with it (AES-GCM or HMAC + a stream cipher). Any
  number of pairings; the card alone is useless. Uses OTP once.
- THE TOKENS IN OTP: each pairing's token written into OTP rows, an
  "ended" bit set when it is unpaired. No file at all, but OTP is spent
  with each pairing - about 40 - 60 pairings in the space free, then no
  more, ever.

The first is the likely one (the owner: "The secret for encoding the
file is a good plan"). Writing OTP cannot be undone, so it is tried on
the owner's three spare non-WiFi Pico 2s first, never on the Presto or
the W boards until it is right.


## 12. The splash (delivery 17, the owner 2026-12-16 18:51)

"a startup splash screen - see the one we used for WebOS - that's OK
if re-done for this device". ReaderWebOS's (its tools/make_icons.py,
splash()) redrawn by tools/make_splash.py: the navy, "epubunum" cream
and "PicoPanel" amber, "You've seen the Film, now Watch the Book", a
shelf of books with one lit amber. The Presto's 240 x 240 (its picture,
shown 2 x 2), the title on two lines; the ResTouch's 480 x 320, on one.

IN FLASH, NOT PSRAM: a picture that never changes is copied once into
the screen's picture at the start; flash costs no RAM (the owner 18:49
asked whether PSRAM is used at all - it is not, in builds 12 - 17: both
of its sections are empty; it is the place for what is made while
running - covers out of the books, decoded pictures). Run-length codes
of a 128-colour palette: the Presto's 35 KB, the ResTouch's 64 KB. The
text was drawn on the PC with Inter (SIL Open Font Licence 1.1 - the
pictures may be shipped); the board holds the pixels only. Shown from
power-on until the WiFi is joined (or fails), then the status lines.

SEEN (the owner 19:22, build 17 on the Presto): "That looked very nice
on startup - possibly add some status - important if WiFi not found
when known. e.g. user has router problems". DELIVERY 18: a status line
under the shelf (the board's 8 x 8 font, the strap-line's colour,
centred, up to 30 characters): "starting", "joining the WiFi", then
after a failed try its reason and the try's number - "network not
found, try 3" (not seen at all: off, out of reach, 5 GHz only), "router
gave no address, try 2" (joined, no DHCP answer), "password refused",
"joining failed", "no answer from WiFi". DELIVERY 19 (the owner 20:25,
"'Connecting to WiFi' sounds better"; "They'll do" to the rest): Starting,
Connecting to WiFi, WiFi lost - reconnecting, Network not found, Router
gave no address, Password refused, Connection failed, No answer from
WiFi (each failed reason then ", try N"), WiFi chip refused, WiFi chip
did not start. It tries FOR AS LONG AS IT
TAKES (20 s a try, 3 s between; before, five tries then it stopped
for good), and while running a link down for 5 s brings the splash
back with "WiFi lost - joining again". The SDK's
cyw43_arch_wifi_connect_timeout_ms gives one timeout for "not found"
and "no address", so the link's states are watched directly (cyw43's
NONET, NOIP, BADAUTH, FAIL).


## 13. WiFi set by QR code at the first start (the owner 2026-12-16 19:00 - to do)

"One thing we want on start-up is setting the WiFi via QR code like we
do with Zero". Today the network's name and password are built into the
firmware (wifi.cmake). The Zero's way, as fpcBookManager's notes plan
it (notes/kickstarter.md 4; no code for it found there, 2026-12-16):
with no network known, the box makes its own hotspot (a password made
for each box); the panel shows the hotspot and a QR code that joins it
in one scan; the phone's captive portal lists the networks the box sees
and takes the password. On the Pico: the CYW43's access-point mode,
pico-examples' DHCP server (MIT) and DNS server (BSD 3-clause) for the portal, a QR
code of "WIFI:T:WPA;S:<name>;P:<password>;;" by fpcBookManager's own
panel/uPanelQr.pas written again in C; the network kept on the card
(sealed with the OTP key later - 11). Asked of the owner: where the
Zero's own is, to match it. THE TIME ZONE COMES WITH IT (the owner
22:17 - 22:19, "Phone setting it is a good plan"): the phone's browser
knows its zone - the setup page sends it with the network, stored as a
POSIX rule for clock.c (15). MADE IN DELIVERY 68 (32, below). Numbered before as 67 and 68 (67 went to the licenses; 19 went to the
sending without the copy, 20 - 29 to the graph, /grab, /log, /reset, a stopped book, 30 to the time, 31 to the session's handover, 34 to the morning's comparison, 35 to the watchdog, 36 to a book held for the stream, 37 to its first run, 38 to the graph's true max, 39 to the card watched and formatted, 40 to the format's first failure, 41 to its writes watched, 42 to the format mended and a card's own id, 43 to the card filled and checked, 44 to the dirty markers, 45 to 1024 books, 46 to the SQLite catalogue, 47 to the ResTouch's card, 48 to its card read between strips, 49 to the memory test gentle beside a book, 50 to the code review's handover, 51 to the review and its fixes, 52 to 51's first start, 53 to the hand-off of a download that keeps nothing, 54 to 51's first book, 55 to the pairings lost at the empty-file test, 56 to the panels' names and 503 with no card, 57 to the undated files, 58 to the handover written anew
and the graph's colours - 10, 14), the Presto first;
delivery 18's status line under the splash is where it will say what
to scan.

MORE THAN ONE NETWORK, AND SETUP WHEN NONE WORKS (the owner 19:24):
"This would also be useful when taking panel to a friends house. You
may end up with multiple WiFi options to check when connecting. There
should also be an otion to set up the WiFi if all fail - e.g. first
time at friends". So, assumed until he says otherwise:
- KNOWN NETWORKS, several (8, say), each added by the setup and kept
  (not built into the firmware any more). Where: on the card, or in
  the last sector of flash so a board with no card keeps them too - to
  choose; sealed with the OTP key later (11).
- AT THE START: a scan (cyw43_wifi_scan); the known networks seen tried
  strongest first, each with delivery 18's reasons under the splash.
- NONE SEEN, OR ALL OF THEM FAILED: the setup offered - the hotspot and
  its QR code on the screen, the portal on the phone; a network added
  there is kept with the others, so the next visit joins by itself.
  Meanwhile the known ones still looked for (the CYW43 can be a hotspot
  and join a network at once), so a router that was only restarting is
  joined without anyone touching it.
- SETUP ON DEMAND too: a touch on the splash (both screens have touch)
  - for a new network where a known one is also in reach.
- Forgetting a network: from the portal's page.

THE NEXT THING TO BE MADE (the owner 2026-12-18 23:53: "Actually Caprtive
portal phone setup seems like a good next step"; 23:55: "There should also
be a factory-reset endpoint that resets everything"; 23:57, what he can test
with: "iPad tablet and Google Pixel 10a phone (plus Mac, Windows, SteamOS,
Linux etc)"). The plan put to him then. The first two lines were assumed;
HIS ANSWER, 2026-12-19 00:23: "1 + 2 are correct":
- THE NETWORKS IN THE BOARD'S FLASH, not on the card: there with no card in,
  not lost by a format, the house's password not on a card anyone can take
  out. The price: a card moved to another panel does not bring its WiFi.
- A FACTORY RESET KEEPS THE BOOKS (/format is there for the card).
- WHEN: no network known, or none of the known ones joined; /setup on port
  8000 at any time (the tests need no lost network). By touch later - no
  touch is read on either panel yet.
- WHILE IT IS BEING MADE the network built in by wifi.cmake stays, as the
  last to be tried: a fault in the setup must not lock him out.
- THE HOTSPOT'S PASSWORD is made at random and is on the panel's screen
  alone (its QR code and, for a computer, in letters): a secret as a pairing
  code is - never logged, /grab refused meanwhile (code_on_screen). The
  house's WiFi password: never logged, never sent back by the page, nor
  shown by any endpoint.
- THE PAGE: the networks seen, strongest first, one typed by name (hidden),
  its password; the known ones, each to be forgotten; the panel's nick; the
  time zone, from the browser; the factory reset.
- WHAT HAPPENED IS SAID ON THE PANEL'S SCREEN, not only on the page: the
  chip has one radio, so joining the house's network may move the hotspot to
  that network's channel and the phone off it (to be seen).
- THE PRESTO FIRST; the Pico 2 W's 14 KB of C heap are what may not do.

/factory-reset: a code on the panel's screen, /factory-reset/NNNN with it
does it - as /format, and for its reason (port 8000 has no password). GONE:
the networks and the time zone in flash; on the card the settings file (id,
name, nick, pairings) and the catalogue (made again). KEPT: the books, the
firmware. The readers are told goodbye, the board restarts and is in the
setup as a new one is. Three things in it:
- The built-in network would be joined at once and the setup never seen:
  after a reset the setup comes first, the built-in one only when nobody
  has finished it in some minutes.
- NO CARD IN, NO RESET (409): the id and pairings are on it and would come
  back with it.
- A panel on no network has no endpoint to call: the same on the setup page.
A reader will list the old panel as away until it is taken off there (by
its design as read, not seen). ASK BEFORE THE FIRST REAL TRY: it erases the
pairings - the test written whole first (CLAUDE.md).

TO LOOK UP, NOT GUESSED AT (nothing below was checked this night but that
the SDK 2.3.1 has cyw43_arch_enable_ap_mode and cyw43_wifi_scan, and its
lwIP no DHCP server):
- pico-examples' access point example: its DHCP and DNS servers, and the
  licence in each file before it is copied in.
- Whether the CYW43 is a hotspot and joined at once in this driver, and what
  the hotspot's channel does then.
- What each device asks to find out whether it is behind a portal, and what
  answer opens the page: iPadOS and macOS, Android, Windows, NetworkManager
  (Linux, SteamOS). Android's "private DNS".
- Writing flash while core 1 feeds the Presto's screen (the SDK's
  flash_safe_execute), and which sector is free: the end of it, past the
  program, and whether a .uf2 leaves it be.
- The QR code's size: the string is some 60 bytes, so some 33 modules a
  side; with its white edge that is 5 pixels a module on the Presto's 240.
- The zone: a browser gives a name ("Europe/London"); clock.c takes a POSIX
  rule. A table, or the rule worked out by the page.

LOOKED UP 2026-12-19 00:23 - 00:35 (the sources read; nothing run):
- LICENSES: licenses/README.md. The QR code by Nayuki's C library (MIT), not
  uPanelQr.pas written again: its Reed-Solomon functions are Nayuki's step
  for step, with no credit in the file - fpcBookManager's to put right.
- HOTSPOT AND JOINING AT ONCE: yes - pico-examples' access_point_wifi_
  provisioning does it; the hotspot follows to the router's channel. Its
  code is not to be copied: it prints the WiFi's password, keeps it before
  it has worked, and puts it back in the page.
- FLASH: while it is written neither core can read flash or PSRAM, and core 1
  must stand still (flash_safe_execute, with core 1 ready for it) - the
  Presto's feed stops, so the screen goes off first. The last sector is left
  for the RP2350's E10 workaround; the two before it in turn, so a save cut
  short leaves the one before. Not looked at: whether a .uf2 leaves them be.
- THE PAGE OPENING BY ITSELF: each system asks for a known address by plain
  HTTP and opens the page when the answer is another than expected. Two
  reports, both of iPhones' iOS, not seen on his iPad: the page failing to
  open by itself on iOS 26, and nothing shown after joining by the camera's
  QR code (Apple's developer forum, 805035
  and 852321; the second not read whole). So, once a device has joined, the
  panel shows a SECOND QR CODE, to the page itself. Android's newer way
  (DHCP option 114) wants a real HTTPS certificate: the old way is used.

/factory-reset'S END (the owner 00:23): "a Resetting message with a 5
seconds countdown then a blank screen" - then the flash is written and the
board restarts.

TWO PANELS IN SETUP AT ONCE (the owner 00:29, 00:30: "the QR code defines
which to look at"): two networks, each QR code with its own name and
password; both at 192.168.4.1, but a phone is on one at a time. So:
- the hotspot's name from the BOARD's own id, not the card's (copies of one
  card share an id: one name with two passwords);
- the second QR code carries the panel's tag: read by a phone still on the
  other panel, the page says so;
- the page says which panel it is, and is never kept by the browser;
- other panels' hotspots are left out of the networks listed.

## 14. /grab and /log - debugging from the PC (delivery 22, the owner 2026-12-16 20:54)

"Create a /grab endpoint. That way we'll get a proper image of the
screen rather than me messing about with camera. Also will be handy
for getting logs then we get to needing those so do a /log as well
(nothing there yet - for later)". On the test port (8000):

    curl.exe -s -o screen.bmp http://PRESTO:8000/grab    the screen, a BMP
    curl.exe -s http://PRESTO:8000/log                   the log (none yet)

/grab also opens in a browser. The picture as the board holds it: the
Presto's 240 x 240 (shown 2 x 2 on its panel - the file is the
picture, not the panel), the ResTouch's 480 x 320 - its panel keeps its
picture and cannot be read back (its shift registers only write), so
its rows are drawn again from what it was last asked to show. 24-bit
BMP, the top row first, each row made as it is sent (172 KB for the
Presto; no copy of the picture kept - there is no room for one). A
picture redrawn while it is read can come half old, half new (each
second during a book) - grab again. Checked on the PC: start_grab and
pump_grab taken out of main.c, the Presto's splash given as the
screen - the BMP opens, the same pixels (and caught a header 2 bytes
too long for its buffer, fixed before delivery).
/log answers "no log kept yet" - the place for a ring of the serial
port's lines when they are needed.

DELIVERY 28 - /log KEPT (the owner 21:40: "I have to walk into another
room every time to stick it by the router. That's why grab was such a
good idea (same for log when needed)"; "Yep"): every line printed goes
to the USB serial port AND into an 8 KB ring in SRAM (a stdio driver of
our own beside USB's - the SDK's stdio_set_driver_enabled); /log gives
the ring's last 8 KB from the start of a whole line, the newest last,
sent as gently as /grab. A book's end prints its waits, the seen
totals and the graph's every column ("12.3r" = resent in that column):

    curl.exe -s http://PRESTO:8000/log

Lines printed while /log is sent wait for the next /log. Checked on the
PC: before the ring wraps, all of it; after 32 KB of lines, the last
8160 bytes - whole lines, ending with the newest.

AFTER A TIMING LOOP (2026-12-17 09:35 - 09:44): port 8000 answers one
connection at a time, so a /grab while a timing runs is reset - with
-s curl says nothing and leaves an old screen.bmp as it was (last
night's picture taken for this morning's). And the loop ends in half,
so the screen is still being redrawn (the test pattern) - a grab then
is garbled. After the loop, one small timing puts the screen back to
still with the result on it, then the grab - -f and no -s, a new name
each time, so a refusal shows and nothing old is mistaken:

    curl.exe -s -o NUL http://PRESTO:8000/1/still
    curl.exe -f -o "screen-$(Get-Date -f HHmmss).bmp" http://PRESTO:8000/grab

Seen on the Presto (09:44): the status screen with "1 MB 1.75 MB/s".
A 1 MB timing is too short to mean anything (TCP not up to speed).

DELIVERY 29 - /reset (the owner 22:05: "a /reset endpoint would be
useful as well to reboot the thing when needed rather than having to go
pull plug + put back in"):

    curl.exe -s http://PRESTO:8000/reset

answered, then 0.3 s later the watchdog restarts the board, from the
main loop - between card writes, never during one. THE LOG SURVIVES IT:
the ring and its count live in .uninitialized_data (the SDK's
__uninitialized_ram - start-up zeroes .bss, not that), checked by a
mark; kept when the watchdog caused the restart, emptied after a power
cut. The first line after a start says which: "---- started ----" or
"---- restarted by the watchdog (/reset) - the lines above kept ----".
Anyone on the network can ask /reset (the test port has no pairing -
a spike's; not for the product).

THE SHIELD IS WIRED (the owner 21:43 - 21:47) - so a book is one WiFi
hop, as the memory test to the PC; the "two hops" explanation (21:42)
was wrong. FOR A FAQ all the same (the owner 21:43: most users are on
WiFi): "Downloads are fastest with the reader or the panel wired to the
router; with both on WiFi every byte crosses the air twice."

THE COLOURS SEEN (the owner 21:51 - 21:56, build 27, /grab): one book
- one red column (resent 1), no blue, no magenta, the other dips
AMBER: below what TCP sees (the radio's own retries and rate changes),
or the main loop pausing - the next thing to measure. A /64 test run
by accident beside the book: red columns, "resent 5" - two transfers
at once lose packets for real; still no shortage of memory (nomem 0)
and no shut window; the gentle /grab made no hole.


## 15. The time (delivery 30, the owner 2026-12-16 22:12 - 22:19)

"What are we doing about time? A N[T]P lookup would be useful ... it
also applies to server" - "NTP can go in ASAP". Until 30 the board knew
only its seconds since power-on.

- lwIP's SNTP client (the SDK's pico_lwip_sntp): pool.ntp.org by DNS,
  asked at once after the WiFi is joined, then every hour; the answer
  to speedtest_time_set (main.c) - printed the first time ("time:
  2026-12-16 22:16:05 GMT (NTP, pool.ntp.org)") and when it moved.
- clock.c keeps UTC as an offset from the board's microsecond count
  (never wraps); the local time from a POSIX zone rule - the UK's,
  "GMT0BST,M3.5.0/1,M10.5.0", until one is set (the phone's, at the
  WiFi setup - 13). Checked on the PC against Python's zone database,
  every half hour of 2025 - 2028: London, Berlin, New York, Sydney
  (summer time over New Year) and Kolkata (+5:30) - none wrong.
- /log's lines begin with the local time ("22:16:05 ..."), or the
  seconds since power-on before NTP has answered ("+12.3 ..."); the
  screen's top line ends with "22:16", drawn again each minute while
  nothing else draws it.
- SEEN (the owner 23:37, build 30's /grab): NTP answered - "23:3" on
  the top line, at 23:37 - but its last digit cut: the line was 30
  characters and 29 fit (240 less 8 of margin, 8 a character; screen.h
  said 30). DELIVERY 32: the time at the right end of 29 (SCREEN_FIT),
  "speedtest PicoPanel 32  23:37"; the other lines cut at 29 too
  ("sending <book>" had lost its 30th).
- Not used yet for anything that acts on the time (parental controls:
  "it needs some thought" - notes/handoff-fpcBookManager.md 3).


## 16. A crash, a hang, a reader gone (delivery 35, the owner 2026-12-17 10:49 - 11:13)

WHAT HAPPENED (the owner, /log, build 32):
- "PicoPanel doesn't respond to a Cancel properly": a Cancel on the
  SHIELD, then the same book asked again at once - "another book is
  being sent" (the panel's 503: link.c's do_book, the card's one
  stream busy). The /log (10:41 - 10:43): the panel DID see the Cancel
  ("stopped by the reader after 125002280 of 836614532 bytes" at
  10:41:48); then the reader read pieces of the book (10:42:02 - 08:
  its end, 512 KB blocks) and at 10:42:18 began a send FROM 68549920
  to the end, which ran until the owner's /reset at 10:43:38. A 503 at
  that time was that send in the way.
- A clean run (11:02 - 11:03): the book started 11:02:27, Cancel,
  "stopped by the reader" at 11:02:57, the book asked again 11:03:08 -
  taken. So: AFTER A CANCEL THE PANEL LETS GO; asked again at once,
  before the reader's own close has come, it is refused.
- Then THE READER DOWNLOADED WITHOUT SHOWING IT: the 11:03:08 send ran
  (no end line), and the SHIELD showed no Download for the book - it
  was in the reader's downloading list (epubunum's uStreamBook.pas:
  "it is being downloaded already"). The 10:42:18 send from 68.5 MB
  was likely the same - a fetch of the reader's own, out of sight.
  For epubunum's session: notes/handoff-epubunum.md.
- The owner reloaded the reader mid-book (about 11:07). After that THE
  PRESTO WAS GONE: /log not answered on port 8000, ping "Destination
  host unreachable" from the PC (no answer on the WiFi at all), the
  screen BLACK - the panel's feed stopped too, so core 1 had stopped,
  not only core 0. A power cut brought it back - and took the log.
  What crashed or hung is NOT KNOWN.

WHAT WAS FOUND IN THE CODE (here, not on the board):
- The vendored card library's crash.c (lib/no-OS-FatFS-SD-SDIO-SPI-
  RPi-Pico) defines isr_hardfault: it notes the crash in its own SRAM
  record (never read - its crash_handler_init is not called) and then
  executes a breakpoint. With no debugger, a breakpoint in the
  HardFault handler LOCKS THE CORE UP - no restart, ever. So on the
  Presto any crash (a fault, a panic, a failed assert - all end in a
  HardFault) was a dead board with nothing said. A crash of core 1's in
  the card read would also hang core 0 the next time it stops a stream
  (card_stream_stop waits for core 1's read to end). Fits what was
  seen; not proved.
- Nothing gave up on a silent reader: lwIP has no time limit on a
  connection whose other end stops acknowledging (a phone reloaded,
  asleep, out of reach) - the link's send held the card's one stream,
  and port 8000's one connection could be held the same way.

DELIVERY 35 - WHAT CHANGED:
- A CRASH RESTARTS THE BOARD (main.c's crash_isr, put into the vector
  table in SRAM over the library's at the start - the vendored code not
  touched): where it was (the core, pc, lr, the CFSR's cause bits) into
  the watchdog's scratch registers 0 - 3, then a watchdog restart.
- THE WATCHDOG (8 s): fed by core 0's main loop and its WiFi-joining
  loops - only while core 1 goes round its loop (a count core 0 looks
  at; an idle core 1 woken each 100 ms so it counts). Core 1 still for
  3 s, or the main loop stopped for 8 s: the board restarts.
- BOTH KEEP THE LOG (a watchdog restart, as /reset), and the first line
  after says why:
      ---- restarted by /reset - the lines above kept ----
      ---- restarted after A CRASH on core 1: pc 0x..., lr 0x..., cfsr 0x... (core 0 at ..., core 1 at ...) - the lines above kept ----
      ---- restarted by the watchdog: CORE 1 STOPPED at reading the card (core 0 at ...) - ...
      ---- restarted by the watchdog: THE MAIN LOOP STOPPED at lwIP (the answers) (core 1 at ...) - ...
  "at": where each core was, kept in SRAM a restart leaves alone -
  core 0: starting, lwIP (the answers - the link's and port 8000's run
  in there), the clock, the WiFi check, a card read, the link's round,
  /N/card's pump, giving up a connection; core 1: starting, an ask,
  reading the card, drawing, waiting. A pc is looked up in the build's
  speedtest.elf.map (or arm-none-eabi-addr2line -e speedtest.elf
  0x...) - keep the build that crashed.
- GIVEN UP AFTER 30 S: a link connection with nothing come in or
  acknowledged for 30 s is aborted and the card's stream freed - a book
  ends with "link: <book> given up - nothing acknowledged for 30 s after
  N of M bytes" and the screen's "stopped at"; port 8000's one
  connection the same ("port 8000: nothing came or was acknowledged for
  30 s - given up after N bytes"), unless it is waiting on the board (a
  card read, a pairing - nothing unacknowledged).
- REFUSALS SAID: "link: refused 503 (another book is being sent - try
  again): GET /book from <reader>", and for a book asked while the
  stream is busy, what holds it: "link: busy sending <book> to
  <address>: N of M bytes acknowledged, the last T ms ago". Never the
  request's query (a link-1 token can be in it - checked on the PC: the
  path only).
- A start that cannot go on after the watchdog has begun ("WiFi chip
  did not start", "port 8000 could not be taken") now restarts every
  8 s, the log kept, rather than sitting still.

TO SEE ON THE BOARD: a book, then the reader reloaded mid-book - the
board restarts by itself or carries on, and /log says which and where;
a Cancel and an at-once retry - the 503 now in the log with what held
the stream; a reader switched off mid-book - "given up" 30 s later.

BUILD 35 ON THE PRESTO (the owner 2026-12-17 11:34 - 11:39, AT THE DESK
- a test of what happens, not a timing: -67 dBm, blocks at 0.5 - 0.7
MB/s; the panel's /log and the SHIELD's debug log side by side, the
SHIELD's clock about 2 s behind the panel's):
- 11:35:50 the reader resumed Order of the Phoenix from its .part (from
  165791760); at 11:36:13 "stopped by the reader after 10345560 bytes" -
  the reader closed (its log begins anew at 11:37:05). THE CASE THAT
  KILLED BUILD 32 THIS MORNING; build 35 said so and carried on. Once -
  not proof that the crash is gone.
- THE REFUSAL EXPLAINED: the reader, started again, began preparing
  Half-Blood Prince in the background ("prep: preparing ...",
  11:37:21.443 - 512 KB block reads from the panel), and 0.1 s later
  the owner's Download of Order of the Phoenix asked from 176137320
  (its .part). The panel: "busy sending Half-Blood_Prince.epub to
  <the SHIELD>: 24820 of 333972 bytes acknowledged, the last 55 ms
  ago" - "refused 503". The SHIELD: "Not downloaded - another book is
  being sent - try again", and it did not try again; the blocks went
  on until 11:37:39, then the panel had nothing to do ("Panel is doing
  nothing"). THE PANEL'S ONE STREAM AGAINST THE READER'S OWN READING -
  the block in the way had half a second left.

DELIVERY 36 - A BOOK HELD FOR THE STREAM: a /book asked while the
card's stream is busy is no longer refused at once - its query is
kept, and link_poll sends it as soon as the stream is free ("link: the
card's stream free after N ms held - the book asked is sent"), or
answers the 503 after 5 s ("link: held 5 s - the card's stream still
busy"). A download pressed during the reader's block reads now waits
for the block (under a second) and goes. THE OTHER WAY ROUND IS NOT
MENDED: block reads during a long download are each held 5 s and then
refused - two streams from the card at once (two files, core 1 reading
for both) would be the change, larger. The reader retrying a 503 is
asked of epubunum (notes/handoff-epubunum.md).

BUILD 36 ON THE PRESTO (the owner 2026-12-17 11:46 - 11:48, the desk,
-64 dBm; both logs, the SHIELD's clock 1 - 2 s behind):
- 11:47:10 the Download (Order of the Phoenix, from its .part at
  176137320) began; at once the reader's background preparation asked
  a block of Philosopher's Stone - "held up to 5 s", the line naming
  the download in the way.
- The owner pressed Cancel (SHIELD 11:47:12.8); the panel: "stopped by
  the reader after 4740620 bytes" at 11:47:14, then "the card's stream
  free after 4593 ms held - the book asked is sent", and the blocks
  went on. THE HOLD WORKED - with 0.4 s to spare: without the Cancel,
  that block would have been refused at 5 s (the case not mended).
- THE READER TOOK 60 S TO FINISH ITS CANCEL: "not downloaded -
  cancelled (the fetching stopped 60.1 s after Cancel)" at 11:48:12.9,
  though the panel had closed its side about a second after the Cancel
  (aborted - the book not all acknowledged, delivery 19). For that
  minute the book had no Download in the reader's menu (the owner's
  photo at 11:48:11: "Cover of this book" alone) - THE "NO DOWNLOAD
  OPTION" OF THIS MORNING: the reader's downloading list, held until
  its fetching ends. For epubunum: notes/handoff-epubunum.md 4.

NOON'S NO-COPY COMPARISON, FINISHED (the owner 2026-12-17, by the
router; the loop's medians, MB/s; the 797 MB book in still):

| Build, time | off | still | draw | half | Book |
|---|---|---|---|---|---|
| no copy (37), 12:09 | 1.60 | 1.58 | 1.56 | 1.63 | 1.36 (resent 6) |
| COPY (38), 12:54 - 13:18 | 1.74 | 1.92 | 1.63 | 1.76 | 1.51 (resent 20; peak 2.02) |
| no copy (37), 13:23 - 13:42 | 1.74 | 1.83 | 1.56 | 1.60 | 1.39 (resent 8) |

- NO COPY GAINS NOTHING: its two books (1.36, 1.39) lie either side of
  the copy's 1.51 - not the hour. The copy stays (LWIP_NETIF_TX_SINGLE_
  PBUF 1, as since delivery 01); SPEEDTEST_NO_COPY and the bigger send
  window built on it are DROPPED (the option left in CMakeLists.txt,
  unused). Why no copy would cost is not known - not chased.
- Build 38's book peaked at 2.02 MB/s for a second (the new max), its
  columns at 1.81; the card waited for the WiFi 174 s of 552. The limit
  is the WiFi between the Presto and the router.


## 17. Streaming first; the card watched and formatted (delivery 39, the owner 2026-12-17 13:36 - 13:44)

THE DIRECTION (the owner 13:36): "Download/Upload is not the main focus
of the PicoPanel - streaming is. To get media on the thing the
recommended method will be to copy them to the SD. File transfer is a
fallback method." So:
- What to measure from now: a streamed block's time (the reader's
  512 KB blocks - /log has each: 0.3 - 0.5 s by the router today, 0.5 -
  1.0 s at the desk), and two block streams at once (the reader reading
  one book while preparing another) - not a book's MB/s.
- The card's one stream (delivery 36's hold) matters for streaming more
  than for downloads.
- The card comes and goes (books copied on a computer): watched, not
  read once at power-on.

"We should have the ability to detect non-Fat32 media being inserted
and have the ability to format the card as Fat32 as this is something
that Windows will not offer on larger cards" (the owner's point: no
FAT32 from Windows's own format over 32 GB). CLAUDE.md's NO EXFAT rule already said the
firmware "may offer to format it FAT32 (asked first - it erases the
card)". The owner's test cards (13:44): two 128 GB, both exFAT; one can
be made NTFS.

DELIVERY 39:
- THE SLOT WATCHED every 3 s (card.c's card_watch, from the main loop;
  never while core 1 streams, a file is open or /N/card reads). The
  Presto has no card-detect line: the driver's own test (sd_test_com -
  "call periodically to check for presence of SD card" - quick when the
  slot is empty: MISO pulled up, no answer), and while mounted the
  volume's boot sector read again - a read failing, or another serial
  number (a card swapped between two looks), is the card taken out.
  "card: taken out", "card: put in" and the card's lines (its size, its
  books) in /log; "card: <what>" on the screen.
- WHAT IS ON A CARD FatFs does not mount: its first sector and the first
  partition's named - "exFAT - not read", "NTFS - not read", "GPT - not
  read", "Linux - not read", "blank - no file system", "FAT32 - damaged",
  "partition type 0xNN - not read", "unreadable"; then left alone until
  it is taken out. Checked on the PC with made-up sectors for each (the
  exFAT one as Windows makes it: an MBR, partition type 0x07, "EXFAT   "
  in its boot sector).
- A CARD PUT IN LATER is mounted and its books listed - no restart; the
  link, which needs the card (its id and pairings), starts then if
  there was none at power-on; a card swapped or formatted gets the id
  and pairings from memory written to it (link_card_changed) - the
  readers stay paired.
- /FORMAT on port 8000: a 4-digit code on the panel's screen ("FORMAT?
  code NNNN" - never logged, as a pairing code); /format/NNNN within
  60 s (one try) erases the card: one MBR partition, FAT32, two FATs,
  32 KB clusters from 8 GB up (FatFs's own choice below - too few
  clusters for FAT32 otherwise); then mounted ("card: formatted FAT32 in
  N s"). The watchdog is off while it formats (core 0 is in FatFs's
  f_mkfs throughout - longer than 8 s on a large card) and the WiFi is
  not served: port 8000 answers again after. Only someone who sees the
  panel can erase a card; the touch screen will take this over.

    curl.exe http://192.168.1.120:8000/format
    curl.exe http://192.168.1.120:8000/format/NNNN

- NOT SEEN: all of it on the board - the slot test on the Presto's
  socket, a card taken out mid-stream (core 1's read fails, the book
  ends "early on the card", then the watch finds it gone), the format's
  time on a 128 GB card, Windows reading the result.

BUILD 39 ON THE PRESTO (the owner 2026-12-17 14:39 - 14:44, at the
desk, -66 dBm) - a 128 GB card formatted by his Steam Deck:
- "card: GPT - not read - it can be made FAT32 by /format (erases it)"
  at power-on - THE NAMING SEEN ON A REAL CARD (the Deck lays its card
  out with GPT; ext4 inside, not looked at). The link waited ("no card
  - its id and pairings are kept there").
- /format: the code on the screen, /format/NNNN taken (14:43:41) - then
  "card: format failed (FatFs 1)" at 14:43:56: FR_DISK_ERR, the card
  refused a read or a write, 15 s in. FatFs's f_mkfs writes the two
  FATs (some 31 MB on 128 GB) in 32 KB pieces, then the boot sectors,
  then the MBR; 15 s at the SPI's 2 - 3 MB/s is most of the FATs, so
  likely a write near their end or after - not known, because:
- THE DRIVER'S OWN MESSAGES WERE THROWN AWAY: built without USE_PRINTF,
  the vendored driver hands its error messages ("Block Write not
  accepted. Response token ...", "Timeout waiting for card", ...) to
  put_out_error_message, whose own version (weak) does nothing.

DELIVERY 40:
- card.c gives put_out_error_message and put_out_info_message bodies:
  the driver's messages go to the serial port and /log as "card driver:
  ..." - for the format and for anything else the card refuses.
- While formatting, the driver waits up to 10 s for a busy card after a
  block (sd_timeouts.sd_command, its own 2 s otherwise - a weak global
  of the vendored code's, set and put back; the watchdog is off then
  anyway); a failed format is tried once more; and the first sector is
  read after a failure ("the first partition's type is 0x.." - 0x0c
  when FatFs got as far as the MBR).
- Seen here: built, no warnings; the map has our put_out_error_message
  (strong) and the driver's sd_timeouts in SRAM. Not seen on the board.

THE EXFAT CARD, BUILD 39 (14:47 - 14:48): "card: exFAT - not read"
- named right (Windows's layout: MBR, type 0x07). /format: failed after
17 s, FatFs 1. After it the card read "partition type 0x07 - not read":
the MBR not yet rewritten (FatFs writes it last), the old exFAT boot
sector gone - zeroed by the FAT fill. So the format got well into the
FATs and stopped there.

BUILD 40 (14:51 - 14:52), the same card: try 1 failed after 22.8 s,
try 2 after another 22.9 s - FatFs 1 both, and NO "card driver:" line
(the failure took a path that only says DBG_PRINTF, compiled out). The
type still 0x07 after. THE ARITHMETIC: 15 - 17 s with the driver's 2 s
wait (build 39), 22.8 s with 10 s (build 40) - take the wait away and
it is ABOUT 13 S OF WRITING EVERY TIME, then a card that does not come
back within even 10 s: stuck, not slow.

THE SUSPECT (read in the driver here): the SPI driver keeps one
multi-block write (CMD25) open while writes run on ("postpone stopping
transmission until it is clear that the next operation is not a
continuation" - ongoing_mlt_blk_wrt), and f_mkfs zeroes the two FATs
in one contiguous run - some 31 MB, one open CMD25 on a 128 GB card.
Not proved.

DELIVERY 41 - THE FORMAT'S WRITES WATCHED: while formatting,
card.write_blocks (the driver's function pointer, in our card struct -
the vendored code not touched) is format_write: the driver's write, then
every 1 MB the driver's own sync, which closes the run (try 1), or after
every write (try 2); each write timed; "card: format - N MB written,
T s, the slowest write M ms" each 8 MB; a refused write said with the
driver's error ("no response", "write not accepted", ...), its sector,
how much was written and how long. If try 1 goes through, the long run
was the cause.

BUILD 41 (the owner 15:01 - 15:02, the same card): try 1 (the run
closed every 1 MB) - 8, 16, 24 MB at 3.5, 6.9, 10.4 s, the slowest
write 16 ms, NO WRITE REFUSED, then "failed after 22.9 s (FatFs 1)";
try 2 (closed after every write) - "formatted FAT32 in 37.9 s" (the
try itself about 15 s), "122070 MB, FAT32", 0 books; Windows not yet
asked. FOUND, in the code here: after the FATs f_mkfs's create_
partition asks the card's size (GET_SECTOR_COUNT); the driver answers
with a CMD9 (sd_spi_sectors) WITHOUT closing an open multi-block write
first - its reads and writes do close one - so the card does not
answer, the size is 0, a disk error. The "13 s" of the earlier builds
was the whole FAT fill (31 MB at about 2.3 MB/s); they failed at the
very end, not stuck. The 10 s wait of delivery 40 only made each
failure 8 s longer.

AND THE ID (the same log): no usable card at power-on, so the link
started on the formatted card - none there, "a new id made" (another
BookManager to readers). Delivery 39's link_card_changed then WROTE THE
ID IN MEMORY TO ANY CARD put in: the original card put back while
running would have lost its id and pairings (the SHIELD unpaired).
(Power off, swap, power on was always safe: the id is read at start.)

DELIVERY 42:
- The format closes the run after every write, always (two tries kept,
  the writes still watched and said).
- link_card_changed: a card with its own settings file brings its id
  and pairings ("link: the card's own id and pairings taken - id ...,
  N pairings"; the sessions proved to another id dropped); a card with
  none (new, formatted) gets those in memory ("the card has no id -
  id ... written to it").

BUILD 43 ON THE PRESTO (the owner 15:24 - 15:42; the formatted card in
at power-on): THE SWAPS WORK - the 7-book card put in while running,
"card: put in", 7 books, "the card's own id and pairings taken - id
b0598a59-..., 1 pairing" (the SHIELD's, back); taken out, a card that
answered but would not start ("card driver: Timeout waiting for card",
"Failed to initialize card", FatFs 3 - half in, or waking) and was not
tried again until put in again; the Steam Deck card - "GPT - not read",
/format - 8, 16, 24 MB at 4.1, 8.2, 12.5 s, "formatted FAT32 in 15.5
s" in one try, "the card has no id - id b0598a59-... and 1 pairing
written to it" (meant: a fresh card takes the panel's id).
- WINDOWS (the owner 15:38 - 15:42): "Do you want to scan and fix SDXC
  Card (F:)?" at once; "Continue without scanning" - picopanel-link.txt
  there; fsutil dirty query: "Volume - F: is Dirty"; chkdsk F: (read
  only) - "found no problems", 32 KB clusters, 3,905,284 of them, 1
  hidden file and 3 files (Windows's own System Volume Information,
  written after Continue, likely). FatFs never sets the dirty markers -
  its f_mkfs writes FAT[1] 0xFFFFFFFF and the boot sector's byte 0x41 0
  (both clean, read in ff.c) - and Windows marks a FAT volume dirty
  while it is mounted and writing, clean again at Eject: so "dirty"
  after Continue proves nothing; the prompt at insertion suggests it
  came dirty. Not known.
- The pairing's token was pasted into the chat (15:40) - the owner was
  asked to pair the SHIELD again (the newest token replaces the old).

DELIVERY 44:
- At every mount the dirty markers are read (never changed) and said:
  "card: FAT32 marked clean", or "card: marked DIRTY (FAT[1] 0x...,
  boot sector flags 0x..) - not ejected cleanly from a computer?". The
  test: /format, the line after it, then Windows.
- A card that answers but will not start is tried 3 times (each 3 s,
  set up from the start), then "it answers but will not start - take
  it out and put it in again" and left until it is taken out.
- On the PC: Eject the card before taking it out - Windows leaves it
  dirty otherwise.

THE PANEL'S CARD ON THE PC (the owner 15:52 - 15:59): Ejected in
Windows; then 72 GB of books copied onto the card the panel formatted
- "No point formatting cards if you can't write to them afterwards".
"There will be > 64 - size alone tells you that": the panel listed 64
books at most (CARD_BOOKS_MAX), the rest dropped without a word; and
the link's /books answer was made in one piece of the C heap (some 40
KB free - about 160 books).

DELIVERY 45 - 1024 BOOKS:
- The list (card.c's books, about 240 bytes a book) moved to PSRAM -
  section .psram_uninitialised.books, set up by the SDK at start
  (hardware_psram is linked); 1024 books, 240 KB there; SRAM 15 KB
  lighter. Seldom read (a scan, /books, a book asked), so PSRAM's
  slower reads do not matter. "MORE ON THE CARD than the list takes"
  said when 1024 is passed. Without PSRAM: no books listed, said.
- /books sent a book at a time: its length counted first (each entry
  made and measured), then the header and the start, then the entries
  as lwIP has room (pump_list, from pump; on_sent brings it back), then
  the end. Checked on the PC (link.c's text code and book_entry, 250
  books with quotes, a backslash, a tab and accents): 48153 bytes said,
  48153 written, the JSON parses, every name as it was.
- Not changed: books three folders deep at most; a path of 200 bytes at
  most.

TO TRY (the owner's spare cards): power on with no card (the link waits
for one); put in the exFAT card ("card: exFAT - not read"); /format and
the code (time it); the card in Windows (FAT32, ~119 GB free); books
copied on, the card back in the Presto while it runs - listed, the
SHIELD still paired. The NTFS card: "NTFS - not read".


## 18. The card filled and checked (delivery 43, the owner 2026-12-17 15:16)

"I would like to write the blank card with a max capacity file with
some known semi-random content. It will be OK to repeat the data as
long as the pattern would ensure that byte read was correct - an
example of this failing would be writing 8192 bytes as if a fake card
read a sector that didn't actually exist it could return the correct
data - this must not be allowed. I don't have fake cards - I'm just
laying the ground rules for the test. I'll need a simple little
command-line Windows app to verify the written data. Pick your
language." (An SD adapter whose lock tab stays put was found - 15:16.)

THE FILES: FAT32 takes a file of 4 GB less one at most, so not one
file - FILL0000.BIN, FILL0001.BIN, ... 2 GB each (FILL_FILE_BYTES), the
last cut where the card is full; FILL.TXT beside them: the run's seed,
the file size, and "complete <bytes>" at the end.

EVERY 512-BYTE BLOCK ITS OWN (spike/speedtest_c/fill_pattern.h - the
one definition, the firmware and the checker both include it):
"PPFILL01", the seed, the block's number from the fill's start, its
file's number, then 480 bytes of splitmix64 started from the seed and
the block's number. A block from another place on the card (a fake
card's wrap), an unwritten one (0x00, 0xFF), one of another run, or a
damaged one cannot pass - each is named as such.

ON THE PRESTO - /fill (port 8000): begins (a new seed, FILL.TXT) or
resumes a fill begun before (the seed from FILL.TXT, from the last
file's end, cut to whole blocks); one 32 KB write each time round the
main loop - the WiFi, /log and the watchdog go on; "fill: N of M GB,
R MB/s, about H h left" each GB in /log, "fill 12.3/119 GB 2.10MB/s" on
the screen; f_sync each 256 MB (the sizes kept for a resume). /fill/
stop stops it. The card is not read for books meanwhile (the link:
503 "the card is being filled for a test"; card_stream_busy() says so
to the rest). At about 2.3 MB/s (the format's own writes, 17), 119 GB
is some 15 hours. Ends "fill: COMPLETE - check it on the PC".

ON WINDOWS - tools/verify_fill.c, C (the owner: "Pick your language" -
C, built here into a ready verify_fill.exe by MinGW-w64, no compiler
needed on the PC; any C compiler builds the source):

    verify_fill E:\            every block of the fill on drive E
    verify_fill E:\ 4          the first 4 GB only

It reads FILL.TXT (or the first block, when that is gone), every file
and every block; a bad block is told with its file, place and what it
holds instead ("holds BLOCK 4106's data (file 2) - ... A FAKE CARD
WRAPS like this", "all 0x00 - never written", "a block of ANOTHER FILL",
"its own header, but 1 byte(s) of it wrong"); a short file with another
after it, or a total other than FILL.TXT's, is a fault too; the drive's
size and free space at the end; "PASSED" (exit 0) or "FAILED: N
fault(s)" (exit 1). SEEN HERE (Linux, the same source, files of 1 MB):
a fill written as card.c writes it - PASSED; then a wrapped block, a
zeroed and a 0xFF block, one bit flipped, another fill's block, no
FILL.TXT, a short file, a missing last file, a limit, 25 bad blocks,
not a fill card - each named as meant. NOT SEEN: the .exe on Windows;
/fill on the Presto at all.

TO TRY: the formatted 128 GB card, /fill (some 15 h; /fill/stop and
/fill again to try the resume); the card in the PC: verify_fill
<drive>. A quick look first: /fill, a few GB, /fill/stop, verify_fill
<drive> 2.

THE FILL'S END AND THE CHECK (the owner 2026-12-18 10:19), build 46 on
the Presto, the 128 GB card the panel had formatted itself: 09:29:07
"fill: ended - the card is full at 127968182272 bytes (128.0 GB, file
59) - 59051 s this time, 2.17 MB/s", "fill: COMPLETE". On Windows,
verify_fill: 60 files, 127968182272 bytes (127.97 GB) in 1317 s (97
MB/s), 0.00 GB free, the fill covers 100.0 %, "PASSED: every block is
the one written there". So: that card is the size it says; /format's
FAT32 holds to its last cluster; 16.4 hours of writing by the panel's SPI
put down no wrong block. The card is FULL: /format it, or delete its
FILL files, before books go on - a catalogue needs room.

THE RESTOUCH'S FILL (the owner 2026-12-19 12:12): build 59, its 128 GB card,
done at 09:56, "the card verifies fine". NOT TO BE RUN AGAIN for what came
after 59: 62 added three functions that only read (card.c's card_part_...),
68 took out the SD driver's SDIO half, which no board here used. The SPI
driver, FatFs, its settings and the fill are 59's, line for line; the other
card functions of the Plus 2 W's program, before and after 68, the same
instructions.

## 19. The card's books in SQLite (delivery 46, the owner 2026-12-17 16:04 - 16:20)

"1024 is a bit small as well - you could put a 1Tb card in the thing
(or bigger)" - "use BSON or SQLite". Weighed: SQLite "grows, there's no
record removal as such. You'd need to clean it when cards changed"; an
index file of our own, rewritten whole, was offered; then "I have a
feeling SQlite may be more stable and bug-free - it's production
quality and highly maintained after all. It also permits encryption
should that be needed" - "Yes, and encryption is just in case a strongly
valid reason is raised at some future date". Languages: "Either C or
C++ is fine, I suspect some things will want C++ though anyway towards
the end" (CLAUDE.md). "Will this exclude stock Pico 2W?" - no: SQLite
needs memory, not PSRAM - 150 - 250 KB of SRAM would do there, its cache
smaller; the catalogue is on the card either way (the W boards have no
card or link code yet).

THE ANSWERS TO "IT GROWS": each card carries its own catalogue - a card
changed is another file, nothing to clean; FULL auto_vacuum gives
deleted rows' pages back at each commit (checked: 1500 books gone, the
file 372736 -> 200704 bytes, no free pages left). Encryption, when it is
ever wanted: plain SQLite has none - SQLite3 Multiple Ciphers (MIT) is a
drop-in for sqlite3.c and reads plain catalogues; SEE is SQLite's own,
paid. The key would be OTP's (11).

WHAT IS BUILT:
- lib/sqlite: SQLite 3.55.0's amalgamation from sqlite.org, its
  published SHA3-256 checked (VENDORED.txt); a static library in
  CMakeLists.txt built for size with the SDK's flags (SQLITE_OS_OTHER,
  no threads, no WAL, no extensions, temporary files in memory, FULL
  auto_vacuum, 4 KB pages, exclusive locking). About 550 KB of flash.
- sqlport.c - SQLite's ground: a VFS over FatFs ("picopanel") - every
  FatFs call under the card's lock (card_lock: a Pico SDK mutex - core
  1's stream reads take it too), every byte through a 4 KB buffer in
  SRAM and FatFs's FILs in SRAM (the card's driver moves data by DMA;
  PSRAM is behind the XIP cache); a truncate synced at once; memsys5 over
  4 MB of PSRAM (SQLITE_CONFIG_HEAP); SQLITE'S OWN 16 KB STACK in SRAM -
  core 0's is 2 KB in a 4 KB scratch bank beside core 1's (4 KB, the
  whole bank, since delivery 51 - section 21) and cannot grow; sqlport_call moves the stack pointer onto it and sets the
  M33's MSPLIM at its bottom (an overflow faults - the crash handler,
  35 - CFSR bit 20). SQLite's reads and writes feed the watchdog (a long
  commit is not a stopped loop). The map: sql_heap 4 MB at 0x11000000,
  sql_stack 16 KB in SRAM, the C heap 30 KB free (measured on 46's own
  build at 47 - "some 39 KB" here before was wrong).
- catalog.c - /picopanel-books.db on each card: books(id, path UNIQUE,
  size, mtime = FAT date << 16 | time). After each mount a scan walks
  the folders (8 deep, no recursion - a stack of DIRs; CAT_STEP entries
  each time round the main loop, the WiFi and watchdog going on;
  "listing books... N" on the screen) inside one transaction: a book
  there and unchanged only marked found, a changed one updated, a new
  one inserted; at the end the books not found deleted, committed - a
  card pulled halfway rolls back (the journal). No integrity check at
  open (it reads the whole file - seconds on a big card at every mount):
  a damaged catalogue shows as SQLITE_CORRUPT / NOTADB where met, and is
  deleted and made again - it is an index of the card, nothing more.
- /books from the catalogue, sent a book at a time (45's way): one walk
  counts the length, a second is sent; the scan waits while a list goes
  out (link_listing). /book looks its path up there. The 15 s rescan of
  /books is gone - the catalogue follows the card from its mount.
- Paths up to 320 bytes (CARD_BOOK_PATH, was 200); the 45's PSRAM list
  gone.

CHECKED ON THE PC (the real FatFs with PicoPanel's ffconf.h, the real
sqlport.c and catalog.c, SQLite 3.55.0 with the firmware's options, a
256 MB card image in memory with writes that can fail - sqlpc/harness.c,
not kept in the repository):
1. 3001 books found; hidden, System Volume Information, 9 deep and a
   350-byte path left out; ".EPUB" taken; the biggest file named.
2. The same card again: 0 changes, 6 sectors written, no growth.
3. 100 deleted, 50 added, 20 changed: exactly those counts.
4. 1500 deleted: the file shrank (auto_vacuum 1, freelist 0).
5. Writes failing at the 21st sector of a big change: the scan failed,
   the journal left hot; opened again - rolled back (1451 books, as
   before), the scan done again (51).
6. Garbage over the catalogue's header: "file is not a database" -
   made again, integrity_check ok.
7. 20000 more books (20 folders): 20051 listed, 160 bytes a book in
   the catalogue (60000 books: about 10 MB).
Found on the way - A FAT32 FOLDER HOLDS 65536 ENTRIES; a long name takes
several, so one folder of long-named books filled at 13106 (FatFs:
denied). Books spread over folders (authors, series) have no such limit.

THE BUILD HERE: the four firmwares, -Wall -Wextra on ours, no
warnings (SQLite: the SDK's flags, none either); the extension's layout
(a fake .pico-sdk, PICO_SDK_PATH unset) - the same .uf2.

ON THE PRESTO (2026-12-17 16:42 - 17:03; builds 45 and 46, the 72 GB
card of 115 books):
- 45: the card put in while running seen in a second, the card's own id
  and pairing taken, "FAT32 marked clean" after Windows' copy (so this
  time nothing set the dirty flag), 115 books listed (past 64). The
  reader read the books in ranges - near each one's end (the zip's
  index), then from 0 and around 1 - 2 MB, Wool a run of blocks - at
  0.17 - 1.09 MB/s a 512 KB block, the first slowest; no error, no
  give-up. What made the slow blocks is not known.
- 46: "sqlite: 3.55.0 started"; the first open of a new catalogue took
  10.3 s on that card (mount +6.6, open +16.9 - the WiFi waited); after
  a /reset it opened in the mount's own tenth of a second, and on a
  freshly formatted card in 0.1 s. Likely FatFs looking for a free
  cluster from where Windows' "next free" hint pointed, through the FAT
  of 72 GB of books (some 9 MB) - fits, not proved. First scan: 115 new
  of 155 entries; again: 0 new, 115 as they were; the link started with
  115 books from the catalogue before the scan ran. The scan's "N s" was
  wrong - its clock started at the open, before the WiFi's join, so it
  counted the join (4.4, 6.5, 18.3 s; the scans themselves under a
  second) - mended in 47.
- Then /format (15.5 s) and /fill begun 17:04:56: 122040 MB of room,
  2.17 MB/s, about 16.3 h - due about 09:30 2026-12-18; verify_fill
  after.
NOT SEEN: the stack switch under load, the card's lock with a stream
and a scan at once, a reader's /books of 115 (asked).

## 20. The ResTouch's card; the catalogue's memory (delivery 47, the owner 2026-12-17 16:58 - 17:12)

"As I understand it ResTouch needs some more work to bring it in line
with 45 - SD Card?" - and, the Presto on its 16-hour fill, "next".

THE SLOT'S WIRING (Waveshare's wiki and schematic, Kevin Boone's notes):
the card's lines go through six 3-way pads, H1 - H6 - each either to
its SDIO pin (CLK GPIO 5, CMD 18, D0 - D3 19 - 22) or to the LCD's SPI
(SCLK 10, MOSI 11, MISO 12), SD_CS/D3 on 22 either way. They are
pads or 0-ohm parts set at the factory, not jumpers (the owner: "What
jumpers?" - I had called them jumpers from Boone's passing word).
Waveshare's own demo reads the card by SPI, so SPI it is. SDIO is not
a choice: its clock (5) is far from the data pins, and the vendored
driver wants it beside them. If the card will not start on the
ResTouch, the pads are where to look.

THE BUS SHARED: the card and the LCD on SPI1. The card's driver takes
its spi_t's mutex around every command or block and leaves its clock
(25 MHz) set; the LCD now sends each strip of 32 lines on its own -
the same mutex taken (card_bus_take), its own clock (37.5 MHz) set,
the panel's window set to the strip's rows, the strip by DMA, the panel
deselected, the receive FIFO emptied, the card's clock put back
(card_bus_give). So the card may move a block between two strips: a
strip is some 6.5 ms of bus; a whole picture about 70 ms. The panel's
set-up runs under the mutex too (the card's driver resets the SPI at
its start, inside the mutex). Lock order: the card's lock (card_lock)
may wrap the bus; the bus never wraps the card's lock. Core 1 on the
ResTouch now reads the card ahead for a stream (card_core1_step), as
the Presto's does.

MEMORY: the W boards had none of this; adding it overflowed SRAM (the
Plus 2 W by 4 KB, the Pico 2 W by 131 KB). So:
- The memory test's repeated pattern (CHUNK) 8 KB on every board (the
  Presto's since 11; it was 64 KB on the W boards) - lwIP takes it a
  segment at a time; that the size changes nothing is the old note's,
  not re-timed on the W boards.
- The Plus 2 W: SQLite's 4 MB in PSRAM as the Presto's; 54 KB of C
  heap left.
- The Pico 2 W (no PSRAM): the ring 3 slots of 32 KB (CARD_SLOTS - 4
  elsewhere); SQLite 40 KB of SRAM plus 24 KB of page slots; 14 KB of C
  heap left - THE TIGHTEST; the link's texts and FatFs's long-name
  buffers come from it. Not seen on the board.

THE CATALOGUE'S MEMORY - FOUND ON THE PC (the real code, the Pico 2
W's sizes): 64 KB of SQLite memory failed at the open. memsys5 rounds
a 4 KB page and its header up to 8 KB, and SQLite's first ask is 20
pages at once (87 KB). Then the scan: SQLite keeps 10 pages at least
for each database, and 46's temporary "found" table lived in memory -
some 14 bytes a book SQLite could not put on the card: the Pico 2 W's
sizes ran out at about 540 books. Now:
- FOUND IS A BITMAP (every board): a bit for each book's id (65536 ids,
  8 KB, on the Pico 2 W; 1048576, 128 KB in PSRAM, elsewhere); the
  books not found deleted by SQL's found(id), which reads it. No
  temporary table. An id past the bitmap (ids are not reused below the
  highest, so a card whose books come and go climbs) makes the
  catalogue again, ids from 1.
- The Pico 2 W: lookaside off; SQLite's pages in a pool of slots their
  exact size (SQLITE_CONFIG_PAGECACHE); 1 KB pages for a catalogue it
  makes. One made with bigger pages (the Presto's 4 KB) is made again
  there - a rescan; the Presto and the Plus 2 W read 1 KB catalogues as
  they are.
- The page cache: a quarter of SQLite's memory, at most 1 MB (it was 1
  MB on every board).

ALSO IN 47:
- The scan's time from its first step (46's counted the WiFi's join).
- A scan that cannot be kept for a reason other than damage (the card
  full - 13, out of memory, a card error) is rolled back and THE
  CATALOGUE KEPT OPEN: the books as they were still listed and served.
  In 46 it was closed - the reader would have had no list until the
  next mount (my "the old list is kept" at 17:01 was true of the file,
  not of what the reader saw).
- An open that fails for a reason other than damage leaves the file as
  it is (46 deleted and made it again on any failure).
- No catalogue, no books: the count 0 (46 showed the last card's).
- The screen after a failed scan: "books: N - scan FAILED, /log".

CHECKED ON THE PC (sqlpc/, not kept in the repository; the real FatFs,
sqlport.c, catalog.c, SQLite 3.55.0 as built):
- 46's seven checks again, all passed (the found bitmap in place of
  the table; 3001 books; an unchanged scan 6 sectors; auto_vacuum;
  rolled back after a pulled card; a damaged one made again; 20051
  books, 160 bytes a book).
- A card made full to the last cluster: an unchanged scan fine; 600
  new books cannot be kept (13: full) - the catalogue still open, the
  reader's list still 20, an old book still found, no journal left,
  integrity_check ok; room made - all 620 taken; no catalogue on a full
  card - none made, count 0.
- The Pico 2 W's sizes: 100, 1000, 3000, 10000, 20000, 40000 books -
  first scan, again, 10 % changed, all ok; SQLite's memory at most 25
  KB of its 40.
- A 4 KB-page catalogue (made by the Presto's build) opened by the
  Pico 2 W's: made again, 1 KB pages, all books; the Pico 2 W's opened
  by the Presto's: 0 new, still 1 KB, not made again.
- Ids past a small bitmap (256, books coming and going): made again
  twice in 12 rounds, the right books after each.

THE BUILD HERE: the four firmwares, -Wall -Wextra on ours, no
warnings; the extension's layout - the same .uf2 as the Presto's. The
Presto's free C heap the same as 46's (30 KB).

NOT SEEN: anything on the ResTouch - the card on the shared bus at all
(the pads), the LCD's strips with the card between, a stream's speed
from it, the Pico 2 W's 14 KB of C heap in use, SQLite's stack and pool
on those boards.

ON THE PLUS 2 W AND THE RESTOUCH (2026-12-17 17:52 - 18:26, build 47;
the 30 GB card of 7 books, Harry Potter):
- The card on the shared bus: "SDHC/SDXC, 30436 MB, FAT32, SPI at 25
  MHz" after the screen at 37.5 MHz; put in while running, seen in a
  second; the catalogue made (7 books, under a second); the link up.
  THE PADS ARE SET FOR SPI as shipped.
- The card carried the Presto's id (the Presto writes its own onto a
  card that has none - so the two panels shared one id on the network,
  the Presto filling). The owner deleted picopanel-link.txt, /reset with
  the card in: a new id (b304f604-...), paired with the SHIELD. The id
  travels with the card - right for swaps on one panel; two panels
  sharing a card's copy share an id. A product question for later.
- By the router (rssi -21 dBm), the screen still: memory 64 MB at 1.89
  MB/s; card 64 MB at 1.65 MB/s - the ring full 1315 times, 11.0 s (the
  card waiting for the WiFi), the card 2.27 MB/s while reading. The
  shared bus costs nothing seen with the screen still. A book (Order of
  the Phoenix, 798 MB) began at up to 1.85 MB/s.
- Then /1/draw: 10.1 pictures/s - and the book fell to about 0.3 MB/s
  (168 MB in 421 s at 18:26, the first 36 s still). CORE 1 READ ONE 32
  KB SLOT A PICTURE: 10 pictures x 32 KB = 0.32 MB/s, the graph's floor.
  Not the bus - core 1's loop (draw a whole picture, then one read).
- "nomem 1614" on the screen - lwIP short of memory (the Presto's books:
  0). Unproved: /1/draw's own 1 MB send overlapped the book, both in
  lwIP's 48 KB heap. A book in DRAW with no send beside it would say.

DELIVERY 48: core 1 reads the card between every two strips (the bus
free then): in DRAW a stream gets a slot each strip, the drawing slows
instead (each read some 14 ms at 2.27 MB/s - perhaps 4 - 5 pictures a
second while a book goes). The 180-degree turn: CMakeLists.txt's option
PICOPANEL_ROTATE_180 (MADCTL 0xE8 for 0x28 - the rows' and columns'
order flipped). Built here, the option's define seen in the rotated
build; NOT SEEN on the board - the book's speed in DRAW, the picture
turned.

THE OWNER'S /LOG OF BUILD 47 TO 18:52 (2026-12-17 18:54, with /grab;
the same board, card and place, rssi -21 to -25 dBm) - read here in
the evening; the numbers below are the log's, the columns counted here:
- THE DRAW BOOK, ITS END: 836614532 bytes in 1154.19 s = 0.72 MB/s,
  resent 408, nomem 3594. The graph's 145 columns of 8 s: /1/draw at
  18:19:55 (36 s into the book), /1/still at 18:32:41 (801 s) - the 95
  columns between them all 0.30 - 0.33, the one after /1/still 1.30,
  then about 1.5 to the end. Outside DRAW about 584 MB in about 390 s =
  1.50 MB/s. The card read 365.5 s at 2.29 MB/s - the same work as the
  still book after (369.1 s, 2.27): idle in DRAW, not slowed; the WiFi
  waited 648.3 s for it. DRAW is the whole of the 0.72 - delivery 48's
  change is aimed at the right thing (still not seen on the board).
- NOMEM SETTLED: only TWO columns magenta - column 4 (32 - 40 s), where
  /1/draw's 1 MB ran (18:19:54.3 - :55.0), and column 100 (800 - 808
  s), where /1/still's ran (18:32:40.4 - :41.0): 1614 by the 18:26
  screen, about 1980 at the second. The two /grabs beside the book
  (columns 52 and 103, 460854 bytes each) none. /grab is held to
  GRAB_IN_FLIGHT (12 KB) unacknowledged since delivery 25; the memory
  test's pump() was not - its whole send buffer (23 KB) of copies
  beside the book's in lwIP's 48 KB heap (TX_SINGLE_PBUF). DRAW itself
  costs no memory.
- AFTER A /RESET (18:42), THE SAME BOOK, SCREEN STILL, NOTHING BESIDE:
  566.66 s = 1.48 MB/s (max 1.94), resent 112, nomem 0; the ring full
  13550 times, 166.1 s (the card waiting for the WiFi), empty 20.3 s.
  The shared bus costs nothing with the screen still - the Presto's
  books' speed.
- THE READER, 18:39 - 18:42: block reads of the book (its end, 375172
  bytes from 836239360; 512 KB at 0, 2 MB, 5.5 MB twice) taken; then
  three GET /slice from the SHIELD refused 401 "not paired". /slice is
  not here (link.h), but check_call runs before the routing - a call
  that passed it would have had 404 "no such call". So those /slice
  calls failed the check, seconds after the same reader's were taken:
  a link 2 id with no pairing, a malformed nonce, or a proof that did
  not match (or, unsigned, link 1 with no token) - all "not paired",
  nothing in /log to say which. 18:39:40 the whole book asked; then
  again from 0 at 32, 67 and 108 s while the first was still going
  (49.7, 102.2, 165.7 MB acknowledged, the last ms before - about 1.5
  MB/s) - each held 5 s, then 503. The reader retrying by itself, or
  the owner's Download pressed with the first hidden
  (handoff-epubunum.md 1) - the SHIELD's log would say. The /reset
  ended the first send; 18:42:53 the reader asked from 0 again - the
  book above.

DELIVERY 49 (from that log):
- THE MEMORY TEST GENTLE BESIDE A BOOK (main.c pump): while a link book
  goes (card_stream_busy, not a fill) /N/'s sending is held to
  GRAB_IN_FLIGHT unacknowledged, as /grab's and /log's; its line ends
  "- held gentle beside a book, not the WiFi's own speed". Alone it
  sends as before - its timings comparable with all the earlier ones.
  /N/mode still sends at least 1 MB (0 is taken as 1).
- WHY A CALL WAS REFUSED, IN /LOG (link.c check_call, answer_error):
  "link: refused 401 (not paired - link 2: id 1a2b3c4d...: X-Link-Proof
  does not match - signed over another text (method, target)): GET
  /slice from ..." - or "has no pairing here", "X-Link-Nonce not 32 hex
  digits", "no X-Link-Proof", "no X-Link-Id and no token - the call not
  signed at all", "link 1: a token not known here"; "session gone" and
  "used again" with theirs. The reader's answer unchanged. No secret
  in it - an id's first 8 characters at most.
- Built here, the four firmwares, -Wall -Wextra, no warnings; both new
  texts seen in each .elf; 136 bytes more of SRAM on every board (the
  Pico 2 W's C heap that much less of its 14 KB). NOT RUN HERE: either
  change - nothing on a board; the refusal lines not exercised on the
  PC either. To see: nomem 0 with /1/draw beside a book; the why of a
  refused /slice.

BUILD 49 ON THE PLUS 2 W AND RESTOUCH (2026-12-17 23:10 - 23:36, the
owner's /log and /grab; by the router, rssi -23 at the join, -29 at the
tests; the same card and book, back to back):
- DRAW (/1/draw alone first - 11.8 pictures/s, 1.37 MB/s - then the
  book, nothing beside it, /1/still after): 836614532 bytes in 691.19 s
  = 1.21 MB/s (47 in DRAW: 0.33), resent 465, nomem 0; the ring empty
  18.9 s (47's DRAW: 648.3), full 136.9 s; the card 368.3 s at 2.27.
  Two near-stalls: column 4 (16 - 20 s) 0.00, column 109 (436 - 440 s)
  0.15, both with a resend.
- STILL, straight after: 688.32 s = 1.22 MB/s, resent 92, nomem 0;
  empty 2.1 s, full 294.0 s; the card 368.8 s at 2.27; lowest column
  0.57.
- SO: DRAW now costs the book about 3 s in 690 (48's reads between
  strips work). What DRAW still shows: five times the resends and the
  two near-stalls - one run each, not explained (the card was not the
  wait: empty 18.9 s in all). The pictures/s drawn during a book not
  measured (the /1/draw line is before the book). Both books 1.21 -
  1.22 against 47's still 1.48 at 18:42 (rssi -21 to -24): the hour
  and the signal, as spike.md 10 found - not the build.
- 49's cap (a /N/ beside a book) and the refusal lines: not yet run.

## 21. The code review's fixes (delivery 51, the owner 2026-12-18 00:07 "fix all")

The review itself - the findings, how each is known, what was left for
the product, what was run - is notes/code-review.md. What changed on a
board, for whoever tests it:

- /N/card BESIDE A BOOK is refused ("the card is in use (a book to a
  reader, or a fill) - try again after") and THE BOOK GOES ON. Until 51
  the refusal's close stopped the book's stream (30 s, then "given up").
- /N/read HOLDS THE CARD as a stream does: a reader's /book meanwhile
  waits 5 s ("held up to 5 s" in /log) and is refused 503. Until 51 the
  book started over the read - one file read by both cores.
- EACH CORE'S STACK IS 4 KB (PICO_STACK_SIZE 0x1000 - the scratch banks
  whole; no SRAM from the heap). Core 0's has a limit (MSPLIM): going
  past it is a crash, and the next start's first /log line reads
  "restarted after A CRASH on core 0: ... cfsr 0x00100000 - A STACK
  OVERFLOWED". The same line now comes for SQLite's own stack (it did
  not before: the handler faulted again on the stack that had
  overflowed). Reckoned here from gcc 13.2's -fstack-usage: 1.7 KB at
  a book's end, 2.4 KB at a /fill's start, the worst found - 3.1 KB at a
  book's end in build 50.
- picopanel-link.txt IS WRITTEN AS picopanel-link.txt.new, THEN RENAMED
  (FILL.TXT too - the same call). A card pulled between the two has the
  .new: "card: /picopanel-link.txt taken from its .new" at its next
  mount. A card whose file has no valid id line (emptied, damaged) is
  treated as one with no file: "link: the card has no id (none, or its
  file empty or damaged) - ... written to it".
- THE CARD'S FILES ARE DATED once NTP has answered (local time, the
  UK's rule as clock.c's), and a card made by /format after that has a
  serial number of its own. The SDK's always-on timer is started for
  it (aon_timer_start: the RP2350's POWMAN timer from the crystal).
- BOOKS LEFT OUT are said: "catalog: LEFT OUT <path> - a book's path is
  too long for the link" (over 319 bytes), "- a book's name is over 255
  bytes (its short name shown)", "- its path is too long to walk", "- a
  folder deeper than the walk goes" (8); the first 8 of a scan, then
  "catalog: N LEFT OUT of it - ...".
- A PAIRING'S ANSWER goes only to the PC connection that asked for it;
  a reader's token with a blank or a control character in it is
  refused ("no token in the answer of ...").
- Port 8000's other calls, the link's calls and every timing are as
  they were: a send is asked again from the main loop only when
  nothing of it is in flight.

SEEN HERE AND NOT: CLAUDE.md's delivery 51. First on a board: that it
starts (the stack limit), a book end to end, /64/card and /64/read
beside a book, a file's date on the PC.

BUILD 51 ON THE PLUS 2 W AND RESTOUCH (2026-12-18 00:30 - 00:32, the
owner's own build by pico-build-plus2w.ps1 and his /log; the 30 GB
card of 7 books; rssi -71 at the join - NOT by the router: where it
sits now):
- His map: "0x20081000 __StackBottom" - core 0's stack is the 4 KB
  (0x20081800 in build 50). His scripts needed no change.
- THE START, whole: "---- started ----" (a clean start, not a
  restart); "speedtest (PicoPanel 0.0.51) on
  pimoroni_pico_plus2_w_rp2350, 150 MHz"; the screen at 37.5 MHz;
  "sqlite: 3.55.0 started - 4096 KB of PSRAM, its own 16 KB stack";
  "card: SDHC/SDXC, 30436 MB, FAT32", "marked clean"; the catalogue
  open, 7 books; joined in 6.2 s, rssi -71; "link: BookManager
  "PicoPanel" (link 2), id b304f604-..., 7 books, 3 pairings"; the
  scan "0 new, 0 changed, 7 as they were, 0 gone; 11 entries looked at
  in 0.0 s"; "time: 2026-12-18 00:32:09 GMT (NTP, pool.ntp.org)".
- WHAT IT SHOWS: core 0's stack limit (51's stack_guard) held through
  the card's mount, SQLite's open and scan on its own stack (the
  limit kept and put back by the switch), the WiFi's join, the link's
  start and a /log answered; the settings file read as before (the
  same id, 3 pairings); no "LEFT OUT" line - none of the 11 entries
  passed over; the call that starts the always-on timer returned (it
  is made before the "time:" line is printed, and the board went on).
- WHAT IT DOES NOT SHOW: that the always-on timer runs (a dated file
  on the PC would - none was written: the scan changed nothing); a
  book to its end (the deepest stack path, 1.7 KB reckoned);
  /64/card beside a book; /64/read beside a reader's /book; a card
  with picopanel-link.txt emptied.
- A WEAK SIGNAL IS A REAL PLACEMENT (the owner 00:42, CLAUDE.md's
  MEASURING): the first book on 51 may as well be sent from where the
  panel is now - at -71 the resends, the slow acknowledgements and
  the 30 s give-up are worked harder than by the router. Its MB/s is
  that place's own number (its rssi beside it, two or three rounds),
  not one to set against section 4's by-the-router books.

A BOOK TO ITS END ON BUILD 51, AT THE OWNER'S DESK (2026-12-18 00:37 -
00:54, the owner's /log and /grab, the same start as the log above;
"a run at Desk with -67dBm"; the reader not said; STILL):
- "link: sending /Harry_Potter_and_The_Order_of_the_Phoenix.epub from
  0, 836614532 bytes" at 00:37:41; at 00:53:54 "836614532 bytes in
  972.76 s = 0.86 MB/s"; "seen: resent 201 shut 0 nomem 0"; "ring:
  empty 38 times, 0.2 s ...; full 19558 times, 585.3 s ...; card
  reading 364.4 s, 2.30 MB/s while reading"; the /grab after it taken
  ("grab: sent"). The screen at the end: rssi -61 (-71 at the join).
- THE GRAPH (122 columns of 8 s; "max 1.44 - the best second; columns
  0.24 - 1.14"), counted here from the log's line: 91 columns with a
  resend, their mean 0.82 MB/s; the 31 without, 1.00; the lowest 0.24
  (column 28, 224 - 232 s), five under 0.5, none at 0 - no stall.
- WHAT IT SHOWS OF 51: NO RESTART through the book and its end - the
  log runs on from "---- started ----" - so the path reckoned deepest
  on core 0's stack (the link's on_sent, book_done, the printing; 1.7
  KB of the 4) ran with the limit set. One "sending ... from 0", no
  "held", no 503, no refusal: one clean transfer. The card as 49's
  (368 s at 2.27 there): 51 cost the card's path nothing. The WiFi was
  the wait (full 585 s, empty 0.2 s).
- WHAT IT DOES NOT: nomem 0, so 51's asking-again of a stuck send was
  not used; /64/card and /64/read beside a book not tried; no file's
  date looked at.
- AGAINST 49's BOOKS BY THE ROUTER (1.21 - 1.22, rssi -23 to -29,
  resent 92 in STILL): 0.86 is 71 % - the place and its resends, not
  the build (the card's numbers are the same). MEASURING's old words
  have the desk cutting a board "to a sixth" (2026-12-15, the memory
  test): tonight it was seven tenths, a book - one run.
- picopanel-link.txt (the owner 00:57): it "was deleted prior to this
  run to re-link". THE LOG OF THIS START has the file there - "id
  b304f604-..., 7 books, 3 pairings" at +12.7 and no "a new id made"
  line - so the deleting was before an earlier start and the readers
  paired again since (the handover of 23:45 had b304f604 and 3
  pairings at 23:10) - the owner 01:01: "a prior run". A
  file deleted is a card "with none" (a new id at a start; memory's
  written to it at a change while running - as before 51). 51's change
  is for a file THERE BUT EMPTY OR DAMAGED at a card's change: that is
  still to be tried (the file emptied on the PC, the card put back into
  a running panel: "link: the card has no id (none, or its file empty
  or damaged) - ... written to it", the id and pairings kept).

THE EMPTY-FILE TEST, ITS FIRST TRY - THE PAIRINGS LOST BY THE SESSION'S
INSTRUCTIONS (2026-12-18 01:22 - 01:25; no /log of it seen here):
- The session had written the test as "empty the file on the PC; put
  the card back into the panel while it is running" - and had NOT said
  that the panel must stay powered from before the card is taken out
  (once the file is empty the id and pairings are only in the running
  panel's memory), NOR to copy the file first. The warning came one
  message later, after the card work was done.
- The owner (01:22 "OK - empty now - what next?"; 01:23): "switched it
  off to do card stuffm back on with no card then put card in". By the
  code that is the link's first start with a file that has no id: a NEW
  ID, NO PAIRINGS ("link: a new id made and kept on the card") - 51
  keeps what is in memory at a card's change, and there was nothing in
  memory. Not seen in a /log here. The old id b304f604-... and its 3
  pairings are gone unless a copy of the file was kept (none said).
- The owner 01:24: "If instructions were clear I would have done it
  right". He is right. 01:25: "I'll run that test in the morning".
- THE TEST, WRITTEN WHOLE (after pairing again):
  1. The panel on, the card in: /log's "link: BookManager ..." line -
     its id and how many pairings.
  2. THE PANEL STAYS POWERED from here to the end - not switched off,
     not /reset.
  3. The card out (no book being sent).
  4. On the PC: COPY picopanel-link.txt somewhere safe FIRST (never
     into a chat or a note - it holds the tokens); then empty the one
     on the card - the file left there, no bytes.
  5. The card back into the running panel; about 10 s.
  6. /log: "link: the card has no id (none, or its file empty or
     damaged) - id ... and N pairings written to it" - the id and N as
     at 1; no "a new id made", no "could not be written".
  7. The card out again, on the PC: the file some hundreds of bytes,
     dated tonight (51's first dated file - the date check with it), no
     picopanel-link.txt.new beside it. Anything else at 6: the copy
     back onto the card, the card into the running panel - a file with
     an id is taken as it is.
- WHAT IT SHOWS UP: the id and pairings have ONE copy, on a card that
  is taken out and edited by design. A second in the board's flash is
  in notes/code-review.md 2 - this is the case for it.

THE MORNING ON THE PLUS 2 W, BUILD 51 (the owner 2026-12-18 08:44 -
08:57; his words, no /log seen here):
- THE EMPTY-FILE TEST, as written above: "Test completed and passed"
  (08:44). At its step 7: "No .new file date set correctly" (08:46) -
  picopanel-link.txt written by 51 after NTP HAS ITS DATE; the write by
  a .new and a rename left nothing behind. 51's settings fix and its
  dates are seen on the Plus 2 W.
- "the sqlite db files have no dates at all when seen in windows
  explorer" (08:46). As the code has it: they were made by builds
  before 51 (FAT's "created" is never written again); "modified" is
  written only when the file is, and a scan that finds "0 new, 0
  changed" writes nothing; and AT A POWER-ON THE CARD IS SCANNED BEFORE
  THE TIME IS KNOWN (the card at 5.7 s, the WiFi at 12.7 s, NTP after)
  - what that scan writes has no date either. That last is a gap 51
  left: a catalogue made or changed at a power-on stays undated (only
  to the eye - nothing reads the dates). Offered, not made: the panel
  dating its own undated files at NTP's first answer.
- "The db is timestamped after adding a book" (08:57): a book added,
  the card into the running panel - the catalogue's "modified" set.
- "every ejection/insertion cycle causes the reader to re-fetch the
  books even if none have changed - makes me wonder if its recorded
  each book multiple times" (08:57). NOT IN THE PANEL'S CATALOGUE: a
  path is UNIQUE there, and each scan's line counts ("N books - 0 new,
  0 changed, N as they were, 0 gone"). THE PANEL'S PART, read in
  link.c: with no card in, /books answered 200 with NO BOOKS - a reader
  asks every 20 s, so a card out for longer told it the books were
  gone; back, they were new to it. Section 22 (delivery 56). The
  reader's part (what it reads again - blocks, or whole books) is not
  known here: asked in the hand-off (8).

## 22. Each panel a name of its own, a nick; 503 with no card (delivery 56)

The owner 2026-12-18 09:04: "if you have multiple PicoPanels they are
all listed as PicoPanel, there is no way to rename them ATM"; 09:06
"breaking pairings isn't an issue at this stage so go ahead".

- WHY IT IS MORE THAN THE LIST: epubunum's Link-protocol.md 6 - "the
  reader finds the token for a BookManager BY ITS NAME ... the last
  line whose value is the name heard". Every panel announced itself as
  "PicoPanel": to a reader two panels were one name with two tokens,
  the newer given to both. (The Delphi reader also keeps tokens by id
  since its zip 649; ReaderTVOS and ReaderVega by the name alone - its
  notes.) Not tried with two panels here.
- THE NAME: "PicoPanel-" and the last four digits of the panel's id -
  the Plus 2 W's old id b304f604-...-4d60909cf204 would be
  "PicoPanel-f204". Made from the id, so it is on the card with the id
  and the pairings and moves with them. In the announcement, /info,
  X-Link-Client and the pairing calls. EVERY PAIRING MADE BEFORE 56 IS
  UNDER "PicoPanel": pair each reader again.
- THE NICK (Link-protocol.md 2, epubunum's zip 650: what a reader
  SHOWS, found by nothing): on port 8000, `curl.exe http://<panel>:8000
  /nick` shows the name, the nick and the id; `/nick/Kitchen` sets it
  (`%20` for a blank: `/nick/Bed%20room`), `/nick/` takes it away. 32
  bytes; control characters, quotes and backslashes dropped. Kept as a
  "nick ..." line in picopanel-link.txt (it may be written there on the
  PC too), sent as "nick" in the announcement and /info only when
  given, announced at once. /log: "link: nick "Kitchen" (the name stays
  PicoPanel-f204)"; the link's start line has both.
- 503 WITH NO CARD: /books and /book, when no catalogue is open (the
  card out, or not readable), answer 503 {"ok":false,"error":"no card
  in the panel now - its books are not gone"} - until 56 /books was 200
  with an empty list and /book 404 "no such book". Link-protocol.md 7:
  a list that fails does not undo what a reader has. /log has "link:
  refused 503 (no card in the panel now ...)" ONCE for each time the
  card is away (a reader asks every 20 s).
- TO SEE ON A BOARD: `/nick` after a start; a reader's list of servers
  showing the nick; pairing under the new name; with a reader open,
  the card out for a minute and back - the books stay, none fetched
  again (/log: no "link: sending" lines but those the owner asks for);
  two panels on at once, each paired and each streaming.
- SEEN HERE AND NOT: CLAUDE.md's delivery 56.

## 23. The panel's undated files dated once the time is known (delivery 57)

The owner 2026-12-18 08:46: "the sqlite db files have no dates at all
when seen in windows explorer"; 09:14: "Yes, do that - it's why DB is
undated obviously".

- WHY THEY HAD NONE: 51 gives FatFs the time from NTP, but at a
  power-on the card is mounted and the catalogue opened and scanned at
  5.7 s, the WiFi joined at 12.7 s and NTP after (21's log) - what is
  written before has the date 0; and so has every file made by a build
  before 51.
- NOW: once the time is known and the catalogue's scan is over, at the
  slot's next 3 s look, every FILE in the card's top folder whose name
  begins "picopanel-" (any case) and whose date is 0 is given the date
  and time of that moment - the catalogue even while SQLite has it
  open, picopanel-link.txt, a journal left there. Books, folders and
  the fill's files are not touched; a file that has a date keeps it.
  Asked again for each card put in. /log, once a file: "card:
  /picopanel-books.db had no date - dated now".
- "MODIFIED" ONLY: Windows' "Date modified" (Explorer's usual column)
  has it; "Date created" stays empty for a file made before the time
  was known - FatFs has no call to write it.
- BY f_utime, so ffconf.h's FF_USE_CHMOD is 1 (ours to set; FatFs
  compiled again).
- SEEN HERE AND NOT: CLAUDE.md's delivery 57. On a board: a power-on
  with the card in; after the "time:" line, the "dated now" line; the
  card to the PC.

## 24. A failed read of the catalogue is not "no books" (delivery 59)

Found 2026-12-18 by the next session reading 56 and 57 (no board), then
RUN on the PC: the real FatFs and SQLite, sqlport.c and catalog.c as they
are, do_books cut out of link.c, on a card image that can be pulled or
fail a read.

- THE FAULT: catalog_list_next answered false at the list's end AND when
  SQLite could not read the card; do_books took both for the end. So
  /books was again 200 with no books (what 56 was to stop), and /book
  404 "no such book". WHEN: (a) the card pulled and not yet noticed (up
  to 3 s); (b) ONE read failed with the card still in - and then at every
  call until the card was put in again, because FatFs refuses a file
  object once a read of it has failed. (The driver tries a read again
  itself first, so (b) should be rare.)
- ONLY A CATALOGUE BIGGER THAN SQLITE'S CACHE SHOWS IT - a smaller one is
  listed from memory, the card not read. Build 58's code, with titles of
  some 55 characters:

      | memory as                | books    | pulled, not noticed | one read failed      |
      |--------------------------|----------|---------------------|----------------------|
      | Pico 2 W (10 KB cache)   | 7        | whole list          | whole list           |
      | Pico 2 W                 | 115, 540 | 200, 0 books        | 200, 0 books, always |
      | Presto, Plus 2 W (1 MB)  | to 4000  | whole list          | whole list           |
      | Presto, Plus 2 W         | 8000     | whole list          | 200, 0 books, always |

  So 56's board test (the card out for a minute) passes on the Plus 2 W
  with 7 books either way: the test for THIS is the Pico 2 W with 100 or
  more.
- NOW: 1, 0 and -1 (a book, the end, not read) kept apart; a failed read
  answers 503 "the card's books cannot be read just now - they are not
  gone", and the slot's next look (3 s) opens the catalogue again and
  scans the card - three times at most, then /log says to take the card
  out and put it in. A folder that could not be read during a scan had
  closed the catalogue for good: opened again too. A DAMAGED catalogue
  being made again is answered 503 until its scan has ended (it listed
  the books found so far).
- STILL SO: a card with NO catalogue yet (new, or the file deleted on the
  PC) lists what its first scan has found so far, from 0 up.
- RUN on the new code (7, 115, 540 books as the Pico 2 W; 115, 8000 as
  the others; the address and undefined-behaviour sanitizers on): pulled,
  one read failed, failed halfway through a list (the reader's connection
  cut, its length not met), every read failing, a read failing in the
  scan, the catalogue spoiled on the card - never 200 with 0 books, never
  404 for a book that is there; the books back after the next look.

A NICK THAT IS NOT UTF-8: /nick/Caf%E9 (an e-acute as one byte, as some
Windows programs write it) was kept and sent as it came - no JSON, in
the announcement and /info. Now such bytes are dropped ("Caf");
/nick/Caf%C3%A9 is the right way to ask for it. What curl.exe sends for
an e-acute TYPED in PowerShell is not known. 300000 random nicks against
Python's own UTF-8 rules: no difference.

KEPT ON THE CARD MEANS THE CARD IS IN: with the card out /nick/TEXT
answered 200, and the card's own file took the nick away again when it
was put back; a pairing made then went the same way. Now /nick/TEXT,
/pair/N and /code/NNNNNN answer 409 "no card in the panel"; a nick that
could not be written is not taken; a pairing that could not be written
(the card pulled between the code and the reader's answer) says "paired
... but NOT KEPT". LEFT: a nick or pairing made while a book is being
sent is written at the book's end - a card pulled in between loses it,
with a line in /log.

TO SEE ON A BOARD: /nick/Test with the card out - 409, and /nick as
before; on the Pico 2 W with 100 books or more and a reader open, the
card pulled several times - the reader's books stay each time (/log may
have "catalog: could not be read" before "card: taken out").

## 25. exFAT's patents and the OIN, looked at again (2026-12-18)

The owner 10:11: "exFat may become patent free in 2027 - check this. It
was also released to OIN menbers in 2019, look into that as well". Read
on the web, not a lawyer's opinion. THE RULE (CLAUDE.md: no exFAT) IS
NOT CHANGED BY IT - the owner's to change.

- NOT 2027 - MID-2028 AT THE EARLIEST, in the USA. Google Patents'
  adjusted dates (it calls them an assumption; fees, and family members
  not looked at, could move the answer either way):

      | US patent  | What                                     | Ends       |
      |------------|------------------------------------------|------------|
      | 8,583,708  | extensible file system                   | 2026-01-31 |
      | 8,606,830  | contiguous file allocation               | 2026-09-25 |
      | 8,321,439  | file name looked up by its hash          | 2027-03-09 |
      | 8,725,772  | extending cluster allocations            | 2027-05-23 |
      | 10,614,032 | file name looked up by its hash          | 2028-01-27 |
      | 7,873,596  | extending cluster allocations            | 2028-03-27 |
      | 9,639,554  | extensible file system (the first filed) | 2028-04-14 |
      | 10,585,868 | extending cluster allocations            | 2028-06-24 |

  2027 is likely 8,321,439's date. The name's hash is a mandatory field
  of the format, and 10,585,868's first claim is a file deleted by the
  bitmap and the "contiguous" flag - not corners one can leave out.
  Not looked at: 8,364,732, 8,433,677, 8,452,729, 8,805,780, 9,122,695,
  9,558,223, 9,575,972, 10,303,650.
- EUROPE: EP 1677214 B1 (extensible file system) ended 2025-12-01. No
  other European one was seen, but none was searched for at the EPO or
  the UK's office.
- THE OIN: Microsoft said in August 2019 it supported exFAT's going into
  the OIN's "Linux System"; it went in in October 2020. That is a list of
  open source PACKAGES distributed with, or for use with, the Linux
  kernel. Firmware on a Pico with FatFs is neither: joining the OIN would
  not cover it. It does matter for fpcBookManager on a Raspberry Pi:
  there the kernel's own exfat driver reads the card, and Microsoft's
  licensing page says devices using that code (kernel 5.7 on) are
  covered.
- Sources: patents.google.com (each number above);
  openinventionnetwork.com/linux-system and its news of 2020-10-13;
  opensource.microsoft.com/blog/2019/08/28/exfat-linux-kernel;
  microsoft.com/en-us/legal/intellectualproperty/tech-licensing/programs.

## 26. The two panels side by side, build 59 (the owner 2026-12-18 11:15 - 13:15)

The ResTouch (Plus 2 W) and the Presto in the upstairs bedroom, side by
side, "realistic real-world placement by users"; a PC fetching by curl.
59'S FIRST RUNS ON BOARDS: both started clean, no stack overflow, no
restart.

- WRITING (/fill on the 128 GB card in the ResTouch, 7 books on it): 2.10
  MB/s at each of two marks and at the stop (2177597440 bytes, 1035 s) -
  the Presto's whole fill was 2.17 (build 46). The whole card would take
  some 16 h 55 min.
- READING, both at once, /128/read, each twice, then the cards swapped:

      | MB/s (s)          | ResTouch    | Presto      |
      |-------------------|-------------|-------------|
      | 128 GB card       | 2.37 (56.7) | 2.34 (57.4) |
      | Harry Potter card | 2.42 (55.3) | 2.39 (56.2) |

  Repeats within 0.02 s. The ResTouch 1 - 1.5 % faster with either card;
  the Harry Potter card 2 - 2.5 % faster in either panel.
- THE WIFI, SET A (/64/still, MB/s; 12:08 - 12:50, the readers closed but
  for round 3, when the SHIELD was open):

      |                       | 1    | 2    | 3    | rssi       |
      |-----------------------|------|------|------|------------|
      | ResTouch alone        | 0.23 | 0.23 | 0.28 | -65 to -66 |
      | Presto alone          | 0.38 | 0.29 | 0.23 | -62        |
      | ResTouch, both going  | 0.25 | 0.24 | 0.17 | -64 to -67 |
      | Presto, both going    | 0.29 | 0.29 | 0.18 | -62 to -63 |
      | together              | 0.53 | 0.52 | 0.35 |            |

  Two panels together carried more than either alone, every round. (The
  room's door probably closed.)
- SET B, THEIR PLACES SWAPPED (13:10 - 14:17, the readers closed after the
  first 90 s, the door open):

      |                       | 1    | 2    | 3    | rssi       |
      |-----------------------|------|------|------|------------|
      | ResTouch alone        | 0.34 | 0.26 | 0.22 | -64 to -66 |
      | Presto alone          | 0.12 | 0.13 | 0.18 | -66        |
      | ResTouch, both going  | 0.17 | 0.19 | 0.22 | -65 to -66 |
      | Presto, both going    | 0.09 | 0.08 | 0.21 | -61 to -65 |
      | together              | 0.26 | 0.28 | 0.44 |            |

  NEITHER PANEL IS SHOWN FASTER: the gap closed within the hour with
  nothing moved. THE SIGNAL DOES NOT SAY THE SPEED: the Presto's
  strongest, -61, was one of its slowest, 0.09.
- BY THE ROUTER, straight after (14:20), the Presto, the same build, PC and
  command: 1.73 and 1.65 MB/s. So not the panel, the build, the PC or
  the network: THE BEDROOM'S AIR, some 6 (A) to 12 (B) times slower.
- FAR UNDER THIS SIGNAL'S USUAL (0.86 at the desk, -67, the night before).
  Ping with nothing sent: 7 and 5 ms, none lost. The Presto's 24 whole 512
  KB blocks to MONSTER 12:55 - 12:58 took 0.45 to 12.11 s, the middle one
  5.0: 1.16 MB/s at best, 0.04 at worst, in one place within two minutes -
  it STALLS rather than being slow. Interference on 2.4 GHz in that room
  is the guess, not shown: the channels there and what stands near the
  panels were asked for.
- SET C (14:25 - 14:40, /16/still, put back as in A by eye, the door closed;
  the Presto turned before round 3 - no change):

      |                       | 1    | 2    | 3    | rssi       |
      |-----------------------|------|------|------|------------|
      | ResTouch alone        | 0.84 | 1.02 | 0.86 | -58 to -61 |
      | Presto alone          | 0.14 | 0.17 | 0.13 | -68 to -71 |
      | ResTouch, both going  | 0.78 | 0.85 | 0.55 | -60 to -62 |
      | Presto, both going    | 0.10 | 0.16 | 0.13 | -67 to -69 |

  The same moment, the same room, 8 to 1: here the signal does say it. The
  "same places" were not the same to the radio: 6 dB up, 7 down on set A.
- THEN THE PRESTO MOVED (15:00): a few metres nearer the router, the same
  wall between, a fan moved out of the way: -56 at best, 0.96 MB/s; the
  ResTouch beside it in time 1.11. SEVEN TIMES THE SPEED FOR A FEW
  METRES - which of the two did it is not known; he had worse figures in
  that place too, switching it off and on (one access point or two:
  asked, not answered).
- SET C AGAIN WITH THE PRESTO THERE (15:05 - 15:09, /16/still), the panels
  now apart - beside one another in all the sets before, which the owner
  (15:08) thought might be the harm: "not what you'd expect in real
  world". Nearer, apart, the fan gone - which of the three is not known.

      |                       | 1    | 2    | 3    |
      |-----------------------|------|------|------|
      | ResTouch alone        | 1.03 | 1.08 | 1.02 |
      | Presto alone          | 1.30 | 1.29 | 1.21 |
      | ResTouch, both going  | 0.69 | 0.73 | 0.69 |
      | Presto, both going    | 0.71 | 0.78 | 0.83 |
      | together              | 1.39 | 1.51 | 1.53 |

  rssi: the ResTouch -61 to -63, the Presto -52 to -54. THE SIGNAL IS NOT
  ALL OF IT: the ResTouch did 1.04 at -63 here and 0.23 at -66 in A, the
  Presto 0.30 at -62 in A; and 9 dB more gives the Presto only a fifth
  more speed. Something besides the signal was worse until 14:25 - 15:00
  (the panels side by side, the fan, the hour).
  THE AIR IS THE LIMIT NOW: each falls by a third when both send, and the
  two share some 1.5 MB/s nearly evenly - in A the two added up.
- SET C3 (15:25 - 15:30, /16/still), the panels 4 feet apart on one desk
  first (-69 against -61: A BIG MIRROR BEHIND THEM - its backing is metal:
  strong and weak places some 6 cm apart), then the Presto back where it
  was good, restarted:

      |                       | 1    | 2    | 3    | rssi       |
      |-----------------------|------|------|------|------------|
      | ResTouch alone        | 0.54 | 0.57 | 0.56 | -64 to -66 |
      | Presto alone          | 0.71 | 1.06 | 0.91 | -59 to -61 |
      | ResTouch, both going  | 0.33 | 0.56 | 0.37 | -64 to -65 |
      | Presto, both going    | 0.58 | 0.75 | 0.80 | -61 to -62 |
      | together              | 0.90 | 1.31 | 1.17 |            |

  Whether the mirror was behind them in A - C: asked, not answered. FOR
  THE PRODUCT'S INSTRUCTIONS: away from mirrors and big metal things, not
  beside other electronics; a few centimetres can be worth 8 dB.
- THE BOOK (Order of the Phoenix, 836614532 bytes), both readers on CABLE:
  the panel's hop to the router is the only WiFi in it.
  4a, THE SHIELD FROM THE RESTOUCH ALONE, 15:31:00 - 16:08:54: 2273.5 s =
  0.37 MB/s (the same book, board and reader the night before by the
  router: 1.22). RESENT 2326 (92 then), shut 0, nomem 0; a resend in 142
  of its 143 columns; the ring empty 0.1 s, full 1883.9 s: the card never
  waited for. THE AIR LOSES PACKETS all the time, about one spell a second
  - every 360 KB. The SHIELD's screen saver came on at 16:08: the download
  went on.
  4b, MONSTER FROM THE PRESTO ALONE, 16:09:53 - 16:27:33: 1060.0 s = 0.79
  MB/s, RESENT 593, shut 0, nomem 0, the ring empty 0.0 s; its few columns
  with no resend 1.07 - 1.20.
  WHAT A RESEND COSTS, from the two together: 1733 more resends, 1213 s
  more - some 0.7 S EACH, and 1.3 MB/s with none. (Two panels, two
  places: a reckoning, not a proof. It gives the router's STILL book of
  2026-12-17, 92 resends, 1.18 - it was 1.22; but its DRAW book, 465, 0.86
  where it was 1.21, so a resend is not always that dear.) lwIP's timer
  steps are half a second (TCP_TMR_INTERVAL 250, twice that), each wait
  for the same data doubled. At 0.2 s each 4a would have been 0.75 MB/s.
  A finer TCP_TMR_INTERVAL: tried on the PC, delivery 63 (30).
  4c, BOTH AT ONCE, the same book: the Presto's, 16:29:10 - 16:52:16:
  1386.0 s = 0.60 MB/s where it was 0.79 alone - a quarter less; RESENT
  898 (593 alone), shut 0, nomem 0, the ring empty 0.0 s. Its last four
  minutes ran at 0.76, the rest at 0.57; why is not known. The ResTouch's,
  16:28:58 - 16:55:16, stopped on the SHIELD by the owner after 254264840
  bytes: 1578 s = 0.16 MB/s where it was 0.37 alone; RESENT 1603 (one a
  second, as in 4a), shut 0, nomem 0, the ring empty 0.0 s, rssi -65 at its
  end. NOT (ONLY) THE SHARING: in the three minutes it had alone after the
  Presto's end it ran at 0.14, no faster (0.13 - 0.20 all through). So its
  place had got worse since 4a, and what two at once cost each other is not
  known from this run - the Presto's quarter may be the room's as well.
- 56 SEEN ON A BOARD: a reader asking /books with the cards out (11:58) had
  503 from both panels, said once in each /log, and no book was sent again
  after. THE CARD SWAP: each panel took the other card's name, id,
  pairings and books. MONSTER paired with PicoPanel-08ea and the SHIELD
  with PicoPanel-fc40 by the new names.
- ONE READER WITH BOTH PANELS SHOWS A BOOK ONCE, however many have it - by
  design (epubunum's ui-design-1.md 6a, 7; BookKey: the EPUB's identifier
  and title, else the file name): it reads it from the panel it was first
  listed from while that answers. Read in its code, not run. A book only
  one panel has is what shows that both are read.
- FOUND: a /N/read longer than 30 s had its answer given up as it was sent
  (five of eight; the answers arrived all the same) - fixed in 60.

## 27. /down and /up; the panel's line; a reader that pairs itself (delivery 60)

- /down AND /up (the owner 13:37: "ignore all traffic except those, log,
  reset and fill (and maybe some other dev endpoints) - basically
  specifically ignore anything to do with readers while state = down"):
  down, the readers are told goodbye (the link's own "bye", twice),
  nothing is announced, readers are not heard, every connection to port
  47821 is refused; a book being sent is stopped and said so. All of port
  8000 goes on but /readers, /pair/N and /code/N (409). "DOWN - readers
  ignored" stays on the screen. A restart is always up. By what the
  readers' code and notes say a book of a server that does not answer is
  shown as unavailable, not dropped - not seen.
- THE PANEL'S LINE (the owner 12:00: "Card swap should update UI"), in the
  row that was blank: "PicoPanel-08ea  7 books" (the nick instead, when
  the font has its letters), "no card" or what is in the slot, "DOWN -
  readers ignored", or a pairing's code. Drawn within a quarter second of
  its changing, but not beside a timing. The results and the graph of the
  card before are cleared when the card changes.
- A READER THAT PAIRS ITSELF (Link-protocol.md 6a): the LG TV's reader and
  Vega's cannot listen, so the panel could not ask them - it answered
  their /pair 403. Now POST /pair puts "Type 123456 on LG TV (webOS)" on
  the panel's screen (lit if it was off), 5 minutes; POST /pair/confirm
  makes the token and keeps the pairing on the card. bookmanagerd's
  rules: the same code when asked again, five wrong end it, then none for
  30 s, doubled each time up to an hour. Refused with no card in.
  THERE IS NO SOUND ON SUCH A READER YET: it plays through /slice, which
  is delivery 62's (29).
- /grab IS REFUSED WHILE A CODE IS ON THE SCREEN: port 8000 has no
  password, and the picture would give the code to anyone on the network.
  The same for /format's code, which it did give away until now.
- TO SEE ON A BOARD: the line on both screens, changing as a card goes out
  and in; /down with a reader open (its books unavailable, not gone), /up
  (back within seconds); the LG TV: Look on this network, the panel
  chosen, the code from the panel's screen - covers and text, no sound.

## 28. The signal live on the screen (delivery 61)

The owner 2026-12-18 15:02: "But I also had worse figues there - need an
updating rssi". The figure was read at a test's start and end only: a
panel carried about the room went on saying the old one, and one reading
may be some 5 dB off the next.

- NOW, third line of the screen: "rssi -57 dBm ####. -61..-55". Read each
  second while nothing is sent or read: the mean of the newest three; bars
  (5 from -55, 4 from -60, 3 from -65, 2 from -70 - by that day's bedroom:
  some 0.9 MB/s at -60, 0.1 - 0.3 from -65 down); the lowest and highest of
  the last ten seconds. A GOOD PLACE IS ONE WHOSE WHOLE RANGE IS GOOD.
  Stands still during a test, a book and a fill.
- IT SAYS HOW THE PANEL HEARS THE ROUTER, not how the router hears the
  panel: the speed is the judge (/1/still).
- /log's "joined:" line adds the channel and the last two bytes of the
  access point's address: two different ones for one network name (a
  mesh, an extender) would explain one place giving -56 and far worse.
- TO SEE ON A BOARD: the figure moving as the panel is carried about; the
  channel not 0; switched off and on a few times in one place, whether the
  access point is always the same.

## 29. /slice: a reader's player fed by the panel (delivery 62)

A TV's reader keeps no copy of a book: its text it asks in blocks (/book),
its sound its PLAYER asks itself, as a file of its own - /slice, a part of
the book (an audio file stored in it) by its offset and length, with a
Range for every seek (Link-protocol.md 5, 7, 12b). Without it such a
reader shows a book and is silent.

- BESIDE THE ONE STREAM, not by it: the read-ahead on core 1 is one, for
  the book being sent; a player holds its connection as long as it plays
  and takes nothing for minutes when paused. So a sound has a file object
  of its own, read by core 0 only as lwIP has room (12 KB at most at a
  time, the card's lock held for it), copied by lwIP - paused, it holds
  nothing of the card's. 128 kbit/s is 16 KB a second.
- WHO MAY: the proof in the address (12b: id, session, proof of "link2
  slice <session> <path> <offset> <length>") - the player sets no headers.
  Each asking keeps the session.
- HOW MANY: three at a time for a panel; one reader's fourth ends its own
  that has moved least (a player that seeks leaves the old one), another
  reader is answered 503. Six connections in all on the Presto and the
  Plus 2 W, four on the Pico 2 W. More listeners is memory: 3 KB a
  connection, most of it the request's room, and lwIP's 48 KB heap.
- WHAT IT COSTS A BOOK BEING SENT beside it is not known: small at a
  sound's rate, more while a player fills its buffer at the start. (THE
  OTHER WAY ROUND, what a book cost the sound, was the trouble: 33.)
- TO SEE ON A BOARD: the LG TV (or any reader streaming) plays; how long
  till the first sound, and after a seek near the end of a big book; paused
  five minutes, then on; two readers playing and a third downloading -
  no break in the sound, "nomem" in the book's line of /log.

## 30. What is lost sent again sooner (delivery 63)

4a and 4b (26): the card, the readers and lwIP's memory were never waited
for; the bedroom's air lost something about once a second, and each time
cost some 0.7 s. WHY SO DEAR: lwIP counts its resend time in steps of 500
ms and never waits less than three of them (its spread, sv, does not fall
below 3 - tcp_in.c). A loss that later packets show is mended at once; one
that takes the rest of the window with it waits 1 - 1.5 s, then twice that.

TRIED ON THE PC: the SDK's own lwIP (2.3.1's) with our lwipopts.h, in
simulated time, sending 100 MB to a made-up reader (an acknowledgement each
second packet or 40 ms, at once when one is missing) over a made-up radio.
Short spells in which everything is lost, 2.4 and 0.8 a second, gave
today's two books back with the steps as they were (0.41 and 0.34 for the
0.37, 0.78 for the 0.79), so these rooms were used. MB/s (% of the data
sent twice), the mean of three runs; the heads are the steps:

      | Room                         | 500 ms (was) | 250 ms     | 100 (63)   | 50 ms      |
      |------------------------------|--------------|------------|------------|------------|
      | the ResTouch's of 4a         | 0.41 (1.6)   | 0.64 (1.5) | 0.86 (1.7) | 1.07 (1.6) |
      | the same, another fit        | 0.34 (2.1)   | 0.55 (1.9) | 0.85 (1.9) | 1.00 (2.0) |
      | the Presto's of 4b           | 0.78 (0.7)   | 0.96 (0.8) | 1.27 (0.5) | 1.33 (0.7) |
      | worse, as set B              | 0.16 (3.7)   | 0.29 (3.7) | 0.48 (3.9) | 0.67 (3.8) |
      | by the router                | 1.51 (0.1)   | 1.60 (0.0) | 1.63 (0.0) | 1.64 (0.1) |
      | no loss                      | 1.57         | 1.57       | 1.57       | 1.57       |
      | late, not lost: 100 ms, 1/s  | 1.35 (0.0)   | 1.35 (0.0) | 1.41 (0.1) | 1.43 (0.3) |
      | late, not lost: 250 ms, 2/s  | 1.05 (0.0)   | 1.10 (0.2) | 1.07 (0.9) | 0.99 (1.6) |

100 ms TAKEN: some twice the speed where data is lost, no slower anywhere
tried; 50 begins to send again what was only late. The longest silence in
4a's room fell from 7.5 s to 2.9, in set B's from 10.5 to 4.5 - for a
player that is the gap its buffer must cover.

WHAT ELSE GOES BY THAT CLOCK (read in lwIP 2.3.1's tcp.c): what is never
acknowledged is given up after some 4 minutes, not 19 (ours gives up at 30
s first, a sound's at 30 minutes); a PAUSED player is asked each 12 s, not
each minute, and is given up when 12 askings running are not answered - 2
minutes after it has gone, not 12. One that answers is never given up.

A MADE-UP ROOM, NOT HIS: the spells' length and shape are guesses that fit
two books. TO SEE: 31, the two in turn on one panel not touched.

TRIED (the owner, the Presto alone, NOT in the bedroom but on a desk, "similar
rssi" - -65 at 22:30; 2026-12-18 22:42 - 23:08), /64/still, KB/s in the
order run: 63: 771, 638, 836; 62 (63 with lwIP's 250 put back): 774, 668,
716; 63 again: 857, 827, 822. Means: 63 792 (749, then 835), 62 719 - 63 A TENTH
FASTER, NOT THE HALF AND MORE the made-up room gave (0.78 to 1.27), and
63's own two sets differ by as much: one time in eight luck alone would
give it. The made-up rooms were fitted to the bedroom, so this does not say
they are wrong THERE - still to be tried; but a like signal elsewhere gains
little, and "0.7 s a resend" (26) is not shown: "resent" counts the quick
resends (a later packet showed the loss) and the waited ones alike, and
only for books. How much of a run is silence - what 63 shortens - and how
much the radio going slowly: 31.
NO TEST AT ALL, THE OWNER 23:15: "To change firmware you have to physically
move the device and load new firmware then put it back. It will therefore
never be exactly the same physical test conditions." So 31.

## 31. The resend step changed while it runs (delivery 64)

The owner 2026-12-18 23:15: "The only way to do this properly would be to
have an endpoint that altered the value for TCP_TMR_INTERVAL".

/resend says the step, /resend/N sets it (N in ms, even, 20 to 1000; 100 at
each start; not while a book is sent or the card filled). 500 is lwIP's own
(all before 63), 100 is 63's.

HOW, the SDK not touched: tcp.c only divides by TCP_SLOW_INTERVAL, so that
may be a variable (main.c's tcp_step_ms). TCP_TMR_INTERVAL stands in a
constant table in timeouts.c and may not: lwIP's own timer is put out of the
way (once an hour) and main.c's tcp_clock calls tcp_tmr twice a step.

EACH TIMING SAYS WHERE ITS TIME WENT, a line after its own in /log: "waits:
steps of 100 ms; silent 12 times, 3.4 s, the longest 0.90 s; resent 45 at
once, 12 after waiting". Silent: nothing acknowledged for 100 ms or more. At
once: a later packet showed the loss. Only what is silent can be gained by
the step; the rest is the radio's own speed.

SEEN ON THE PC: the code cut out of main.c, in 30's simulation with the real
lwIP - the same speeds as with the step compiled in (six runs each: 0.40 and
0.40, 0.89 and 0.89 in 4a's room; 0.76, 1.25 in 4b's; 0.16, 0.49 in set B's;
1.57 with no loss), the longest silence the true one; the step changed each
1 and 10 s under a download, which ended well; fourteen addresses, good and bad.

THE TEST: 16 MB runs, the step changed before each and the order turned
round each time (500 100, 100 500 ...), so a room that gets better or worse
does so for both; the panel not touched from the first to the last.

THE SCRIPT, for PowerShell; $p is the panel's whole address
("http://...:8000"). Each line: round, step, KB/s, rssi at the run's end, the
"waits:" line. Its sleeps let the panel close one connection before the next.

    $runs = foreach ($i in 1..12) {
        $order = if ($i % 2) { 500, 100 } else { 100, 500 }
        foreach ($step in $order) {
            curl.exe -s "$p/resend/$step" | Out-Null
            Start-Sleep 2
            $speed = [double](curl.exe -s -o NUL -w "%{speed_download}" "$p/16/still")
            Start-Sleep 2
            $log = curl.exe -s "$p/log"
            Start-Sleep 2
            $line = "$($log | Select-String ' MB in ' | Select-Object -Last 1)"
            $why = "$($log | Select-String 'waits:' | Select-Object -Last 1)"
            $rssi = [int][regex]::Match($line, 'rssi (-?\d+)').Groups[1].Value
            $run = [pscustomobject]@{ Step = $step; KBs = [math]::Round($speed / 1000); Rssi = $rssi }
            Write-Host "$i  $step  $($run.KBs) KB/s  $rssi dBm  $why"
            $run
        }
    }
    $runs | Group-Object Step | ForEach-Object {
        $kbs = ($_.Group | Measure-Object KBs -Average).Average
        $sig = $_.Group | Measure-Object Rssi -Average -Minimum -Maximum
        "{0} ms: {1:n0} KB/s, rssi {2:n1} ({3} to {4})" -f $_.Name, $kbs, $sig.Average, $sig.Minimum, $sig.Maximum
    }

RUN BY THE OWNER, 2026-12-18 23:35 - 23:45: the Presto (64) in the bedroom,
in the best of its places there, -57 to -59 dBm (a mean of -58 for both),
12 rounds of 16 MB. 64 IS SEEN ON A BOARD.

      | Step   | KB/s, mean | All the time | Silent         | Outside it | At once | Waited | Longest silence, runs with a wait |
      |--------|------------|--------------|----------------|------------|---------|--------|-----------------------------------|
      | 500 ms | 871        | 238 s        | 27.6 s (11.6%) | 956 KB/s   | 31      | 15     | 1.35 s a run, 1.51 at most        |
      | 100 ms | 913        | 223 s        | 14.9 s (6.7%)  | 969 KB/s   | 37      | 19     | 0.35 s a run, 0.53 at most        |

THE SILENCE IS HALVED (signs of the twelve pairs turned every way: one time
in 23 by luck) and the longest is a quarter of what it was - for a player,
what counts. THE SPEED: 100 ahead in 8 rounds of 12, 5% in the mean - one
time in four by luck alone, so not shown; and there was at most an eighth
to gain. WHAT IS LEFT IS THE RADIO: outside the silence both send at 0.96
MB/s, by the router 1.6 - 1.7. No step mends that. 100 STAYS the start's
value; 50 could gain a few hundredths here at most.

AND THE RESTOUCH (71), 2026-12-19 13:10 - 13:20, the bedroom, -63 to -70 dBm
(a mean of -67 and -68), "signal varies a lot", the same 12 rounds. Its place
was not the bad one of the day before: 0.9 MB/s, not 0.15.

      | Step   | KB/s, mean | All the time | Silent         | Outside it | At once | Waited | Longest silence, runs with a wait |
      |--------|------------|--------------|----------------|------------|---------|--------|-----------------------------------|
      | 500 ms | 884        | 239 s        | 35.0 s (14.6%) | 986 KB/s   | 28      | 18     | 1.38 s a run, 1.69 at most        |
      | 100 ms | 872        | 235 s        | 18.5 s (7.9%)  | 931 KB/s   | 41      | 17     | 0.42 s a run, 0.56 at most        |

THE SAME AS THE PRESTO'S: the speed alike (500 ahead in 7 rounds of 12: luck),
the silence about halved (by itself one time in 7 by luck), THE LONGEST PAUSE
1.4 s to 0.4 - one time in 157 by luck. A player feels the pause. 100 STAYS;
SETTLED, no more runs.

## 32. The WiFi set from a phone (delivery 68)

13's plan, made. /factory-reset: 40.

JOINING (setup.c): a scan, then the known networks it saw, the strongest
first; then those whose names were typed (perhaps hidden); last the one of
wifi.cmake. None joined: the hotspot. A link lost while running: two minutes
of that first - a router restarting. With the hotspot up and no phone on it,
a scan every 45 s, and a known network that is back is joined.

THE HOTSPOT: "PicoPanel-setup-" and four digits of the board's own chip
number; WPA2, its password ten characters, new each time. The screen: a QR
code that joins it, its name and password in letters. Once a phone has an
address: a second code, http://192.168.4.1/ and the four digits - another
panel says whose it is -, and the address in letters. DHCP, DNS and the page
answer on the hotspot alone (portal.c). Every name is the panel, so a
device's own question whether it is online is answered with a redirect; only
Apple's private relay is said not to exist.

THE PAGE: portal_page.html (edit that, then tools/make_page.py). The networks,
one typed by name, the password, the panel's nick, the networks known with
"Forget". The time zone goes along as a POSIX rule worked out in the browser
from its own clock. Nothing is kept until it has worked.

KEPT IN FLASH (store.c): eight networks and the zone, in two sectors in turn,
the second and third from the end; a SHA-256 over each. The last sector is
written by every .uf2 (the RP2350's E10): seen in build 66's - blocks at the
start and one at the very end, nothing between. "Forget" writes both, so the
password is in neither. The screen is dark while it is written.

/setup on port 8000 restarts into it whatever is known; ten minutes with no
phone, or the power off and on, and the known networks are joined again.

SEEN ON THE PC - setup.c, portal.c, store.c as they are, with the SDK's lwIP
and lwipopts.h on a TAP device, the radio made up, gcc's address and
undefined-behaviour checks on:
- Chrome as the phone: the redirect from Apple's address, the networks, a
  short password, a wrong one, the right one, "Joined"; a hidden name; a
  network forgotten (its password in neither sector); a house's network with
  the hotspot's own addresses (192.168.4.x).
- DHCP: an address kept, renewed, refused when it is another network's; 3000
  broken messages, 3000 broken DNS questions, 400 broken HTTP requests, 12
  idle connections - it went on answering.
- The strongest network with its password changed, then the next; the router
  back after 45 s; the hotspot after 122 s of a lost link; a damaged sector,
  the one before used.
- Both screens' drawing cut out of their files: the four pictures read back by
  OpenCV's QR reader.
- The zone's rule for the 418 zones Node knows, against clock.c, every 6.5
  hours to the end of 2033: 417 right, Cuba's as this year's data has it.

NOT SEEN: the radio (the hotspot and a scan or a join at once), the flash
written with core 1 standing still, the Presto dark and lit again, any phone.

### Seen on the Presto, 2026-12-19 01:27 - 01:32 (its /log and /grab)

Build 68 starts and joins ("0 networks kept", "joined with network 0 of those
known"), the card mounted by the driver without the SDIO half, 2.24 MB/s from
it while a book was sent; a book's blocks to the SHIELD at 0.56 - 0.99 MB/s.
The start's scan took half a second and saw ONE network: whether the setup's
page lists them all is to be looked at. /setup not tried yet.

### To see on the Presto, in this order

$p is the panel's address, "http://...:8000". THE WAY BACK at any point:
power off and on - the known networks and the built-in one are tried.

1. IT STARTS AND JOINS as before. /log: "store: 0 networks kept in the
   board's flash", "joined with network 0 of those known" (0: the built-in).
2. THE CARD, its driver without the SDIO half: a book played, `/64/read` as
   fast as before (2.4 MB/s).
3. `curl.exe $p/setup` - the panel restarts and shows the first code. The
   iPad's camera on it, "join". DOES THE PAGE OPEN BY ITSELF? If not: the
   second code. Choose the network, its password, Join.
4. The screen: "Connecting to WiFi", dark for a moment, "Joined your WiFi",
   then its usual one. /log: "setup: joined, and kept", "store: written - 1
   networks kept", the zone.
5. `curl.exe $p/reset` - /log: "joined with network 1 of those known".
6. /setup again with the Pixel: a wrong password first - the page and the
   screen say "Password refused" (or "Connection failed") -, then the right.
7. /setup once more and nobody there: after ten minutes back on the WiFi.
8. LAST, build 68 loaded again over itself: /log still says 1 kept.

## 33. The sound first (delivery 69)

THE SHIELD'S READER, 2026-12-19 01:29, build 68 at -71 dBm: Play pressed, the
reader frozen, then closed by Android ("Crashed reader"). The fault is the
reader's (handoff-epubunum.md 9: it opens a streamed sound in its window's
thread). But two things of the panel's made it worse, or could not be seen:

- A COPY TOOK TWO THIRDS OF THE AIR. The reader copies the whole book into its
  cache beside the sound. A book may have 16 segments on the way, a sound 8:
  on a slow link each got its share of that.
- /log said only that a sound was asked for - not whether any of it came.

NOW (link.c):

- WHILE A PLAYER WAITS for its sound, a whole book has one segment on the way
  and crawls: not stopped, so its reader does not give it up. A player waits
  when its TCP window is open - half the widest it was, 8 segments at most.
  One that has enough, or stands paused, lets its window shut, and the book
  goes on at full speed until it opens. A player that went away without a word
  is not waited for after 3 s.
- NOT HELD BACK: a block of a book (/book with a length) - the text being read
  comes that way. So the reader's preparing of other books, by blocks too,
  still takes its share.
- IN /log, A SOUND'S LINES: asked for (once, its seeks are counted); "has
  enough for now" with the KB, the seconds and how soon the first came - or
  "STILL WAITS" after 5, 15, 30 and 60 s; and, 10 s after nobody asks for it
  any more, "over": KB taken, the time waited for them, how often it was
  asked, the longest wait, the card's longest read. A book's end says how long
  it was held back.

SEEN ON THE PC - link.c as it is, with the SDK's lwIP and lwipopts.h on a TAP
device, the card made up, the radio one queue at a set speed that loses
packets; gcc's address and undefined-behaviour checks on. The time to a
sound's first megabyte:

      | The link          | alone  | with a copy, 68 | with a copy, 69 |
      | 320 KB/s, 1% lost | 3.6 s  | 8.5 s           | 4.1 s           |
      | 150 KB/s, 3% lost | 8.5 s  | 16.3 s          | 10.2 s          |
      | 960 KB/s, .5% lost| 1.2 s  | 2.7 s           | 1.6 s           |

One run each. Also: a player paused, the copy at 267 KB/s of its 293; playing
at 64 KB/s for 10 s beside it, never late; seeks; a short sound to its end;
two readers; a player that vanished, the copy back at full speed after 3 s;
60 s of seven callers asking, seeking and breaking off at random - the sound
and the copy right after it, no file left open. Every byte compared.

SEEN ON THE PRESTO, 2026-12-19 11:41 (a poor place on purpose, -68 dBm; the
reader's 0.0.812, whose window lives now; more in 35): /log's sound lines; a sound waited
28.5 s, some of it for what the blocks of the same book took (34). A real
radio shares the air otherwise than the PC's one queue does.

TO SEE (the Presto where it was at 01:29, $p its address): a book the SHIELD
holds no copy of, streamed, Play; then `curl.exe $p/log`. THE READER MAY STILL
FREEZE until it is mended. What counts: "has enough for now", after how long -
or "STILL WAITS" and how many KB.

## 34. A reader that goes away; a block beside a copy (delivery 70)

TWO REPORTS OF THE OWNER'S, build 69 on the Presto, 2026-12-19:

### The restarts (11:27:54, 11:55:51: "happened when I exit Android app")

"A CRASH on core 0 ... A STACK OVERFLOWED ... core 0 at lwIP", and above it the
same five lines of a book broken off three times over. WHY:

- A reader that goes away answers every segment still on its way with a reset:
  up to 16.
- The first one ended the book, inside lwIP's callback: the log, the graph,
  the screen - and the screen's signal line asked the radio (cyw43_ioctl).
- While it waits for the radio's answer, the driver hands lwIP whatever
  packets come (cyw43_do_ioctl, cyw43_ll.c): the next reset, of a connection
  lwIP had not yet taken out of its list (it calls the error callback first,
  tcp_in.c) - ended again, the radio asked again, one deeper each time. 4 KB
  hold some four of them.

OLDER THAN 69: 68's link.c does the same on the PC, and the way is delivery
24's. A reader that says goodbye (a Cancel: "stopped by the reader") was not
enough; an app closed mid-copy is.

NOW: a book's end is told by link_poll, outside lwIP (link.c's ended); a
timing's end by the main loop (main.c's report_due); the screen never asks the
radio, the main loop does, each second; and a guard, should something yet ask
from inside: a packet that comes inside another is dropped and said in /log
("wifi: N packets came inside another" - main.c's
__wrap_cyw43_cb_process_ethernet, by the linker's --wrap).
A book's end takes some 1.5 KB of core 0's stack (reckoned from the program);
the deepest of all is start_link's 3.7 of the 4, as before.

### "Not opened ... 503" (11:42:28)

A book streamed, closed, opened again at once: the reader's copy of it into
its cache went on, and the panel has ONE read-ahead stream - the copy's, for
13 minutes. The block the reader asked was held 5 s and refused. NOW a block
(/book with a length) asked while the stream has another to send is sent
BESIDE IT, from a file of its own, as a sound is (/log: "- beside the book
being sent"). Two whole books at once: the second still waits 5 s, then 503.

WHO GIVES WAY (segments on the way at most):

      | Being sent                      | alone | a player waits | a block beside it |
      | A sound                         | 8     | 8              | 8                 |
      | A block                         | 16    | 4              | -                 |
      | A block beside a copy           | 8     | 4              | shared            |
      | A whole book                    | 16    | 1              | 1                 |

SEEN ON THE PC (33's bench; the radio's question played in the callback's
place, packets let in while it waits):

- a reader gone with 16 segments on the way, six times: 68 and 69 end one book
  up to 17 deep; this build 1 deep, six ends told for six.
- a block asked beside a copy at 350 KB/s: 69, 503 after 5.1 s; this build 1.5 -
  2.0 s for 375 - 524 KB, the copy at full speed after, every byte right.
- a sound, two blocks and a copy together at 960 KB/s; 33's tests again, the 60
  s of abuse too.

NOT SEEN: a board. main.c's part (the guard, the timing's end) does not run on
the PC.

TO SEE on the Presto: 1. a book streaming on the SHIELD, its copy going ("cache:
keeping a copy"), the app closed - the panel stays up, /log has "broken off"
ONCE; three times over. 2. The 11:42 case: play, stop, the same book at once -
it opens. 3. /8/still - its line has an rssi.

SEEN, build 70 on the Presto, 2026-12-19 12:18 - 12:20 ("70 went much better"):
a book opened, closed and opened again while its copy went - the blocks "beside
the book being sent"; the app closed while it played - "stopped by the reader"
once, no restart, nothing caught by the guard. NOT YET: the app closed with the
copy at FULL speed, as at both restarts - here it crawled, and little was on
its way to be reset.

## 35. The first setup from a phone; a sound at a book's speed (delivery 71)

### The setup, seen on a board for the first time

BUILD 70 ON THE RESTOUCH, 2026-12-19 12:29, with the Pixel 10a (the owner
12:34: "works but needs some attention"; 12:39): the first code scanned, the
panel's second code shown, the page opened BY ITSELF a little later, the
network joined in 5 s, kept, the time zone right. The iPad: not yet. What was
wrong, and what is done:

- IT SHOULD NOT HAVE COME AT ALL. The network built in was there (joined two
  minutes later), and two scans saw 0 and 1 networks: one sweep of the chip's
  takes half a second and misses much. The Presto too (12:40: "did that too but
  eventually went to normal" - the hotspot's look for the known ones, 45 s
  later). NOW a look around is up to 6 sweeps put together, every other one
  listening only, ended early (2 at least) when a network known was seen; a
  second round when one was seen but not joined, or nothing at all was seen.
  With the hotspot up 4 sweeps, each 30 s while no phone is on it.
- "AFTER JOINING IT TOOK A WHILE FOR PORTAL TO GO AWAY": 15 s, the longest
  wait for a page that never asked. LIKELY (not measured on the phone): the
  radio has one channel; the hotspot began on 3, the network was on 1, and at
  the join it took the hotspot along - the phone lost it. NOW the hotspot
  begins on the strongest network's channel (1 - 11), the page asks with a
  shorter patience, and the panel waits 7 s at most, 1.5 s once the page knows.
- "Look again" on the page waits for the whole look (some 3 s).

SEEN ON THE PC (32's bench; the radio made to miss networks, and to drag the
hotspot): each sweep missing a known network 65 times in 100, 70 put up the
hotspot at 4 of 16 starts, this build at none, joined after 3.2 - 3.9 s (70:
2.5 - 3.2 when it did not miss). Joined, then the hotspot off: 70, 15.0 s, the
page told after 12.4; this build, the page told and the hotspot off within 1 s.
With nothing known in reach the hotspot comes some 4 s later than 70's.

### A sound at a book's speed

70's /log on the Presto: the sound at 0.42 - 0.50 MB/s for 97 s, the copy at
0.99 the second after it. THE PANEL'S OWN LIMIT: 8 segments on the way for a
sound, 16 for a book. And the player went on loading, 45 MB, hours of sound -
the copy crawled 64 of its 65 s, for a player that "never had enough" while
the owner was listening.

- NOW (8 beside a book at full speed since 75: 38) 14 segments for the sounds together, one alone has them all (16 and a
  copy's fill lwIP's 48 KB).
- A SOUND IS FIRST for 4 MB from each asking, 24 MB when the asking is at the
  file's beginning or near its end, where an .m4b has its index; then it shares
  with the copy. (A guess to be checked: /log now says where the player asks -
  "the sound asked from X of Y MB", the first 8 times.)
- The lines' words: "still takes all that comes", not "STILL WAITS".

SEEN ON THE PC, the link slowed as the Presto's was (25 ms there and back, 1.1
MB/s, .3% lost), one run each:

      |                                  | 70     | 71     |
      | 10 MB of sound, alone            | 19.4 s | 11.7 s |
      | its first 2 MB, beside a copy    | 3.9 s  | 2.8 s  |
      | 10 MB of index, beside a copy    | 18.6 s | 12.9 s |
      | the copy beside a sound playing  | 65     | 407 KB/s over 10 MB |

NOT SEEN: a board.

TO SEE: 1. /reset three times on each panel: no hotspot, /log's "scan: N
networks seen in M sweeps". 2. /setup with the iPad - does the page open by
itself - and how long the portal stays after "Joined". 3. The same book on the
SHIELD: how long till the sound; /log's "asked from" lines. 4. The app closed
with the graph tall (34).

SEEN, build 71, 2026-12-19 13:15 - 13:20: the Presto's ordinary start found its
network in 2 sweeps, 1.7 s; /setup's look 4 networks in 6 sweeps, 5.3 s; the
ResTouch's settings kept over a power cut (12:59, 70). The setup with the iPad:
36.

## 36. The setup in two steps (delivery 72)

THE PRESTO, build 71, with the iPad (the owner 2026-12-19 13:22: "very clunky
setup but it worked"; 13:25: "It joined but I had to open settings to actually
get the setup page"). Its /log: the hotspot up at 12.7 s, the iPad on it at
132, Join pressed at 217, joined at 222, the hotspot off at 229.

- AN IPAD OR IPHONE THAT JOINS BY ITS CAMERA'S CODE OPENS NO PAGE; its Settings
  do. Not ours to mend: the same is told of other makers' devices (WiFiManager's
  issue 1015). The Pixel: the page came by itself "as I remember" (13:26 - to be
  tried again). The panel's second code was there for it, under "Phone
  connected. If no page opens, scan this code too" - and was passed over.
  NOW: "Step 1 of 2: scan this with / a phone or tablet to join it", then "Step
  2 of 2: scan this too / to open the setup page".
- THE HOTSPOT WENT AFTER 7 s, the longest wait: the page never asked again,
  though 71's hotspot began on the strongest network's channel. WHY IS NOT
  KNOWN. NOW nothing waits for the page: 2.5 s at most, 1 s once it knows; the
  panel's screen says "Joined your WiFi", and the page says beforehand to look
  there. A page that loses the panel says what that most likely means after 3
  tries, and asks on: after a wrong password the hotspot answers again.
- /log says how far a phone came: "the device asks whether it is online - sent
  to the page", "the page is opened" (" - by the second code"), the hotspot's
  channel, and at the end "the page knows" or "the page did not ask".

SEEN ON THE PC (32's bench, Chrome): the whole walk again; the hotspot made deaf
at the join, as on both devices - the hotspot off 2.5 s after it joined, the
page's words; a wrong password told on the page.

NOT SEEN: a board. WHETHER THE SECOND CODE OPENS THE PAGE ON THE IPAD is the
thing to see: an iPad that thinks itself behind a portal may not let its
browser out.

TO SEE: /setup with the iPad, the two codes one after the other, Settings not
touched; then with the Pixel, the second code only if no page comes; /log.

SEEN, build 72 on the ResTouch, 2026-12-19 14:17: "store: 1 networks kept"
after the new firmware was loaded - the two sectors are left alone -, its
network found in 2 sweeps, 1.8 s. The two steps with the iPad: not yet.

## 37. Plain audiobooks listed (delivery 73)

The owner 2026-12-19 14:24: an .m4b put on the ResTouch's card "isn't listed";
14:27: "reader (the delphi one anyway) can now handle m4b and mp3 ... They
should be listed and reader will deal with them" (his reader's code for it not
pushed yet). Until now .epub alone was listed, and nothing said a file was not.

- .m4b AND .mp3 (any case) are in the catalogue, /books, /book and /slice as an
  .epub is; catalog.c's catalog_type is the one place that chooses. /books says
  nothing of the KIND: the reader knows it by the name's end.
- Types: /book whole audio/mp4 or audio/mpeg; /slice without type= the same (an
  audio file inside an .epub: audio/mp4, the link's own).
- The sound is asked by /slice from 0 with the file's whole size; 35's rules
  hold (first until 24 MB at its beginning or end, 4 MB elsewhere).
- /log names files that are not listed (8 of a scan, the panel's own not) and
  counts them: "1 other file not listed - only .epub, .m4b and .mp3 are".
- EVERY .mp3 IS A BOOK OF ITS OWN: a folder of 60 parts is 60 entries. Whether
  the reader folds them, or the panel should, is open. (Since 118 the panel counts
  and shows such a folder as one book; /books is as here - 69.)
- A READER THAT DOES NOT KNOW THEM (Vega, webOS, a Delphi one from before) is
  given them too, and will fail to open one.

SEEN ON THE PC: the names; the types and the bytes from link.c, whole, by Range
and by blocks. NOT SEEN: a board; a reader.

THE READER'S SIDE, read in epubunum's 0.0.815 (e126f1c, 2026-12-19 14:28; its
notes/ui-audio-only.md), delivery 74: it takes .m4a too - so does the panel now.
It folds many .mp3 files of one folder into one book itself - so the panel does
not. AND IT CANNOT PLAY ONE FROM A PANEL YET: OpenAudioBook reads a file of its
own device (TAudioBook.Create, FileExists), so a panel's audiobook is in its
library and opened says "the file is not there". That is its slice 3; what the panel gives
for it: handoff-epubunum.md 11.

## 38. The sound and lwIP's memory (delivery 75)

THE PRESTO, build 74, 2026-12-19 14:50, its /grab (the owner 14:53: "I streamed
a bit of the hobbit then returned to library - it's still streaming"): the
reader's copy of the whole book, 105 of 568 MB, 0.88 MB/s - the reader's to stop,
and he has it stopped there (14:56). BUT "nomem 3516" in 127 s, its columns
marked m: 71's DOING.

- 14 segments of a sound (20 KB, copied) and a book's 16 (23 KB) all but fill
  lwIP's 48 KB heap; a player left open, or paused, HELD its 20 KB; a /grab or
  /log beside them had none.
- A SOUND'S WRITE THAT GOT NO MEMORY was tried again each time round the main
  loop, 12 KB of the card read each time for nothing.

NOW: beside a book at full speed the sounds have 8 segments, as in 70 (14 while
the sound is first, the book then at 1; 14 with no book); never more than the
player's window takes and one segment; the heap is asked before the card is
read, 6 KB of it left to others - less is sent, or it waits.

SEEN ON THE PC (33's bench, 35's slowed link; a sound playing, then standing
still, beside a copy); 40 KB stands for a /grab's share taken:

      | Heap  |    | Requests refused | The copy beside the paused player |
      | 48 KB | 74 | 0                | 793 KB/s                          |
      | 48 KB | 75 | 0                | 895 KB/s                          |
      | 40 KB | 74 | 24025            | 0                                 |
      | 40 KB | 75 | 10               | 974 KB/s                          |

The sound at its start as in 71 (2 MB in 2.7 s beside the copy); later, when
both share, 12 MB in 26.6 s for 74's 20.6, the copy the faster for it - 0.45
MB/s is some thirty times what a sound plays at. 33's, 34's and 35's tests again.

NOT SEEN: a board. TO SEE: a book streamed beside its copy, a /grab or two:
"nomem" 0 or a few.

SEEN ON BOTH PANELS, build 75, 2026-12-19 15:10 - 15:21 (the owner's logs and
/grabs; both books audio only): "nomem" 0 - on the Presto with a /grab in the
middle of the copy too; the copy stopped with the return to the library, the
sound's player let go with it ("over" comes 10 s later by SOUND_OVER_MS).

## 39. An .m4b's index and the player's first connection (delivery 76)

THE SAME LOGS: the first sound waits for the index at the file's end. A player
asks from 0, then from the index's place, and takes ALL of it first:

| Panel | Index | Sound asked | Its rate | The copy begun (10 s after the sound) |
|---|---|---|---|---|
| Presto | 7.4 MB | 15:16:06 | 0.68 MB/s | 15:16:29: so 13 s to the sound |
| ResTouch | 6.0 MB, taken TWICE as it looks | 15:10:17 | 0.60 MB/s | 15:10:48: 21 s |

Copies on the same panels went at 1.2 - 1.4. WHY (the PC; the boards' logs do
not say which connections stood open): the first connection, left open and not
read, counted as a sound that shares, so the index had 7 segments of 14.

NOW (pump_slice, slices_taking): only sounds whose player takes more share.

SEEN ON THE PC (33's bench, 35's slowed link), 6 MB from the end:

| Left open before it | 75 | 76 |
|---|---|---|
| 0 | 7.0 s | 7.0 s |
| 1 | 13.0 s | 7.0 s |
| 2 | 25.1 s | 7.3 s |

33's - 35's and 38's tests again: bytes right, no fault.

NOT SEEN: a board. TO SEE: "still takes all that comes after 5 s" nearer 1 MB/s.

## 40. /factory-reset (delivery 77; the plan: 13)

    curl.exe -s http://PANEL:8000/factory-reset          a code on the panel's screen
    curl.exe -s http://PANEL:8000/factory-reset/NNNN     within 60 s: does it

and "Factory reset" at the end of the setup's page, for a panel on no network:
no code there, who is on the hotspot read its password off the screen.

IN THIS ORDER (factory.c): the readers told goodbye, nothing of theirs open;
"RESETTING in 5 seconds" counted down, NOTHING ERASED UNTIL IT IS OVER - the plug
pulled stops it; the card looked at; picopanel-link.txt erased (id, name, nick,
pairings), then the catalogue; the screen dark; both sectors of the flash
(networks, time zone); the restart.
- THE CARD FIRST: taken out or refusing, the reset STOPS with the networks as
  they were, says why on the screen and the page, and the link goes on (the
  settings written back from memory when they are gone).
- picopanel-link.txt.new TOO, AND BEFORE IT: a write cut short leaves one, and
  card_read_text takes it - the old id and pairings would have come back.
- THE SETUP FIRST after it, A POWER CUT OR NOT: not by the restart's note alone
  but by the flash, "something was kept once and no network is now"
  (store_emptied). Ten minutes with no phone, then the built-in network. So
  too when the last network was forgotten on the page; not on a board nothing
  was ever kept in.
- A code of /format's does not do a reset, nor the other way; one try each.
- 409: no card, a book being sent, the card filled or about to be formatted.

NOT GONE: the books; the firmware with wifi.cmake's network IN IT (a panel to be
given away needs a build without); /log until the plug is pulled (it has the
readers' names and the books'); older copies of picopanel-link.txt in the card's
free space - each save leaves the one before there. Their pairings open nothing
on the panel, whose id is new; only writing the whole card takes them away.

SEEN ON THE PC: the setup's page in Chromium over setup.c, portal.c, store.c and
factory.c as they are: the reset; no card, busy, a card that refuses, one
changed in the countdown - stopped, the networks still there; nothing of the
networks in either sector after; the next start in the setup with the built-in
network in reach, a network set there joined at the start after. A second press
in the countdown was kept for later - a stopped reset would have begun again;
refused now. card.c's erasing over the real FatFs (FAT32 in memory): gone, the
.new too; the power cut at each of its 13 writes: the settings there or not,
never an older .new, the book beside them whole. main.c's codes: one try, 60 s,
not for the other. 32's and 34's tests again.

NOT SEEN: a board - so the screen, the link's goodbye, the restart.

TO SEE, NOTHING ERASED (the first try):
1. /factory-reset, then /factory-reset/0000: refused (403).
2. /factory-reset, the right code, THE PLUG PULLED at 3: it starts as it was,
   its networks, name and pairings there.
THEN, WHEN THE OWNER SAYS SO (picopanel-link.txt copied off the card first: put
back, the id and the pairings are as before):
3. The right code, left alone: 5 to 1, dark, the setup's first code. /log, once
   it is on the network again: "restarted after a FACTORY RESET".
4. The reader: the old panel away, a new one with another name, to be paired.

SEEN, THE FIRST REAL RESET (the Presto, build 77, 2026-12-19 16:25, its /log): a
wrong code refused, the right one counted down, the card's and the flash's parts
erased, "restarted after a FACTORY RESET", the setup first, a new id made, the 9
books listed again. The setup after it went badly: 41.

## 41. The setup on an Android phone (delivery 78)

THE OWNER 16:30: "Captive portal won't load on pixel 10a"; 16:35, with the /log:
"That was a mess". From the panel's start: +39 s the device's "am I online?" is
answered with the redirect; the phone on the hotspot until +264 s, and NOT ONE
REQUEST FOR THE PAGE, by the code or its address; a phone again at +366, the page
at +420, joined at +468.

WHY, most likely (not seen on the phone itself): Android keeps mobile data as
its network for all apps while a WiFi has no internet; only its own "Sign in to
network" page is tied to the WiFi. The second code opens the BROWSER: it looks
for 192.168.4.1 over mobile data. 72 told every phone to scan it; with 70 the
Pixel's own page had come by itself.

NOW: the panel sees an Android device by the name it asks (connectivitycheck. -
not by /generate_204, which Chrome asks for everywhere) and shows it no code but
words: pull down, tap "Sign in to network"; not there: mobile data off, the
address. Others have the code as before, "or, mobile data off, open:". /log says
"(an Android one)", and says it anew for each phone.

SEEN ON THE PC: both kinds one after the other, a wrong password, the join; 40's
test again. NOT SEEN: a board, a phone.

TO SEE: /setup (nothing is erased by it), the Pixel with mobile data ON: the
words on the screen, and does "Sign in to network" open the page? The iPad with
the second code.

## 42. Touch (delivery 80)

FOR the network typed on the panel itself (wifi-network.md 7): can keys of 7 mm
be hit, on either panel? Nothing of it runs until asked for:

    curl.exe -s http://PANEL:8000/touch         the test
    curl.exe -s http://PANEL:8000/touch/aim     the ResTouch calibrated again first
    curl.exe -s http://PANEL:8000/touch/stop    over (or two minutes untouched)

- THE RESTOUCH IS CALIBRATED FIRST, once: four crosses, a fifth to prove it
  (within 12 pixels, 2 mm). Kept in the board's flash behind the networks, whose
  place is as it was - firmware from before 80 reads them, and 80 theirs. NOT
  gone with /factory-reset: it is the glass's, not the owner's. A board with a
  calibration and no network ever is not taken for a reset one (store_emptied).
- THEN KEYS, as the keyboard will have them, and a line to type with every letter
  in it. The key under the finger lights up; it counts when let go, so a finger
  may slide to the right one. /log: how many of 36 were right, how far the middle
  press was from its key's middle (a panel that is off), the farthest, the wrong
  ones each. The line is given, no secret. THE KEYBOARD TO COME MUST NOT LOG KEYS.

THE CHIPS (touch.c): the Presto's on I2C at 0x48, read as Pimoroni's own driver
does (looked up 2026-12-19; not their code): pixels, nothing to calibrate. They
call it an FT6236, whose address is 0x38 as a rule: its numbers are in /log. The
ResTouch's XPT2046 on the LCD's and card's SPI: the bus taken for a quarter of a
millisecond, only while the foils touch, at 2 MHz, the card's clock put back.

ALSO NEW: a picture drawn by who asks for it (screen_paint, canvas.c), on both
screens, only its changed rows drawn again: what the keyboard will be drawn with.

SEEN ON THE PC (touch.c, touchtest.c, canvas.c, store.c as they are, over made-up
chips with noise, a lean, swapped axes): a touch too short, one that slid, a
cross missed - each said, and the calibration right after it; the test typed;
the chip dying under the finger - over by itself; the calibration there after a
restart, with a network, after a reset. 40's and 41's tests again.

NOT SEEN: a board - nothing of either chip has been.

TO SEE: 1. "/touch" on both: "touch: the Presto's chip answers" in /log; the
crosses on the ResTouch. 2. The test typed twice, finger and pen: the two "keys
right" lines. 3. On the ResTouch with a book being sent: does it go on, and is
the touch still right?

## 43. The keyboard (delivery 81)

THE OWNER 17:10: "Make the keyboard mode like an android / ios one - familiar".
/touch (42) has it now in place of its plain keys; the WiFi's screens will use
the same one (keys.c). AS A DARK PHONE'S:
- the digits always there (Android's does so for a password), the letters, shift
  and delete at the ends of the third row, ?123, comma, the bar, the stop, and
  the ending key with the caller's word ("Next", "Join");
- the key comes up large over the finger; it counts when let go, so a finger may
  slide to the next; shift twice quickly: capitals; delete at once, then again
  and again while held;
- ONE LAYER OF SIGNS, not a phone's two: the first seventeen as on Android's,
  with < and > beside the bar. All 95 plain characters in two layers;
- no long press for other letters: a WiFi password has none;
- quick typing on the Presto, the next finger down before the last is up: both
  keys count (a place that jumps by a key in 8 ms is another finger's). The
  ResTouch's foils feel one place only: one finger at a time there.
IT KEEPS AND PRINTS NOTHING of what is typed; the test prints its own given lines.

THE LETTERS: Roboto Medium, Android's own (Apache 2.0: licenses/roboto.txt), as
smooth pictures at four sizes, 48 KB of flash (tools/make_font.py; screen_label).
Plain characters now; the same tool can add accented, Greek and Russian letters
for networks' names (wifi-network.md 3).

THE TEST types six lines, the last two as passwords may be ("Wifi-2026",
"a#B{7}!"). Wrong letters are red, delete mends them, "Next" goes on when the
line is right. /log: characters right at once, how long, how far off.

SEEN ON THE PC (keys.c as it is, both sizes): every letter and sign; shift, twice,
after a while; slides; delete held; the second finger; presses above and beside
the keys; 42's tests with the new lines. Its pictures looked at.

NOT SEEN: a board, a finger. TO SEE: 42's list, with this.

## 44. The WiFi set on the panel itself (delivery 82)

THE FALLBACK (the owner 16:41), its limits in wifi-network.md. The setup's first
code now says "Step 1: scan with a phone / or touch here to type it in" - when a
touch chip answers; else as before. Touched:
- THE RESTOUCH'S FIVE CROSSES FIRST, once (aim.c, which /touch uses too). A
  calibration not proved is taken out of memory again: before, one given up
  half way would have been kept with the next thing saved.
- THE LIST: five a page, the strongest first; a lock, four bars, "saved", "open".
  Back, Look again, Type a name (a hidden network).
- A SAVED ONE, and an open one, is joined by the one touch. Else the password on
  the keyboard, SHOWN; refused, it is there again to be mended.
- The joining, the keeping and what follows are the phone's page's (join_chosen).
  The hotspot goes on meanwhile: a phone that asks something has its way.
- Three minutes untouched: the codes again.
- Names: plain characters; "?" for others; "Name not shown here" when little else
  is left. Nothing typed is printed, all is wiped at the end.

NOT IN IT: the time zone (the one kept, else the UK's), a nick, WPA3 alone, the
64 digits of a key.

SEEN ON THE PC (setup.c, portal.c, store.c, touch.c, aim.c, wifiui.c, keys.c as they
are, a made-up radio, finger and both screens): the crosses; a name touched, slid
off; a password too short, refused, mended; a hidden network with signs in its
password; a saved one and an open one by one touch; Back; the phone's page joining
while the list was on; no touch chip. 40's, 41's and 43's tests again. Its
pictures looked at.

NOT SEEN: a board. TO SEE: /touch first (43). Then /setup, the code touched, the
network chosen - a saved one needs no password; to try the keyboard, "Forget" it
on the phone's page before, or choose another.

## 45. New firmware over the WiFi (delivery 85)

THE OWNER 22:23: "Would OTA updates be possible?"; 22:26 "yes" to having it before
the home screen. update.c, update.h; tools/partitions.json.

HOW IT IS SENT. UPDATE_KEY in wifi.cmake (a word of 8 or more letters, digits, -
or _), then from the build's folder, with $p the panel's address:

    curl.exe -T speedtest.bin $p/update/KEY
    curl.exe $p/update

No UPDATE_KEY: /update puts a code on the panel's screen, good for 60 s and one
update. Five wrong words and none is taken until a restart. Refused while a book
is sent or the card filled.

WHAT HAPPENS
1. The image comes into PSRAM (2 MB of it). Nothing is written yet; broken off,
   nothing was. Looked at: whole, this board's, from 85 on - each firmware has a
   mark in it with its board, build and end (mark_t).
2. The screen says UPDATING, the readers are told goodbye, the screen goes dark
   and the image is written beside the one that runs, each part read back.
3. The boot ROM starts it ON TRIAL. It stays when it has been on the network for 15
   s (a blink of the screen: one bit is written). A crash, a stop, the plug, or no
   network within 4 minutes: the old one is started again and its /log says so.
   /update tells which copy runs, and what the other is.

THE FLASH
| From | To | What |
|---|---|---|
| 0 | 4 KB | the table (after the first update; before it the firmware as a .uf2 puts it) |
| 4 MB | 7 MB | copy A |
| 7 MB | 10 MB | copy B |
| 10 MB | the end | free, but for what the board keeps, in the last 12 KB (store.h) |

- THE FIRST UPDATE OF A BOARD MAKES THE TWO COPIES, nothing to be done by hand:
  what runs is copied to A, the new one written to B, the table last, over the
  running firmware's own first sector - from code in SRAM (last()).
- THE TABLE IN A BOARD IS NEVER WRITTEN AGAIN: 3 MB a copy for good; the firmware
  has 1.07. Its words in update.c are picotool's, from tools/partitions.json.
- THE CHIP LAYS A WINDOW over the running copy at XIP_BASE: every firmware is
  built for the flash's start and runs in either. PAST THE COPY'S 3 MB NOTHING CAN
  BE READ THERE: store.c reads the flash itself now (XIP_NOCACHE_NOALLOC_
  NOTRANSLATE_BASE). Writing always took true places.
- THE VERSION IN THE HEADER is not the build: the one sent gets the running one's
  plus one, so that the same build, or an older, stays too when sent on purpose.
- A .uf2 OVER USB GOES ON WORKING: the boot ROM puts it into the copy that does not
  run, starts it and erases the other's beginning.
- NO FIRMWARE FROM BEFORE 85 ON A BOARD THAT HAS THE TABLE: it would read what the
  board keeps through the window and crash at each start. 85 or later over USB
  mends it.

SEEN HERE. The chip's OWN BOOT ROM, from Raspberry Pi's source, in both versions
(A2, A4), run in an emulator over a made-up flash, with update.c as it is writing
that flash, both boards' images:
- the first update; on trial; not confirmed: the old one; confirmed: it stays;
  an older build, the same build; a .uf2 over USB on either copy, and an update after;
- the power cut in the middle of the writes (some 110 places of the first update,
  90 of a later one, and in the confirming): the old one starts, every time but
  one: THE FIRST UPDATE'S LAST STEP, the table itself, a twentieth of a second or
  so - the board then waits for a .uf2 over USB;
- a flash that does not take what is written: said, the old one goes on;
- what the board keeps: untouched by all of it.
Real curl to the code that receives: with "Expect: 100-continue" and without,
broken off, the wrong board's image, a .uf2, build 84's, wrong words, codes.
Both boards' firmware built, -Wall -Wextra, no warnings. Stack and C heap as in 84.

SEEN ON BOTH PANELS, 2026-12-19: each was given 85 over USB and then took an update
over the WiFi (the owner 23:21: "OK, both update"). No log was seen, nor said how
long the screen was dark or whether step 5 below was tried.

NOT RUN HERE, so known from the panels alone: the flash chip, its times, the PSRAM and core 1
meanwhile, the watchdog, the trial's 15 seconds (main.c's trial_step). How long
the screen is dark is a guess: half a minute at most.

TO SEE, as it was given to him - 5 not heard of. THE PANEL BESIDE THE PC THE FIRST
TIME, USB at hand
1. UPDATE_KEY in wifi.cmake; 85 by USB as always. The networks, the zone, the nick
   as they were; /log: "update: build 85 runs".
2. The same 85 sent: curl.exe -T speedtest.bin $p/update/KEY. The answer; UPDATING;
   dark; the splash; some 15 s after the join a blink, "updated".
3. curl.exe $p/update: "build 85 runs from copy B; the other copy is build 85".
   The networks still there. /log.
4. Again: copy A.
5. Once more, and THE PLUG PULLED during the splash: /update says the copy from
   before, "tried and NOT kept".

NOT SAFE ENOUGH FOR A PRODUCT: the word goes over the network readable, and the
image is not signed. For that: images signed, the key's other half in the firmware;
the chip can ask for it at every start, which is set once and for good (OTP).

## 46. How bright; leaving the USB properly (delivery 87)

BRIGHTNESS (the owner 23:30: "If I'm gonna put them on power then brightness
control would be nice"). `/brightness` says it, `/brightness/N` sets it, 1 to 100, at
once. Three seconds after the last change, nothing being sent, it is written to
the board's flash (store.c, behind the calibration) - the screen blinks. The splash
has it too. A factory reset forgets it: 100.
- THE PRESTO: Pimoroni's own curve (their set_backlight): 181 to 946 of the PWM's
  6200 for 1 to 99, then all for 100 - most of what this backlight can do is below a
  sixth, by their word. SHOULD 99 TO 100 BE A JUMP, the curve is the thing to change
  (presto_screen.c's screen_set_brightness). IT DID NOTHING ON THE PANEL: 47.
- THE RESTOUCH: its backlight was on or off until now; PWM at 1 kHz, the percent
  squared, from a hundredth up (restouch_screen.c).
- NOT IN IT: dimming by itself, by the clock or untouched; the Presto has a light
  sensor, not used. A slider belongs in the settings (CLAUDE.md, NEXT 3).

THE USB (the owner 23:25: "they keep becoming USB devices. I noticed that if I don't
eject eventually I need to reboot to get them recognised again"; 23:28: the RP2350
drive comes only with BOOT held, and in the end not even then). BOOT held is the
chip's own loader, so it is WINDOWS' SIDE THAT IS STUCK then, not the panel. What may
bring it there: the panel fell silent while it wrote the flash and went away at the
restart without a word. Now usb_leave() (main.c) does what a pulled plug does
(tud_disconnect), and waits 0.6 s, before an update's writing and before each
restart asked for; a crash's is as it was. On a charger nothing is waited for. NOT
PROVEN to be the cause. He puts the panels on power supplies (23:28): /log and
/update need no cable.

SEEN HERE: store.c with 18 sequences of brightness, networks, calibration, reset, in
both directions with the store of 86 - no network lost, the setup first only where
it was; 42's and 45's tests again; both firmwares built, no warnings.

NOT SEEN: a board. TO SEE: `$p/brightness/30`, /5, /99, /100 on both by eye; the blink;
a restart with the brightness as set; on the PC's USB, some restarts in a row.

## 47. The Presto's brightness: a slow PWM (delivery 88)

THE OWNER 2026-12-19 23:44: "/brightness/NNN doesn't work". On the Presto
`curl.exe $p/brightness/30` answered "brightness 30 of 100, kept in a few seconds
(the screen blinks)", /10 and /1 the same, and the screen was as bright as before.
2026-12-20 00:00: "ResTouch works".

WHY. The request was right (main.c's lines run on the PC: 30, 5, 99, 100 and 050
taken; 0, 255 and "30/" refused), and the level reached the PWM: 249, 188 and 181
of 6201 for 30, 10 and 1 - the pulse 4.0, 3.0 and 2.9 % of the time, at 24 kHz, as
Pimoroni's driver has it (st7701.cpp's set_backlight: 181 + b * b / 85 of 6200, no
divider), which 87 copied. THE BACKLIGHT'S DRIVER DOES NOT DIM BY THAT:
- It is an AP3031 with the PWM on its CTRL pin - by the forum below; the board's
  drawing was not looked at.
- The AP3031's data sheet: with a PWM under 1 kHz (typical) the chip is switched
  off and started softly with each pulse; over it, a low shorter than some 0.7 ms
  holds it in standby, and it starts straight away - meant for dimming up to 25 kHz,
  but not what this board does with it.
- Pimoroni's forum, "Presto - Control display brightness" (May 2025): an owner with
  their firmware saw hardly a change between 0.1 and 1.0, tried the pin by hand,
  found the PWM must be under about 1 kHz and best near 100 Hz, and sent pull
  request 83 to pimoroni/presto (a divider of 20 at the full 65536: 114 Hz; a gamma
  of 1.8) - their repository still has the old lines (looked 2026-12-20).
46's "most of what this backlight can do is below a sixth, by their word" was read
out of their numbers, not seen by anyone.

NOW (presto_screen.c alone; main.c and what is kept are as they were, so a
brightness set under 87 stands):
- 114 Hz (BACKLIGHT_HZ; 150 MHz by 131.56 by 10000).
- The percent squared from a hundredth of the time up, 100 on all the time: the
  ResTouch's curve, which he saw work. The level is 100 + N * N * 0.99 of 10000.
- A LEVEL IS TAKEN AT ONCE: the PWM takes one at its counter's wrap, 9 ms away at
  worst now, so the counter is put at its top with each change - dark is dark
  before the feed is stopped and before the flash is written, as it was.

THE PANEL'S TO SAY:
- THE LOWEST N THAT SHOWS A PICTURE. The chip starts softly at each pulse; how long
  that takes was not found. Should the low numbers be dark, BACKLIGHT_LOW goes up
  to the level of the lowest that shows.
- A FLICKER (from the corner of the eye, or with the panel moved) or A HUM when it
  is dimmed: then BACKLIGHT_HZ up, 200 or 300. Not far: the low is under 0.7 ms
  from 92 % of the time at 114 Hz (N 96 up), from 79 % at 300 (N 89 up) - there
  the chip may not switch off, and be brighter than the curve.
- A STEP between 95 and 100 for that reason.

SEEN HERE: both firmwares built (SDK 2.3.1, arm-none-eabi-gcc 13.2.1), -Wall
-Wextra, no warnings; in the Presto's .elf screen_set_brightness writes slice 10's
compare (0x400a80d4, its B half) and counter (0x400a80d0: 9999).

NOT SEEN: a board. TO SEE: `$p/brightness/50`, /30, /10, /5, /1 by eye - the lowest
that shows; /99 against /100; a flicker, a hum; the blink and a restart as before.

SEEN SINCE (the owner 2026-12-20 00:20 - 00:32): it dims; dark at 1 and 2 - 48.

## 48. Where each backlight begins (delivery 89)

THE OWNER 2026-12-20, 88 on the Presto. 00:20: "brightness 30 on Presto is brighter
than on ResTouch ?". 00:27, of the Presto at 1: "Looks off to me". 00:32, stepping
up from 2, the first N at which a picture showed: "Presto = 3, ResTouch = 24".

SO 88 DIMS THE PRESTO, AND EACH BACKLIGHT WANTS A PULSE OF SOME LENGTH BEFORE IT
LIGHTS AT ALL. Both curves were 100 + N * N * 0.99 of 10000 until now:
- THE PRESTO, 114 Hz: 2 (103: 90 us) dark, 3 (108: 95 us) a picture.
- THE RESTOUCH, 1 kHz: 24 (670: 67 us) the first with a picture; 23 is 623 (62 us).
  Its "works" (00:00) was of higher numbers.
ONLY WHAT IS OVER THAT IS LIGHT, which is his 00:20: at 30 (991 on both) the Presto
had some 780 us of its 8770 past its beginning, 9 %, the ResTouch some 34 of 1000,
3 % - reckoned, as if the light went with the time over; and the two screens need
not be as bright at their brightest (he: "quite possible the Presto has a much
brighter screen").

NOW: BACKLIGHT_LOW in each screen's file, the level the percents count up from - 120
on the Presto, 720 on the ResTouch: a little over what first showed, the rest for a
colder board or a lower supply (how much it moves is not known). The level is
LOW + N * N * (10000 - LOW) / 10000; 100 is on all the time, as it was.

| N | the Presto, was | now | the ResTouch, was | now |
|---|---|---|---|---|
| 1 | 100 (dark) | 120 | 100 (dark) | 720 |
| 10 | 199 | 218 | 199 (dark) | 812 |
| 30 | 991 | 1009 | 991 | 1555 |
| 50 | 2575 | 2590 | 2575 | 3040 |
| 99 | 9802 | 9803 | 9802 | 9815 |

At 30 both are now some 9 % of their own light past the beginning. A number kept
under 87 or 88 stands, and is brighter than it was - on the Presto by little, on
the ResTouch by much below 50.

THE PANELS' TO SAY: whether 1 shows on both, and is of use or too dim (then LOW
up); whether 30 on one is like 30 on the other; on the Presto still a flicker or a
hum when dimmed, of which nothing was said (47).

SEEN HERE: both firmwares built, -Wall -Wextra, no warnings; 9880 and 120, 9280 and
720 in the two .elf's screen_set_brightness.

NOT SEEN: a board. TO SEE: `$p/brightness/1` and `$r/brightness/1` - a dim picture
on both; /30 on both side by side; /5, /10 for a step that can be told.

SEEN SINCE (the two /log of 2026-12-20, 13:01 and 13:15): 89 on both;
"brightness: 70", "brightness: kept" on the Presto. Of 1, of 30 side by side, of a
flicker or a hum: nothing said.

## 49. Touch on the panels: the Presto's seen, the ResTouch's proof (delivery 90)

THE FIRST OF EITHER CHIP ON A PANEL, 2026-12-20, build 89, the owner's /log.

THE PRESTO, 12:51 - 13:01, by finger:
- "the Presto's chip answers at 0x48 - chip 0x64, firmware 0x93, maker 0x11";
- "52 of 53 characters right at once, 105 s"; "53 presses: the middle one 0.0 mm
  right and 1.8 mm below of its key's middle, half of them within 5 x 5 pixels, the
  farthest 14.4 mm"; "1342 readings good, 0 not used; the chip's line low at 1311
  of them, high at 332" - the line is not low at every touch: not to be waited for;
- the one wrong: 'u' wanted, 'o' came, 47 pixels off - the middle of 'o', two keys
  on: a wrong key, not a wrong place. A try before it: 'x' wanted, ' ' came, 13
  below - the 1.8 mm, on the lowest row of letters.
- THE KEYS ARE NOT MOVED UP BY THAT 1.8 mm: put to him, and he 13:16 "Presto seemed
  fine with finger". A pen: not tried.
- HE ASKED 12:58 whether the test has a timeout - he had gone upstairs half way
  and found the status again. Two minutes untouched (QUIET_MS, touchtest.c and
  aim.c): told so, and that it can be longer if he wants.

THE RESTOUCH, 13:06 - 13:14, COULD NOT BE CALIBRATED:

    cross 1 touched at 3441, 736    cross 2 touched at 3307, 771   (the same second)
    the crosses do not fit one another - 199 pixels off
    cross 1 ... 3201, 788   2 ... 3416, 3475   3 ... 728, 3283   4 ... 598, 560
    the crosses fit one another within 3 pixels
    the proof is 13, 11 pixels off            (then left; over after two minutes)
    ... fit one another within 7 pixels;  the proof is 159, 106 pixels off
    ... fit one another within 3 pixels;  the proof is 159, 106 pixels off

and he: "Middle cross is off to right" - it is meant to be: two thirds along and
down (cross_place), not in the middle, where any fit is at its best. Told so.

WHY. 159 and 106 off the fifth cross at 320, 213 is 479, 319: the corner, where a
place off the picture is put. The crosses were judged by the middle of all the
readings of their touch (middle_of), THE PROOF BY THE LAST READING, asked for
after the pen had gone (touch_at) - and foils give a wrong place as they part,
steadily enough to pass the seven-readings check (touch.c's APART), with the
"touched" line still low. 80's made-up panel let go cleanly. And the first try:
one touch taken for two crosses - foils let go touch once more on the way.

NOW:
- THE PROOF BY THE MIDDLE OF ITS READINGS, as the crosses (touch_map, new in
  touch.h: one of the panel's numbers as pixels).
- A TOUCH COUNTS 400 ms AFTER THE LAST ENDED (AIM_PAUSE_MS), and from untouched.
- THE KEYS COUNT WHEN LET GO, so the same wrong place would have been theirs: on
  the ResTouch what touch_at and touch_raw give out is THREE GOOD READINGS OLD
  (HOLD_BACK; 24 ms), and the last three of a touch are never given out. A touch
  under 40 ms is not felt. The Presto: none held back.
- "its last readings:" IN /log after each cross, the proof, and each wrong key of
  the test: the last six good readings as they came, "x,y z1/z2" in the panel's
  numbers with the two pressures (touch_trail) - WHAT THE FOILS REALLY SAY AS
  THEY PART. Three held back is a guess; should more be spoilt, these lines say
  how many, and whether the pressures tell them apart (then they are the better
  test: z1 falls, z2 rises as the pen leaves).

SEEN ON THE PC (touch.c and aim.c as they are, over a made-up XPT2046 with the
panel's own slant: wrong by 30 pixels as the pen lands, the corner for 18 ms as
it leaves, a second touch 40 ms after): 89 gives "the proof is 159, 106 pixels
off" each time and takes one touch for two crosses, as on his panel; 90 fits
within 1, proves at 0, 0, keeps it, and six taps are 0 pixels off when let go.
With the corner given for 30 ms, not 18, a tap is 449 off again: that is what
the lines in /log are for. Both firmwares built, -Wall -Wextra, no warnings.

NOT SEEN: a board. TO SEE: `curl.exe $r/touch` - the five crosses once, "the
calibration is kept"; the lines typed; then `$r/log`, with its "last readings".
After a restart `/touch` goes straight to the keys.

SEEN SINCE, THE RESTOUCH WITH 90 (the owner's /log, 2026-12-20 13:28 - 13:30; in
delivery 91, notes only):
- CALIBRATED AT THE FIRST TRY: "the crosses fit one another within 10 pixels", "the
  proof is -3, 1 pixels off", "the calibration is kept in the board's flash".
- THE KEYS: "52 of 52 characters right at once, 111 s"; "the middle one 0.0 mm right
  and 0.3 mm above of its key's middle, half of them within 9 x 8 pixels, the
  farthest 3.7 mm"; "1907 readings good, 16 not used; the last one's pressure 171,
  3741".
- WHAT THE FOILS SAY AS THEY PART (the "last readings", x,y z1/z2, oldest first):

      cross 1, middle 3128, 806:  3506,651 821/2196 ... 3500,662 722/2436  3473,667 635/2628
      cross 2, middle 3419, 3556: 3533,3627 1323/3684 ... 3542,3642 1205/3732  3531,3641 1036/3733
      cross 3, middle 573, 3572:  548,3611 316/3441 ... 536,3615 256/3556  529,3611 204/3651
      cross 4, middle 561, 651:   516,614 134/1883 ... 512,627 108/2280  528,646 92/2475
      the proof:                  1416,2742 589/2772 ... 1409,2750 468/3039  0,4095 1/4084

  ONE READING OF NONSENSE, the last (0, 4095), AND ITS PRESSURE SAYS SO: z1 1, z2
  4084, against hundreds and under 3800 before. Seen at one touch of five: three
  held back is enough, with room. BESIDE THAT THE PLACE WANDERS in the last 50 ms
  as the pressure falls (z1 down, z2 up): cross 1 by some 380 of 4096, 3 mm; the
  others by 30 to 120, under 2 mm. No key was lost to it. z1 differs much from
  place to place (134 at cross 4, 1323 at cross 2): one threshold for all would not
  do; a fall from the touch's own most would. NOT CHANGED: it works as it is.
- THE UPDATE'S TRIAL IN A LOG for the first time: "build 90 runs from copy B, ON
  TRIAL", then "update: build 90 works - it stays", 15 s after the network.
- The card still "marked DIRTY".

## 50. A sound's start beside blocks: "StreamingFirst" (delivery 92)

THE OWNER 2026-12-20 14:21, the SHIELD and the ResTouch (build 90): "pairing is
good now - book streaming was REALLY slow to start"; 14:22: "PicoPanel is
StreamingFirst - it should at least stream fairly well". THE LOG, 14:18:06 -
14:19:55 (its table by the clock: notes/handoff-epubunum.md 16): a book of 1379
MB, its sound's index 16.1 MB at the end; 78 s at least from the first block
asked to the sound asked from its beginning - 39 before the sound was asked at
all (the reader's: 16), 38 for the index.

THE INDEX'S 38 s, from "the sound's player still takes all that comes after ...":

| Stretch | The sound | Beside it |
|---|---|---|
| 0 - 5 s | 0.63 MB/s | one block through the stream (512 KB in 9.0 s) |
| 5 - 15 s | 0.45 | blocks through the stream, then another book's beside |
| 15 - 30 s | 0.28 | both: through the stream 0.08 - 0.15, beside 0.14 - 0.35 |
| 30 - 37 s | some 0.67 (reckoned: 16.1 MB in all) | one block beside (0.11) |

39's "TO SEE: nearer 1 MB/s" IS ANSWERED: NO. Two things in it:
1. THE BLOCKS' SHARE. A block had BLOCK_BESIDE_SOUND, four segments, on the way
   while a player waits (70), and there are two ways a block goes - through the
   card's stream, and beside it - each with its four: eight against the sound's
   fourteen, and three places of the card read in turn. NOW TWO EACH. Not one: a
   reader that gets a single segment waits some 40 ms before it acknowledges it
   (the whole book beside a sound does 0.02 - 0.04 MB/s so, as it is meant to),
   and a page's 512 KB would take a quarter of a minute.
2. THE SOUND ALONE IS SLOW, AND THIS IS NOT MENDED: 0.63 - 0.67 MB/s with next to
   nothing beside it (0.68 and 0.60 in 39), where a block alone through the
   stream does 1.0 - 1.6 the same minute. Fourteen segments against a book's
   sixteen do not explain a half. WHAT MAY: a sound's bytes are read from the
   card inside the sending (pump_slice: "read from the card here"), some 20 KB at
   2.2 MB/s, 9 ms and more, each time the reader has acknowledged - the stream's
   are read ahead by core 1 and lie ready. In flight over (there and back plus
   the reading) fits the numbers; NOT PROVEN. WHAT WOULD MEND IT: a sound's next
   bytes read ahead, as the stream's are - the sending's hottest path and lwIP's
   memory (38), so with 33's bench written again first, not by reading.

ALSO IN 92 (link.c): a reader that asks to pair again while the code is good is
said in /log ("asks to pair again - the code on the panel's screen stays, N s
more") - its silence was taken for an asking that never came (handoff-epubunum.md
15, put right); the + of a name in X-Link-Client is a blank (the SHIELD's came as
"NVIDIA+SHIELD+Android+TV").

SEEN HERE: both firmwares built, -Wall -Wextra, no warnings. NOT RUN: no bench of
the link in this workspace - the change is one number, between the four that ran
on the panels and the one a whole book has there (11 s of it in this log).
WHAT IT SHOULD DO, reckoned and no more: with two blocks beside, the sound near
0.45 where it had 0.28; this index in some 30 s, not 38.

NOT SEEN: a board. TO SEE: a book of sound opened from the SHIELD, then `/log`'s
"the sound's player still takes all that comes after 5 s / 15 s / 30 s" lines and
the blocks' lines between them; that pages still come (a block in seconds).

## 51. A sound's bytes read from the card in whole pieces (delivery 93)

PUT TO THE OWNER WITH 92: the sound alone is half a block's speed, likely for how
its bytes are read. HE 2026-12-20 14:40: "yes but if reader goes to library stop -
this was an issue before" (38: the Presto, 2026-12-19 14:53, "returned to library -
it's still streaming"). AND A SECOND LOG, the ResTouch 14:38 - 14:40 (the build not
said; 92 was on GitHub at 14:34, and the blocks beside the sound are as slow as
92 makes them), /Harry_Potter_and_The_Order_of_the_Phoenix.epub, 836 MB, its
sound's index 10.3 MB:

| | The sound | Beside it |
|---|---|---|
| after 5 s | 2090 KB: 0.43 MB/s | one block through the stream, 512 KB in 10.2 s |
| after 15 s | 6926 KB: 0.47 | blocks through the stream at 0.09 - 0.14 |
| 20 s | the index in: asked from 0 again | |
| after 30 s | 16499 KB: 0.56 | the same |
| "has enough for now" | 31623 KB in 50.6 s: 0.64 | the whole book, held back |
| then | - | THE WHOLE BOOK THROUGH THE STREAM: 1.0 - 1.64 MB/s, each second |

THE SOUND AT 0.43 - 0.64 WITH NEXT TO NOTHING BESIDE IT, THE BOOK AT 1.4 A MINUTE
LATER, the same reader, the same air. 50's 2 again, plainer.

WHY, read in card.c and counted on the PC: card_part_read read from the card JUST
WHAT WAS ASKED, and link.c's pump_slice asks what the reader has just
acknowledged - two or three segments, 2920 bytes, ending in the middle of a
sector. FatFs makes of each a half sector, the whole ones, a half sector: up to
three card commands, each with its own wait for the card. The stream is read by
core 1, 32 KB at a time.

NOW (card.c; link.c is as it was): A PART IS READ 8 KB AT A TIME, WHOLE SECTORS
(PART_WINDOW), into one of four pieces of chunk[] - core 0's 32 KB, which was
there: no new memory -, and given out of it until it is used up. A piece each for
up to four parts at a time (a sound, the connection its player left open, a block
beside them); the one used longest ago gives way; card_read, the fill and the
format, which take chunk[] whole, and a part closed, forget them.
"IF READER GOES TO LIBRARY STOP": NOTHING IS READ BEFORE IT IS ASKED FOR and
nothing goes on by itself - a player that stops leaves at most one piece, 8 KB,
read for nothing. (What went on in 38 was the reader's copy of the whole book,
the reader's to stop; it does: "stopped by the reader" in both of today's logs.)

SEEN ON THE PC: card.c's part functions cut out by a script, over the real FatFs
with our ffconf.h on a FAT32 card of 2.3 GB in memory, 32 KB clusters, every byte
checked against what was written:

| | 92: card commands (of one sector) | 93 |
|---|---|---|
| a sound alone, 8 MB asked 2920 bytes at a time | 5912 (2959): 739 a MB | 1282 (2): 160 a MB |
| the same asked 12288 at a time | 1624 (770) | 1282 (258) |
| three parts in turn (an index, the one left open, a block of another book) | 767 a MB sent | 156 a MB; 2 % read for nothing |
| 400000 readings anywhere, any size, six parts opened and closed, the file's end, chunk[] taken between | every byte right | every byte right |

WHAT IT SHOULD DO ON A PANEL IS RECKONED, NOT MEASURED: what a command's wait costs
on this card over SPI was never timed. At a millisecond each, a MB of sound took
the card 1.2 s and takes 0.6 now; core 0 sends it too. Some 0.8 MB/s where it was
0.55, if so. NOT THE STREAM'S 1.4: for that a sound's bytes would have to be read
by core 1, as the stream's are - the next step if this is not enough.

THE STACK: card_part_read keeps 56 bytes where it kept 24, on core 0, under
lwIP's callback. From -fstack-usage and the .elf's calls (the Plus 2 W): main 200,
the driver's and lwIP's way down to tcp_input some 300, on_sent 64, pump 80 (with
pump_slice in it), card_part_read 56, f_read 48, disk_read 16, sd_read_blocks 144
- about 1 KB of the 4, 1.9 with the card's driver printing an error at the
bottom. Room enough.

Both firmwares built, -Wall -Wextra, no warnings. NOT RUN: link.c over it (no
bench of the link here; it gets fewer bytes than it asked at a piece's end and
asks again, as it did at a file's end).

NOT SEEN: a board. TO SEE: a book of sound opened; `/log`'s "still takes all that
comes after 5 s / 15 s / 30 s" lines - above 0.43 - 0.64?; "seen: ... nomem 0";
"the card's longest read"; a block read beside a sound (pages still right); back
to the library: "stopped by the reader", and the sound's "over" 10 s later.

SEEN SINCE, THE PRESTO WITH 93 AND THE SHIELD'S 0.0.824, 2026-12-20 15:03 (both
logs, the owner 15:05): 93 CHANGED NOTHING. The sound alone, no block beside it:
"after 5 s - 3069 KB (0.63 MB/s)", "after 15 s - 9635 KB (0.66)", "after 30 s -
19662 KB (0.67)", "over - 21366 KB taken in 32.6 s of sending (0.67 MB/s) ... the
longest wait 249 ms, the card's longest read 108 ms"; "nomem 0". 75 had 0.68 on
this panel. The reckoning above (0.8) was wrong: a card command's wait is small.
Back to the library: "stopped by the reader after 109984 of 796928492 bytes, 4 s",
the sound "over" 10 s on - it stops.

## 52. The sound's next bytes read while the last are on the way; measured (delivery 94)

THE TWO LOGS OF 15:03 SIDE BY SIDE (the panel's clock some 2.6 s before the
SHIELD's): Order of the Phoenix, opened before, its sound's index 10.3 MB.

| The SHIELD (0.0.824) | The Presto (93) |
|---|---|
| 15:03:30.98 OK; :31.33 "open:" | 15:03:34 - :36 three blocks (the tail, 2.0, 5.5 MB), :39 one (2.5 MB) |
| :35.76 "open: from its index" | |
| :37.36 "clip 116: opening its audio"; "prep: a streamed sound is waited for" | 15:03:40 "the sound ... asked", from 0; :41 from 820.2 of 830.5 MB |
| | :45 3069 KB (0.63 MB/s); :55 9635 KB (0.66) |
| :54.20 "sound: ready after 16775 ms" | 15:03:56 "the sound asked from 0.0" again |
| :55.48 "sound: heard" | |
| 15:04:05.9 the copy begun; :09.9 the book closed | 15:04:08 the whole book asked; :12 "stopped by the reader" |

24.5 s FROM THE KEY TO THE SOUND, 16.8 OF THEM THE INDEX at 0.66 MB/s. The reader's
zip 823 does what it says: four blocks asked (its lines: 0 + 3 + 1), nothing of
another book while the sound was waited for.

WHY A SOUND HAS HALF A BOOK'S SPEED - THE SECOND GUESS, and why 94 measures it. A
whole book goes at 1.0 - 1.64 MB/s: its card is read by core 1 while core 0 sends.
A sound's card is read by core 0, between the sendings: the card gives some 2
MB/s (1.92, the Presto's stream), so a MB of sound costs core 0 half a second in
which nothing is sent and no acknowledgement is taken. 0.7 s a MB for the sending
(a book's 1.4 MB/s) and 0.5 for the card are 0.83 MB/s; 0.67 is seen. 93 made the
reads fewer, not shorter: the bytes are the same.

NOW (card.c's card_part_ahead; link.c's sound_ahead, called each time round the
main loop): for THE ONE SOUND WHOSE PLAYER TAKES ALL THAT COMES - the connection
that began to take last, so the one a player asks its index on and not the one it
left open - the next two pieces of 8 KB are read WHILE ITS LAST BYTES ARE ON THE
WAY, one piece a round; card_part_read then gives out of what lies there. Core 0
still reads the card, but in the time it waited for acknowledgements.
"IF READER GOES TO LIBRARY STOP" (the owner 14:40): nothing is read but for a
connection that is open and whose player's window is open; closed, or shut, it is
not read for - three pieces, 24 KB, at the most lie read for nothing.

WHAT IT GIVES IS NOT KNOWN, AND MAY BE LITTLE: if core 0 is busy all the time at a
book's speed (the radio's SPI is its work too), the card's half second a MB has
no waiting time to go into, and only core 1 reading a sound's card will do - as
it reads the stream's. SO IT IS MEASURED: after a sound's "over" line,

    link: its card: N pieces read ahead in X s, M at the asking in Y s; on the way
    at a time S segments (of 14) over K sendings; short of that by the player's
    window W times, lwIP's heap H, its buffer B, a write refused R

X + Y against the sound's seconds of sending is the card's part; S against 14, and
W, H, B, R, say whether something else holds it.

SEEN ON THE PC, card.c's part functions cut out, the real FatFs on a FAT32 card
in memory, under the address and undefined-behaviour checks: a sound read ahead
- 1026 pieces ahead, NO card command left to the taking; the player stops - not
one more; the file's end - to it, not past it; 600000 readings and readings
ahead anywhere, six parts opened and closed, chunk[] taken between - every byte
right. Both firmwares built, -Wall -Wextra, no warnings; card_part_ahead keeps
120 bytes of stack, called from the main loop, not under lwIP.
NOT RUN: link.c with it (no bench of the link here).

NOT SEEN: a board. TO SEE: a book of sound played from the SHIELD, back to the
library; `/log`'s "after 5 s / 15 s / 30 s" lines against 0.63 - 0.67, and THE
"its card:" LINE - that decides what is built next.

## 53. A sound's card read by core 1 (delivery 96)

THE OWNER 2026-12-20 15:32, with 94 and 95 sent and no log of 94 yet: "continue".
Taken as: go on with the sound's speed - the step 52 named for the case that
core 0 has no waiting time to read in. It is the right end whatever 94's line
would have said: a sound's card is then read as the stream's is.

NOW (card.c; link.c only for the line in /log):
- card_part_ahead no longer reads: it ASKS CORE 1 for the first piece of the
  sound's next three that is not there - one piece of 8 KB at a time - and comes
  back at once. Core 1 reads it in its loop (card_core1_step: a sound's piece
  first, then the stream's slot), into the piece of chunk[] set aside for it.
  Core 0 takes it in the next time it looks.
- BETWEEN THE CORES: one request, four states (nothing asked - asked - core 1
  reading - done), under a lock of its own held for a few instructions; the
  pieces' list is core 0's alone; the card's lock is around every seek and
  read, on either core, so the two never move one file's place under one
  another; the two locks are never held together.
- card_part_read: a piece core 1 is READING is waited for (some 4 ms); one it
  was asked for and HAS NOT BEGUN is taken back and read here - a core 1 that
  is busy with a picture, or does not run, costs nothing but the old way.
- A PART CLOSED, or chunk[] wanted whole (card_read, the fill, the format): what
  core 1 has not begun is taken back, what it is reading is waited for and
  thrown away - the part's file is never closed under it.
- "IF READER GOES TO LIBRARY STOP" stands as in 52: asked only for an open
  connection whose player's window is open, one piece at a time, three at the
  most lying read for nothing.
- /log, after a sound's "over": "its card: N pieces read ahead by core 1 in X
  s, M by core 0 at the asking in Y s; ...". M near nothing is what is meant.

SEEN ON THE PC: card.c's part functions and core 1's step cut out by a script,
the Pico's mutexes as threads' locks, core 1 a thread that goes round as the
screens' loops do, the real FatFs on a FAT32 card of 2.3 GB in memory - UNDER
THE RACE CHECKER (-fsanitize=thread) and again under the address checker,
every byte checked:

| | |
|---|---|
| a sound alone, the taking paced as the air | 1026 pieces by core 1, NO card command left to core 0 |
| the same, taken as fast as can be | 32 commands of 1284 left to core 0 (taken back or not asked yet) |
| the player stops; its part closed with core 1 at work; the file's end | nothing read after, nothing past the end |
| 600000 readings and askings anywhere, six parts, opened and closed, chunk[] taken between | every byte right, no race |
| 300000 more with core 1 busy 2 ms now and then | every byte right, no race; 86000 pieces by core 1 in all |
| A FAULT PUT IN (a part closed without waiting for core 1) | found at once: the freed file used |

Both firmwares built, -Wall -Wextra, no warnings; the stack: card_part_read 64
bytes (56), core 1's step 72 with the read under it as the stream's.
NOT RUN: link.c with it, and nothing on two real cores.

WHAT IT GIVES IS NOT MEASURED. If 52's reckoning holds - a MB of sound 0.7 s to
send and 0.5 s of card - the card's half second is off core 0 and a sound comes
near a book's speed. If it does not move, the line says so (core 0's reads at
the asking near nothing, and still 0.67), and then it is in the sending: the
fourteen segments, lwIP's copies, the player's window - the line's second half.

NOT SEEN: a board. TO SEE: a book of sound from the SHIELD, back to the library;
"after 5 s / 15 s / 30 s" against 0.63 - 0.67; THE "its card:" LINE; "nomem 0";
pages beside it still right; the panel's own screen and touch as they were while
it plays (core 1 is theirs too).

SEEN SINCE, THE PRESTO WITH 96 AND THE SHIELD'S 0.0.826, 2026-12-20 16:01 - 16:05
(both logs, the owner 16:09: "Played some Prisoner then Goblet after 16:00. Graph
present, screen fine."): A SOUND AT 0.80 - 0.88 MB/s WHERE IT HAD 0.63 - 0.67.

| | Prisoner of Azkaban (index 8.4 MB) | Goblet of Fire (index 14.1 MB) |
|---|---|---|
| after 5 s | 3594 KB: 0.73 MB/s (a block beside, 0.11) | 3886 KB: 0.80 (two blocks beside, 0.11 - 0.12) |
| after 15 s | 12459 KB: 0.85 | 12559 KB: 0.86 |
| after 30 s | 25918 KB: 0.88 | 23695 KB: 0.81 |
| "has enough for now" | 29704 KB in 35.3 s: 0.86 | 35309 KB in 43.9 s: 0.82 |
| the SHIELD's "sound: ready after" | 10675 ms | 17253 ms |

    its card: 1561 pieces read ahead by core 1 in 6.8 s, 2370 by core 0 at the
    asking in 9.1 s; on the way at a time 13.5 segments (of 14) over 11242
    sendings; short of that by the player's window 11 times, lwIP's heap 0, its
    buffer 0, a write refused 0

"nomem 0". The copy of the whole book beside it at 1.0 - 1.3 MB/s once the player
had enough, 33 resent in 86 s. The two cores on a real panel: nothing wrong seen.

## 54. Core 1 asked as the bytes go; sixteen segments (delivery 97)

96's LINE SAYS TWO THINGS:
1. CORE 0 STILL READ THREE PIECES OF FIVE (2370 of 3931, 9.1 s of the sound's
   35.9): core 1 was asked for one piece a round of the main loop, and in a round
   core 0 sends two or three pieces' worth as the acknowledgements come - what
   was not asked for it read itself, as before 96. Core 1 stood idle four fifths
   of the time (6.8 s).
2. NOTHING ELSE WAS SHORT: 13.5 of its 14 segments on the way each time more was
   given, the heap never, the buffer never, a write never.

NOW:
- card_part_read ASKS CORE 1 FOR THE NEXT PIECE EACH TIME IT GIVES SOME OF THE
  SOUND OUT (card.c: ahead_wish, set by card_part_ahead, which link.c still calls
  once a round for the one sound whose player takes) - still one piece at a time,
  still only as its bytes are taken: a player that stops is read for no more.
  Three pieces beyond the one being sent (SOUND_AHEAD 3; two).
- SIXTEEN SEGMENTS of a sound on the way, all a connection's buffer takes, as a
  book has (SLICE_IN_FLIGHT; 14 since 71): the heap was never short at 14.

SEEN ON THE PC, the two threads over the real FatFs, under the race checker and
the address checker: a sound taken as the air lets it - NO card command left to
core 0 (96 as it was asked there: none either; taken as fast as can be, 2 of 1284
where 96 left 32); the stop, the close, the end, the 900000 readings: every byte
right, no race. Both firmwares built, -Wall -Wextra, no warnings.
NOT RUN: link.c, lwIP with sixteen segments of copies (38's heap: "nomem" and the
line's "heap" say it on the panel).

WHAT IT SHOULD GIVE, reckoned and no more: core 0's 9.1 s gone from 35.9 would be
1.1 MB/s; two segments more, if what is on the way is what holds it, a seventh on
top.

THE OWNER 16:09, FOR THE SCREENS TO COME: "when listening it's fine to turn off
the screen. Should only really need to watch for touch. Most of the time nobody
will look at the screen anyway." AND: "Network activity appears to stop after a
while - I presume it's cached" - it is the player's own store: "has enough for
now" after 30 - 35 MB, half an hour of sound and more; it takes more as it plays.
(The reader's copy of the whole book is the other thing that goes on, 10 s after
the sound is heard, until the book is closed or it is whole.)

NOT SEEN: a board. TO SEE: a sound played with 97 - the same lines; "its card:"
with core 0's pieces near none and "(of 16)"; "nomem 0" and "heap 0".

SEEN SINCE, THE PRESTO WITH 97, 2026-12-20 16:17 - 16:19 (its /log, the owner 16:20;
Goblet of Fire, index 14.1 MB, no block beside the sound this time; not yet in a
delivery's notes when written): A SOUND ALONE AT 1.12 - 1.13 MB/s - A BLOCK'S SPEED
(1.04 - 1.32 the same minute).

| | 93 and before | 96 | 97 |
|---|---|---|---|
| a sound alone | 0.63 - 0.67 MB/s | 0.80 - 0.88 | 1.12 - 1.13 |
| Goblet's index, 14.1 MB | some 21 s (reckoned) | 17.3 s (the SHIELD's "ready after") | 12.5 s (asked 16:17:18, from 0 again 16:17:30) |

    after 5 s - 5451 KB (1.12 MB/s); after 15 s - 16576 KB (1.13 MB/s)
    its card: 4576 pieces read ahead by core 1 in 20.4 s, 339 by core 0 at the
    asking in 0.5 s; on the way at a time 13.6 segments (of 16) over 13630
    sendings; short of that by the player's window 11 times, lwIP's heap 0, its
    buffer 0, a write refused 0

"nomem 0". CORE 1 READS NINETEEN PIECES OF TWENTY; core 0's half second is mostly
its waits for a piece core 1 was at. THE SOUND'S PATH IS NOW AT WHAT THIS PANEL'S
WIFI GIVES; what is left of the wait for a sound is the index's size - the
reader's to keep (handoff-epubunum.md 16's 4, 17).
AFTER ITS FIRST BYTES A SOUND SHARES, AS MEANT SINCE 71: the player asked again
from 3.6 MB (16:17:31) - first for 4 MB from there -, the reader's copy of the
whole book began at 16:17:42, and until "has enough for now" (16:17:59) the sound
had some 0.5 MB/s (eight segments beside a book) and the copy 0.1 - 0.6, a resend
in each of those seconds; no "held back" line, rightly. Then the copy alone at
1.2 - 1.5. Thirty times what a sound plays at: left as it is.
THE RESTOUCH WITH 97, 16:24 - 16:27 (its /log, the owner 16:27: "First try was last
book so switched in case cache affecting things. Stable screen") - its card shares
the SPI with its LCD and its touch, and core 1 reads the card for a sound there too:

| | Chamber of Secrets (index 6.4 MB) | Deathly Hallows (index 16.1 MB) |
|---|---|---|
| after 5 s | 6325 KB: 1.30 MB/s | 6415 KB: 1.28 |
| after 15 s | 17430 KB: 1.19 | 18687 KB: 1.27 |
| after 30 s | - | 36201 KB: 1.24 |
| "has enough for now" | 27857 KB in 24.6 s: 1.16 | 37347 KB in 30.9 s: 1.24 |
| the index in (asked, from 0 again) | 16:24:37, :43: 6 s | 16:25:24, :37: 13 s |

    its card: 3399 pieces read ahead by core 1 in 15.7 s, 661 by core 0 at the
    asking in 1.7 s; on the way at a time 15.6 segments (of 16) over 10525
    sendings; short of that by the player's window 3 times, lwIP's heap 0, its
    buffer 0, a write refused 0

"nomem 0"; the copy held back 7.6 s, then 1.3 - 1.6 MB/s. DEATHLY HALLOWS IS THE
BOOK OF 50: THAT MORNING ITS INDEX TOOK 38 s at 0.28 - 0.63 MB/s (build 90, blocks
beside it) - 13 s NOW.

THE OWNER 16:33, ASKED WHILE 98 WAS MADE: "What if multiple readers are playing
different books?" BY THE CODE, NEVER RUN WITH TWO PLAYERS (handover.md: "two
players: not yet"):
- up to three sounds at a time (SLICES_MAX), each from any book; a fourth is told
  "others are listening already - try again". A player that plays takes some 20 KB/s
  of the 1.1 MB/s there is;
- TWO THAT START TOGETHER SHARE: the sixteen segments are divided among the players
  whose windows are open (slices_taking), and core 1 reads ahead for ONE sound, the
  one that began to take last (sound_ahead) - the other's card is read by core 0 at
  the asking, as before 96. Reckoned: each start two to three times as long;
- the readers' copies of the whole book go one after another - the card has one
  stream; a second /book with no length is held 5 s and answered 503. Its sound and
  its pages (beside the stream, 70) do not wait for that. Whether the reader asks
  again later is the reader's.
TO SEE: two readers, two books, begun together - both logs' "after ..." lines.

## 55. The home screen; the screen off and on (delivery 98)

THE OWNER 2026-12-20 16:30, to "plain facts, the screen dark while a sound plays?":
"Yes, we'll see how it looks. The screen can blank when CPU needed. When reader
stops requesting bring it back for now - although we'll also time-out to no screen
as well. The only thing that really needs watching is touch (which will put screen
back on)". 16:09: "when listening it's fine to turn off the screen ... Most of the
time nobody will look at the screen anyway."

THE HOME SCREEN (home.c, home.h; wifiui.c's pattern) is what the panel shows from
the WiFi's joining on, in place of the spike's ten lines:
- the panel's nick (or name; "PicoPanel" with no link) and the time;
- Books: "9 on the card", or what is in the slot; WiFi: its address and four bars
  (the figure is the spike's screen's - it changes each second and would be drawn
  each second); Readers: how many are paired;
- A BOX: who is sent what now, a book and under it who has it how ("SHIELD is
  listening", "... copies it: 98 of 1144 MB", "... is reading") - three at most,
  listeners first, a reader and a book once; else "Nothing is being sent", or what
  the panel does ("listing books... 120"), and what was sent last, to whom, when;
- A CODE TO BE READ - a reader's that pairs itself, /format's, /factory-reset's,
  /update's - large in that box, with what it is for;
- the first of a menu: the brightness, minus and plus (1, 5, 10, then by tens),
  and "Details" - the spike's own screen as it was, lines and graph; a touch on it
  leaves it. A TIMING OF PORT 8000'S PUTS THE DETAILS ON by itself (its screen mode
  is what it measures), and the card's format (the main loop stands still for it).
link.c gives the facts (link_home), with names the font can write ("?" for what
it has not; a book's from its file's: "The_Goblet_of_Fire.epub" is "The Goblet of
Fire"), and who a book is sent to: the caller's id is kept for a /book too now.

THE SCREEN OFF AND ON (home.h has the rules; the three times are its #defines):
- DARK WHILE A READER IS SENT ANYTHING (link_serving: a book, a block, a sound; a
  paused player too). SCREEN_OFF: the Presto's panel is not fed - no PIO, no DMA
  beside the WiFi's -, the ResTouch's keeps its picture unlit, nothing on its SPI;
- BACK 3 s after the last of it (a reader turning pages asks block after block:
  no flicker between them), then DARK AFTER TWO MINUTES untouched;
- A TOUCH LIGHTS IT and does nothing else: for two minutes, or 20 s while a reader
  is sent something;
- LIT WHATEVER ELSE while a code is on it, and through a timing;
- dark, the radio is not asked for its signal, nothing is drawn; the panel is read
  for a touch - the Presto's chip each 25 ms then, not 8 (touch_slow: an I2C
  exchange of a quarter millisecond, so some 1 % of core 0; the ResTouch's line
  costs nothing untouched). A Presto chip that stops answering is asked 4 times a
  second, not 125 (each exchange would hold the loop 3 ms).
- NO TOUCH CHIP: never dark by the time alone - nothing could light it.
show_status ("something to be seen": a card put in, a result) lights it as the
last reader's going does - not while a reader is sent something.

BESIDE IT
- THE BRIGHTNESS IS WRITTEN TO FLASH WHEN THE SCREEN IS NEXT DARK ANYWAY and no
  reader is sent anything (it blinked 3 s after every /brightness/N); before a
  /reset as ever.
- /grab OF A DARK SCREEN is refused, and lights it as a touch does: asked again,
  it has the picture.
- a code of port 8000's that nobody typed is off the screen after its minute.
- "touch: ..." is in /log at every start now: the chip is looked for at once.

WHAT IT COSTS: 1.3 KB of the Presto's C heap (17.0 KB in 97, 15.7 now; the Plus 2
W 38.8) - the facts twice (what is to be shown, what core 1 draws from). The
picture's deepest drawing is some 420 bytes of stack, as the keyboard's.

SEEN ON THE PC (the bench is not in the repository): home.c and canvas.c as they
are, with a made-up screen, touch panel and clock -
- THE PICTURES, both sizes: idle, three readers, a code, no card, not calibrated -
  looked at; nothing cut that should not be, nothing outside its box;
- THE RULES IN MADE-UP TIME, a step each ms, under the address checker: lit at the
  start and drawn once; dark after the two minutes and nothing drawn after; a
  touch lights it and presses nothing, the next one does, once, when let go on
  the button - not slid off it, not beside it; only the rows that changed are
  drawn (the clock: the head's); Details asked for once, left by a new touch
  only; dark at once when a reader is sent something, a touch then 20 s, back 3 s
  after, dark two minutes later; A BLOCK EVERY 2 s FOR A MINUTE: OFF ONCE, NO
  PICTURE; a code lights it over everything and two minutes more; another had
  the screen: dark again, or drawn again; no touch chip; a panel not calibrated;
  the screen busy when it is to go dark; the ms count going round. Five faults
  put in on purpose were each caught (one only after a case was added for it).
- link.c's names with their own text: books' and readers' names, the longest of
  everything, "SHIELD" not taken for "SHIELD 2" - which it was at first.
Both firmwares built, -Wall -Wextra, no warnings.

NOT RUN ANYWHERE: main.c's part - who has the screen when (the touch test, a
timing, a format, the WiFi lost, an update's trial), the facts' filling - and
link_home with real connections. NOT SEEN: a board.
TO SEE, each panel: the home screen at the start (/grab); a book played - dark,
lit by a touch, back when the reader is in its library again, dark after two
minutes, a touch; the sound's speed as in 97, or better on the Presto (no panel
fed); minus, plus, Details and back; THE RESTOUCH TOUCHED WHILE A BOOK IS SENT -
never seen (80), and the one way to light it now.

## 56. 98 on both panels; touch that is none; the log says why the screen is lit or dark (delivery 99)

THE OWNER 2026-12-20 18:05, both panels with 98, their /log and a /grab of each:
"Presto Details button switched to text, ResTouch doesn't. ResTouch screen blanks,
Presto appears to take a lot longer. ResTouch does not De-Sleep screen, Presto
does. /grab wakes the screen".

WHAT THE LOGS HAVE
- THE PRESTO (17:48 - 18:02): /grab at 17:56:38, refused dark at 17:57:09; a book
  17:59:52 - 18:00:57, its sound after 5 s 0.87 MB/s (a block beside it then, 0.13),
  15 s 1.16, 30 s 1.12; "its card: 4790 pieces read ahead by core 1 ..., 339 by
  core 0 ...; 14.0 segments (of 16) ...; lwIP's heap 4"; nomem 0. Seven steps of
  the brightness by touch at 18:02. 97'S SPEED, AS IT WAS.
- THE RESTOUCH (started again 18:02:40): a book 18:03:33 - 18:04:30. ITS BLOCKS
  0.66 - 0.90 MB/s (97: 1.20 - 1.53), the sound 0.97, 1.10, 0.94 (97: 1.28, 1.27,
  1.24) - SLOWER; four steps of the brightness by touch 18:04:06 - 09, a /grab at
  18:04:24 beside the sound and the copy, "lwIP's heap 39", nomem 2; "brightness:
  kept" at 18:04:30, the second the reader left.
- THE RESTOUCH'S PICTURE: "NVIDIA+SHIELD+An is listening" - the pairing's name as
  it came in a form (before 92), and cut at 16.
- The Presto's picture has no time on it and 70 %, where the log's brightness was
  40 at 18:02: taken after another start, it seems, before the time was known.
  Not asked.

WHAT COULD NOT BE SAID FROM THEM - 98 wrote nothing when it lit or darkened the
screen: why the ResTouch did not come back; why "Details" there showed no text;
why the Presto was slow to go dark (touched within the 20 s before, it stays lit
for the rest of them - likely that). READ AND READ AGAIN: home.c, both drivers'
asks, main.c's part - by the code each of the three works, and the bench says so.

ONE THING FOUND, IN touch.c, THE RESTOUCH'S: A READING COUNTED AS A TOUCH WHEN THE
"TOUCHED" LINE SAID LOW BEFORE AND AFTER IT, WHATEVER THE FOILS ANSWERED - and
foils that do not touch answer 0, 4095 seven times alike (z1 1, z2 4084; 49). So a
line that says low falsely - beside the wires the LCD and the card clock, it may -
is a touch in the corner, for as long as it says so: on the bench (the made-up
panel answering as the owner's does) 59965 ms "touched" of 60000 with nothing
touching. Until 98 the panel was read only in the touch test and the setup; since
98 all the time, a book being sent or not. WHETHER THE LINE DOES SAY SO FALSELY IS
NOT KNOWN: nothing in the logs shows it. If it does, it is: a touch that leaves
"Details" at once; the screen lit while a book is sent; the SPI taken from the
card 125 times a second (the blocks' 0.66 - 0.90?).

NOW
- touch.c, the ResTouch: A READING WITH NO PRESSURE IS NO TOUCH (z1 under 16; a
  finger's least seen was 92) - which takes the foils' nonsense as they part too
  (49: "one reading of nonsense, the last"); THE LINE MUST SAY "TOUCHED" AT THREE
  LOOKS IN A ROW before the foils are asked the first time (16 ms later felt); a
  line that goes on saying so with no pressure is asked about 4 times a second.
- THE LOG SAYS EACH TIME THE SCREEN IS LIT OR MADE DARK, AND WHY (home.c):
      screen: lit - touched at 1409, 2750 of the panel's own numbers; brightness 50
      screen: lit - no reader has been sent anything for 3 s; brightness 50
      screen: lit - something to be seen / asked for (/grab) / a code is on it, or a timing runs
      screen: dark - a reader is sent something; touch: 1907 readings good, 16 not used; ...
      screen: dark - a reader is sent something, 20 s after the touch; touch: ...
      screen: dark - nothing touched, nothing sent for 2 min; touch: ...
      screen: the details (touched)
      screen: the home screen again - touched at X, Y of the panel's own numbers, N ms after the details
      screen: NOT READY for 1 s - core 1 has not drawn the last picture; ... / ready again, N ms after
  A panel that says "lit" and is dark, with no "NOT READY": the driver's part, or
  the backlight.
- A TOUCH FROM BEFORE A READER CAME DOES NOT KEEP THE SCREEN LIT: dark at once
  (a finger on it as the reader comes: 20 s).
- A TOUCH LEAVES "Details" ONLY WHEN IT BEGINS 0.6 s AFTER THEY WERE PUT ON.
- THE BRIGHTNESS IS WRITTEN TO FLASH ONLY WHEN THE SCREEN RESTS (dark by the two
  minutes; home_resting) - not while it is dark for a reader, nor in the 3 s
  before it comes back: the one difference between the Presto's coming back and
  the ResTouch's not was that write, the second the reader left.
- A reader's name in full (25 characters), and one with "+" and no blank read as
  a form's: "NVIDIA SHIELD Android TV". For the screen only; the pairing's text
  is as it was.

"lwIP's heap 4" (the Presto) and 39 with nomem 2 (the ResTouch, a /grab's copies
beside the sound and the copy of the book): the sound waits a round then, nothing
is lost. SIXTEEN SEGMENTS LEFT AS THEY ARE; fourteen again if it shows without a
/grab.

SEEN ON THE PC: the touch bench (49's, the panel made to answer as the owner's) -
the calibration and the taps as before, and right now when the foils' nonsense
lasts 30 and 60 ms (449 pixels off before); THE LINE LOW WITH NOTHING TOUCHING,
60 s: never a touch (98: all of the time); low at single looks: the chip not
asked once; low all the time: 254 readings, not 7500. The home screen's bench
with the three changes, under the address checker; the names. Both firmwares
built, -Wall -Wextra, no warnings.
NOT RUN: main.c's part. NOT SEEN: a board.
TO SEE, each panel's /log with 99: its "screen:" lines beside what the panel did -
above all the ResTouch after a book is left, and "Details" there; whether a
"touched at 0, 4095" stands anywhere; the ResTouch's blocks and sound against 97's.

SEEN SINCE, BOTH PANELS WITH 99, 2026-12-20 18:55 - 18:59 (their /log and a /grab of
each, the owner 18:59; not yet in a delivery's notes when written): "ResTouch went
dark instantly, played, went bright (2s). Presto went dark instantly, played, went
bright (2s)".

    ResTouch  18:55:58 screen: dark - a reader is sent something; touch: 0 readings good, 0 not used; ...
              18:56:29 screen: lit - no reader has been sent anything for 3 s; brightness 50
    Presto    18:58:07 screen: dark - a reader is sent something; touch: 0 readings good, 0 not used; ...
              18:58:46 screen: lit - something to be seen; brightness 70

- DARK THE SECOND A READER COMES, on both (the Presto within the second of its
  first block); BACK 3 s AFTER THE READER HAS GONE, ON THE RESTOUCH TOO. The
  brightness was not waiting to be written this time: that 98's ResTouch stayed
  dark because of that write is likely, not shown.
- The pictures: the time, "Nothing is being sent", "Last sent / Harry Potter and
  the Deathly Hallows / to NVIDIA SHIELD Android TV, 18:56" - the name whole.
- THE PRESTO: blocks 1.15, 1.35, 0.99, 1.24 MB/s; the sound 1.10, 1.19, 1.09; heap
  0, nomem 0. As 97.
- THE RESTOUCH'S SOUND 0.99, 0.98 MB/s (1.02 over all) - AS 98's 0.94 - 1.10, NOT
  97's 1.16 - 1.30. Not the card: core 1 read 3521 pieces in 17.0 s, 4.8 ms each
  (97: 4.6); 15.6 segments of 16 on the way, heap 0. So it is the air, or core
  0's time. What 98 added to each round of the main loop and to each quarter
  second was read again: counts and copies, no card, no query (catalog_count is a
  number kept). THE TOUCH'S TALLY IS IN THE "dark" LINE ONLY, written before the
  book - what the foils were asked while it was sent is not in this log. NOT
  EXPLAINED: the hour (16:24 against 18:03 and 18:56; spike.md 26), or the line.
  The tally belongs in the "lit" line too.
- NOT TRIED IN THESE: "Details" on the ResTouch; a touch on a dark panel.

THE OWNER 19:11, to the ResTouch's sound of 1.0 MB/s against 97's 1.16 - 1.30:
"ResTouch has consistently been slower than Presto". SO IT IS NOT CHASED: some 1.0
MB/s is the ResTouch where it stands (97's two runs were the other way round -
two runs). AND 19:12: "Presto is also a far nicer design and has capacative touch
so I'm going with that as the main device and ResTouch as the backup".

## 57. Pairing on the panel (delivery 100)

THE PRESTO IS THE MAIN PANEL, THE RESTOUCH THE BACKUP (the owner, above): the
screens are drawn for the Presto's 240 x 240; the ResTouch's are the same with
its measures, built and looked at, no more.

WHAT PORT 8000 DID FROM A PC - /readers, /pair/N, /code/NNNNNN - IS ON THE PANEL,
and what nothing did: who is paired, and ending one. pairui.c, pairui.h; "Pair"
on the home screen's row (minus, the figure and plus made narrower for it).
- THE READERS HEARD, a row each, "paired" beside one that is; five on the screen,
  "More" for the rest. None: "No reader is heard. On the reader, open "Get books
  from BookManager". A reader that asks for a code instead gets it on this
  screen."
- ONE TOUCHED IS ASKED TO PAIR (link 2's 6; link_pair_ask_at - by its slot AND its
  name: another may be in the slot since the row was drawn). "Asking ..." until it
  answers - 15 s at most here, the link's own 10 first. It shows a code: THE
  DIGITS, 1 to 9 in three rows, Cancel / 0 / OK under them, "<" takes one back;
  twelve at most. OK sends it (link_pair_confirm); "Paired with ..." and the
  pairings, or what the reader said ("...: wrong code") and the digits again.
- THE PAIRINGS ("Paired"), a row each; one touched: "End the pairing with ...? It
  gets no books from this panel until it is paired again." Keep / End it.
  link_pair_end: the pairing out of the list, the card written, its sessions
  dropped - its token is good no more, what it has open is over at its next call
  (401 "not paired"). Not written: it stands as it was, and the screen says so.
  THE READER IS NOT TOLD: handoff-epubunum.md 18.
- A READER THAT PAIRS ITSELF (6a; an LG TV's): its code is in the home screen's
  box as since 98, now with "Refuse" under it (link_pair_refuse: the code off the
  screen; the reader's typing of it is answered "no code is offered now"). A code
  of port 8000's has none. A code asked for while pairing is on: the home screen
  has it.
- WHAT IS TYPED IS NOT LOGGED, and wiped when it is sent, cancelled or left - the
  copy the picture is drawn from too.
- THE SCREEN'S OFF AND ON AS FOR THE HOME SCREEN (home.c calls pairui_step while
  pairing is on and lit): dark for a reader, a touch brings pairing back as it
  was; TWO MINUTES UNTOUCHED: dark, and pairing is over. "screen: pairing
  (touched)" and "screen: pairing left" in the log.
- the touch's tally is in the "lit" line too now (56's end).

WHAT IT COSTS: 1.1 KB of the Presto's C heap (14.5 KB left; the Plus 2 W 37.6) -
the page's rows and words, twice.

SEEN ON THE PC (the benches are not in the repository): the pictures of every view,
both sizes, looked at; under the address checker, through home.c with the link's
part made up - a reader asked by its row (the right slot and name), digits typed
with one taken back and sent as typed, a wrong code and the digits again, an
empty code not sent, twelve digits at most, the pairings, one ended (the right
one), Keep, a reader that cannot be asked, one that does not answer, a code too
old to send, More with seven rows and none with three, a row that is not there;
two minutes untouched ends it; dark for a reader and back as it was; a code
asked for brings the home screen, Refuse there and only under a reader's code; a
timing takes the screen. WHAT WAS TYPED IS GONE from both copies after Cancel,
after it was sent, after the page was closed (pairui.c's own statics looked at).
Five faults put in on purpose: each caught. Both firmwares built, -Wall -Wextra,
no warnings.
NOT RUN ANYWHERE: link.c's four new calls (link_readers_rows, link_pairs_rows,
link_pair_ask_at, link_pair_end) - with a reader, a card. NOT SEEN: a board.
TO SEE, the Presto: "Pair" - the SHIELD in the list with its link panel open; it
touched, its code typed, "Paired with ..."; "Paired", one ended, and the reader
then (401; pairs again?); an LG TV's code with "Refuse". /log's lines of it.

## 58. Two pairings of one name (delivery 101)

THE OWNER 2026-12-20 19:39, both panels with 100, "Paired readers" on each: the
Presto "NVIDIA SHIELD Android TV" twice; the ResTouch "MONSTER", "MONSTER", "NVIDIA
SHIELD Android TV" - "Multiple pairings?"
SO 100's LIST IS SEEN ON BOTH PANELS: "Pair", "Paired", the rows (the logs said "2
pairings" and "3 pairings" all day).
THEY ARE PAIRINGS OF THEIR OWN: a pairing is kept by the READER'S ID, and the same
id pairing again takes the old one's place (keep_pairing) - two rows of one name
are two ids. A reader that comes with another id (another build of it on the same
machine, one put on again, one that makes itself a new id) is a new reader to the
panel, and the old pairing stays, good for nobody. WHICH IT IS, THE PANEL CANNOT
SAY; the reader's side: handoff-epubunum.md 19. Eight are kept (PAIRS_MAX); the
ninth pushes the oldest out - dead ones can push a live one out.
NOW, so that the dead one can be told and ended: EACH PAIRING'S ROW SAYS WHEN ITS
READER LAST ASKED FOR SOMETHING WITH IT - "18:58", or "unused" (not since the panel
started; not kept on the card) -, and "End the pairing with ...?" says it in
words, with the first eight digits of the reader's id. link.c: pairing_t.used_us,
set where a signed call is found good (check_call, check_slice) and when a
pairing is made.
SEEN ON THE PC: the list and both questions drawn, two of one name among them; the
benches as before. Both firmwares built, no warnings. NOT RUN: link.c's marking.
TO SEE: with the SHIELD playing or its library open, one of the two rows has a
time, the other "unused" - end that one; the SHIELD goes on.

THE OWNER 20:02: "Where are the pairings stored?" - on the card, /picopanel-link.txt:
"id ...", "nick ...", a "pair <id> <token> <name>" a line; nothing of them in the
flash; 101's "last used" in memory only. AND 20:09, the Presto's digits with 100 or
101 (so the SHIELD was asked from the panel and answered with a code: SEEN), beside
/touch's keyboard: "Make the Backspace key look like a Backspace Key - the one on
/touch looks a lot better", "Above Next".
DELIVERY 102: the digits' key that takes one back has THE KEYBOARD'S OWN SIGN
(SIGN_BACK, keys.c's; it was "<"); and the line over the digits is "Code on <the
reader>:" - "The code NVIDIA SHIELD Android TV sh.." was cut on the Presto, the
longest name fits now. pairui.c only. Drawn on the PC, both sizes, looked at; the
benches; both firmwares built, no warnings. NOT SEEN: a board.

## 59. "Settings": a menu, the library, "System" (delivery 103)

THE OWNER 2026-12-20, 20:35 - 20:56, a line each as it came: "The screen is getting
too cramped. Add a long button to the bottom marked "Settings". Pressing this
button opens a submenu with more buttons to call up further submenus/screens...
Pairings... / Brightness - / + / Details / Back ... There will be more menu items
here as well I imagine so we'll be altering it as we go"; "Library menu item that
contains a scrolling list[s] the books on the SD alphabetically. Using one of
these can then open a sub-screen with book details and a back button"; "What
endpoints do we have? Some of those will also need Setting entries"; "There
should, at a minimum, be a System submenu with About, Factory Reset and Send Log
(TBD) buttons"; "there should also be an Account button in the System menu (TBD)";
"System should also have an Update button - this will do an OTA update from the
website at some point"; "The About page should also have a 7 tap hidden "Enable
Developer Mode" function"; "The about menu should also say if Dev mode is enabled
(only if it is) with another 7 taps to disable it"; 20:58 "Did I mention Licenses
should also be in System - this will allow license complicance"; 21:00 "We could
also have Themes (table driven) as this works well in Readers".

WHAT THERE IS NOW.
- THE HOME SCREEN has one button, "Settings", all of its foot (home.c: T_SETTINGS;
  the brightness, "Pair" and "Details" are gone from it; "Refuse" under a reader's
  code stays).
- "SETTINGS" (menu.c, menu.h - new): pages of rows, five to a page, "Back" at the
  foot. Its rows: "Library...", "Pairings..." (pairui.c, as it was), "Brightness"
  (minus, the figure, plus - set where it stands), "Details" (the spike's own
  screen; a touch there leads to the home screen, as before), "System...".
  "SYSTEM": "About", "Licenses" (to come), "Factory Reset", "Account" (to come),
  "Update" (to come), and behind "More" - a page of more than five things has it
  beside "Back" - "Send Log" (to come). What is to come is drawn faint with "to
  come" and cannot be touched. A NEW THING IS A LINE IN menu.c's `items`.
- "ABOUT": the version, the panel's name, the board, its address, its books, how
  long it has been up (main.c's home_fill writes them: menu_facts). DEVELOPER MODE:
  its first line touched seven times, each within 2 s of the last and nothing
  else touched between; nothing shows until it is on, then "Developer mode is on"
  stands there; seven more turn it off. Off at each start (kept nowhere). NOTHING
  IS BEHIND IT YET: menu_developer() is what will ask. The log says on and off.
- "FACTORY RESET": what goes and what stays, "Cancel" and a red "Reset"; or "Not
  now." and why (no card, the card busy), with "Back" alone. "Reset" does what
  /factory-reset/NNNN does (factory_due) - WITH NO CODE: who touches the panel
  sees it, which is all the code proves. The reset's own five seconds on the
  screen come after, as they did.
- "LIBRARY" (library.c, library.h - new): the catalogue's books by name - the
  file's without ".epub" and the like, '_' a blank, any case -, five rows, "1-5
  of 37" at the title's right. It scrolls UNDER THE FINGER a row at a time (a
  finger that came down on a book and moved a row's height), and by two arrows,
  four rows at a time. A book touched and let go, not dragged, opens its page:
  the name whole, "Book (EPUB)" or "Audiobook (M4B)", its size, when the file was
  changed, its folder; "Back" leads to the list where it stood. NO TITLE OR
  AUTHOR: the catalogue keeps a path, a size and a date, and nothing on the panel
  opens a book.
- catalog.c: catalog_sorted - up to n books after or before a path, in that order.
  Two SQL questions (NAME_OF: the shown name worked out with substr, rtrim and
  replace), a statement made and dropped each time; EVERY BOOK IS LOOKED AT FOR
  EACH ROW SCROLLED (no index of names) and the main loop waits for it. A failure
  is logged and is not taken for a failed catalogue.
- canvas.c: screen_label_cut, screen_label_words (pairui.c's own, older, stay).
- "Back" from pairing and from the library leads to "Settings", not the home
  screen. A code to be read, a timing, two minutes untouched: the home screen (or
  the details), as before. Dark while a reader is sent something; back after, at
  the page that was on.
- Log: "screen: settings (touched)", "screen: settings left", "screen: library
  (touched)", "screen: library left", "factory reset: asked for at the panel",
  "settings: developer mode on/off", "library: N of M books came" (the catalogue
  changed under a scroll), "books: the catalogue could not be asked for its books
  by name (SQLite N)".

MEMORY. The C heap left: Presto 12.2 KB (14.5 with 102), Plus 2 W 35.3 (37.6). The
library's five books (1.8 KB) are in PSRAM, beside SQLite's.

SEEN ON THE PC, NOT ON A BOARD.
- Every screen drawn by the firmware's own canvas code, both sizes, and looked at.
- The bench (home.c, pairui.c, menu.c, library.c, canvas.c; a made-up screen,
  touch, clock, link and catalogue): all that 102's checked, by the new way in;
  the menu's pages, what is to come, the reset asked, refused, cancelled, slid
  off; the library's arrows and every place of a drag down the list and back,
  a long drag, a small move, a book and back, fewer books than rows, none, no
  card, a catalogue that fails (asked twice a second at most), other books while
  it is on; dark for a reader and back; two minutes; both sizes. Fourteen faults
  put in, one at a time: ten caught at once, two after a check was added; two do
  nothing wrong (the screen driver draws whole when the picture's function
  changes; a drag always leaves the row it began on).
- "More": the sixth thing, round to the first five, Back from either, a page of
  five without it.
- Developer mode, menu.c alone, fourteen cases: seven, six, another line, too
  slowly, a touch elsewhere between, Back between, other pages, slid off, the
  seventh 1.9 s after, fourteen, twenty-one.
- THE TWO SQL QUESTIONS, cut out of catalog.c, asked of the PC's SQLite (3.53.1;
  the firmware's is 3.55.0) against an independent sort: 301 catalogues, 2876
  books, from each end and from every book, both ways, and the library's own
  walk down and up.
- Both firmwares built, no warnings.
NOT RUN ANYWHERE: main.c's part (the facts, the reset's start); catalog_sorted on
a board - how long a row's question takes there, and whether the Plus 2 W's SQLite
has the memory for it (the Presto's has 4 MB), is not known.

THE ENDPOINTS (port 8000, main.c), for which of them want a place in "Settings":
/ (the status), /log, /grab, /reset, /setup (the WiFi's setup at the next start),
/nick and /nick/NAME, /brightness and /brightness/N, /readers, /pair/N,
/code/NNNNNN, /touch (/touch/aim, /touch/still, /touch/stop), /format and
/format/NNNN, /factory-reset and /factory-reset/NNNN, /update (PUT /update/WORD),
and the timings: /N, /N/word (card, ...), /up, /down, /fill, /resend, /word.
IN "SETTINGS" NOW: the brightness, pairing (/readers, /pair, /code), the factory
reset. TO COME THERE BY NAME: /update ("Update"), /log ("Send Log"). OFFERED, NOT
DECIDED: the WiFi (/setup - wifiui.c is there), the name (/nick - keys.c is
there), the touch's calibration (/touch/aim), /format, a restart (/reset); the
timings and /grab behind developer mode.

NOT IN 103, ASKED FOR AT ITS END. LICENSES (20:58): the row is there, "to come".
licenses/ has had the texts and index.txt since delivery 67 - 104 KB, newlib's 78
of them - "for the panel to show one day"; its README says the screen is to be
made from index.txt, not from a list in code. THE NEXT DELIVERY: the list from
index.txt at build time, each license's own words on the panel to scroll through.
THEMES (21:00, "could"): the colours are #defines at the head of each screen's
file (home.c, menu.c, library.c, pairui.c, wifiui.c, keys.c - the same values
written six times); table driven means one table of them, a row a theme, and the
screens asking it. Not begun.
AND 21:01: "Most of this can live in static, long-term, data along with fonts etc"
- the licenses' texts and the themes' table as const data in the flash, as
font_roboto.h's pictures are; nothing of them in RAM or on the card.

## 60. spike/speedtest_c is PicoPanel/ (delivery 104)

THE OWNER 2026-12-20 21:06: "Can we refactor this? The app is in a folder called
spike and the code is speedtest_c - it should be PicoPanel".

MOVED AND RENAMED, NOTHING ELSE. The folder spike/speedtest_c is PicoPanel/ at
the repository's top; the program is PicoPanel (CMake's project and target):
PicoPanel.uf2 to flash, PicoPanel.bin for /update. In CMakeLists.txt the paths
to lib/, wifi.cmake and version.h go one level up, not two. The WiFi's host
name is PicoPanel (it was speedtest). main.c: the log's first line is
"PicoPanel 0.1.N on <board>, N MHz" (it was "speedtest (PicoPanel 0.1.N) on
..."), the details' first line "PicoPanel N", /update's words name
PicoPanel.bin, speedtest_time_set is picopanel_time_set. tools/ and the three
VENDORED.txt name the new folder.

A ZIP CANNOT MOVE A FOLDER: `git mv spike/speedtest_c PicoPanel` first, on the
owner's PC - git then keeps each file's history, and whatever is in the folder
and not in git (the build folders, .vscode) goes with it. A build folder made
before holds the old path: deleted once. The zip has all of PicoPanel/.

NOT CHANGED, AND WHY. Every section above this one, CLAUDE.md's log, the
handoffs: they say spike/speedtest_c and speedtest.uf2, which is what they were
then. notes/spike.md keeps its name - it is cited by section everywhere.
spike/speedtest.py stays: it is the spike. No file was split and nothing
inside renamed beyond what is listed: main.c is 3300 lines of port 8000, the
timings and the main loop, and taking it apart is another piece of work, not
done unasked. "NOT product code" stands at each file's head: whether it still
does is the owner's to say.

AN UPDATE ACROSS THE NAMES: update.c knows an image by the mark in it and its
board, not by its file's name - a panel running 103 takes 104's PicoPanel.bin by
/update. BY THE CODE, NOT TRIED.

ONE WORD BESIDES (the owner 21:08: "Book details : Folder - "the card's top" -
shouldn't that be root?"): a book in no folder has "root" for its folder on its
page (library.c); one in a folder its path, "/potter", as before.

SEEN HERE: both firmwares configured and built from nothing in PicoPanel/, no
warnings, the same sizes of heap as 103; the bench as before. NOT SEEN: the
owner's VS Code after the move; a board.

AND AT THE OWNER'S PC, 21:16: "git mv spike/speedtest_c PicoPanel / fatal: renaming
'spike/speedtest_c' failed: Permission denied" - Windows will not rename a folder
that a program has open: VS Code with the project imported from it, a terminal
or an Explorer window in it. Told: close them, and again; the old build folder
deleted first if it still refuses.

## 61. Ten seconds, with "Cancel" (delivery 105)

THE OWNER 2026-12-20 21:10: "For factory reset and update there should be a 10
second countdown with a Cancel button".

count.c, count.h (new): count_run(title, words, seconds, tick) - the title, the
seconds left large in the middle, what happens when they are over, and "Cancel",
all of the foot. TRUE when the seconds are over; FALSE when "Cancel" was touched
and let go there, or is under the finger as they run out. A touch that was on
the panel when it began does nothing until it has left; it comes back with no
finger on the panel. A panel with no touch chip, or not calibrated, has no
"Cancel" and says "No touch here: pull the plug to stop it". It draws by
screen_paint (a dark screen is lit by it); tick is the main loop's least
(factory_tick), so the watchdog, lwIP and the radio go on.

WHO WAITS IN IT, HOWEVER ASKED FOR.
- THE FACTORY RESET (factory.c: "Settings", /factory-reset/NNNN, the setup's
  page). Its own five seconds - "RESETTING ... To stop it: pull the plug", the
  owner 2026-12-19 00:23 - are gone. Cancelled: nothing erased, the readers told
  the link is back, "Cancelled at the panel" is what it stopped for, the log
  "factory reset: STOPPED - Cancelled at the panel; nothing was erased".
- NEW FIRMWARE (main.c's do_update), after the image is here, whole and this
  board's, before "UPDATING" and the dark. Cancelled: not written, "update:
  CANCELLED at the panel - not written; this firmware goes on"; another may be
  sent. /update's answer to the sender names the ten seconds. HIS SCRIPT asks
  /update until the trial is over: the restart is 8 s later than it was.
- "Settings" > "System" > "Factory Reset" > "Reset" leads into it (103 put the
  details' screen on first; no more). The menu goes to "System" as "Reset" is
  let go: a cancelled count leaves "System" on the screen, not the question -
  whose "Reset" lies under the right half of where "Cancel" was.
- "Update" in "System" is to come still; when it is there it waits in the same.

SEEN ON THE PC. count.c itself with a made-up screen, touch and clock (24 cases):
untouched - over at 10.000 s, a picture a second; "Cancel" at 3 s; a finger there
from before the count, held to the end and let go and put down anew; slid off,
slid on, elsewhere; under the finger at the end, let go a second after and never
(3 s waited); let go in the last millisecond; no chip; not calibrated; the screen
busy for 2.5 s; the clock's wrap in the middle; the wide screen. Six faults put
in: five fail a case, one never ends across the clock's wrap. The pictures, both
sizes, looked at. The home bench with the new flow: "System" after "Reset", drawn
whole when the count is over. Both firmwares built, no warnings.
NOT RUN ANYWHERE: factory_reset and do_update with it - a board's first reset or
update is their test.

THE OWNER 21:29, with one of 103 - 105 on the Presto: "About doesn't set dev mode".
WHAT 103 MADE: the seven touches counted on About's first line only - 22 of the
picture's 240 pixels, 6 mm high on the Presto - and a touch that came down
anywhere else began the count anew; nothing on the screen or in the log said a
touch had counted. On the PC it worked, touched at that line's middle. WHICH OF
THE TWO it was on the panel is not known: nothing was logged.
DELIVERY 106: ALL OF THE PAGE between the title's rule and "Back" counts; 3 s
between touches (it was 2); FROM THE THIRD TOUCH A LINE COUNTS THEM DOWN ("4 more:
developer mode on", "... off" on the way back) where "Developer mode is on"
stands after; and the log has "settings: About touched, N of 7" for each. menu.c
alone on the PC, 19 cases; the home bench; both firmwares built, no warnings.
NOT SEEN: a board.

AND 21:31, "Refresh git (105) and check": GitHub's main (45512bd, "After refactor
(OK)") IS DELIVERY 105 FILE FOR FILE, the 62 files of PicoPanel/ as renames - but
spike/speedtest.py is deleted (619a2f7), the spike folder with it. Asked whether
that was meant; not put back; README and toolchain.md say where git has it.

## 62. One list: "Paired Readers" (delivery 107)

THE OWNER 2026-12-20 21:46, two pictures of the Presto (106): "Pair a reader - No
reader is heard. On the reader, open "Get books from BookManager". A reader that
asks for a code instead gets it on this screen. [Back] [Paired]", and "Paired
readers - Google Pixel 10a 20:24 [Back] [Nearby]": "the first screen says no
reader is heard (untrue) / the second screen lists readers by tapping the Paired
button / These screens can be combined as the pair screen just waits for a
pairing request anyway so everything is cleaner". 21:49: "I guess the Settings
menu should read "Paired Readers"".

WHY IT LOOKED UNTRUE. "Heard" is the link's word for a reader that announces
itself - its link panel open, the last time within 10 s (READER_GONE_MS). A
paired reader that reads a book announces nothing: the Pixel, used at 20:24, was
not "heard". True by the code, and of no use to who reads the screen.

NOW (pairui.c). ONE LIST, titled "Paired Readers"; "Settings"' row has the same
words ("Pairings..." before). First the readers heard THAT ARE NOT PAIRED, four
at most, each row a button's colour with "Pair" at its end: touched, it is asked,
its code typed on the digits, as before. Then EVERY PAIRING, with when it was
last used ("unused": not since the panel started): touched, "End the pairing with
...?", as before. A reader heard that is paired has its pairing's row and no
other. "Paired" / "Nearby" at the foot are gone - "Back", and "More" past five
rows. With three rows or fewer a line under them says how a reader comes to be
listed ("To pair one: open "Get books from BookManager" on the reader. It is
listed here while that is open."); none at all: "No reader is paired." above it.
The list is read twice a second: a reader whose panel is opened appears while
one looks. A reader that asks for a code itself (6a) still has it on the home
screen, which takes over, with "Refuse". link.c and what it calls are as they
were.

SEEN ON THE PC: the bench's pairing checks made anew - the order; a pairing's
row asks nobody; the foot's right and middle do nothing with five rows or fewer;
seven pairings over "More"; seven readers to pair, four listed; three to pair and
five pairings; none; a reader that comes while the list is on; and all that was
checked of asking, typing, wrong codes, ending, Keep, the dark. What is typed is
wiped as before. The pictures, both sizes, looked at. Both firmwares built, no
warnings. NOT SEEN: a board.

61, GONE ON (delivery 108). THE OWNER 21:59, an update sent to a panel with 105 or
later: "The OTA update still shows the old text message after the countdown" -
SO THE COUNT BEFORE AN UPDATE IS SEEN ON A PANEL, and the update went on after it.
What he saw after it: do_update's "UPDATING / The screen goes dark for half a
minute. / Do not pull the plug.", the timings' 8 x 8 lines, for the 2 s
(UPDATE_WAIT_MS) before the dark - left as it was in 105. NOW count_say (count.c):
the count's page with a word where the seconds were and nothing to touch -
"Update", "Updating", the same two sentences. The factory reset's one message
after its count, when the flash could not be written, is said the same way.
AND 22:00: "Will pressing cancel stop the update?" YES, BY THE CODE: count_run
answers false, do_update prints "update: CANCELLED at the panel - not written;
this firmware goes on", gives the link back and returns before update_write -
the flash is not touched, the image stays in PSRAM unused, update_due and
update_going are false again so another can be sent. Once "Updating" stands
there is nothing to touch: it is written. NOT TRIED ON A BOARD.

SEEN ON THE RESTOUCH, 22:09 (the owner's /log, build 107, 108 sent to it):
"update: build 108 is here and whole - written now / link: DOWN ... / count:
Update in 10 s - "Cancel" is on the screen / count: Update CANCELLED at the panel
with 8 s left / update: CANCELLED at the panel - not written; this firmware goes
on / link: up (/up) - announced to the readers again". "That worked well. I then
updated twice and the second time it was a very clean process." (The first of
the two still had 107's old lines after the count; the second, 108's page.)
ITS CARD: "marked DIRTY (FAT[1] 0x7fffffff, boot sector flags 0x01) - not ejected
cleanly from a computer?" - "I notice the Dirty - we should have an Eject option
in the menu if Disty is set"; and "Possibly checking?". The markers are read and
never changed (17, delivery 44); FatFs has no check of a volume. ASKED: what
"Eject" is to do with the mark - a read-only check first and clean only when
nothing is wrong, clean without a check, or the card let go with its mark.
HE CHOSE, 22:17: CHECK FIRST - a read-only check, the mark made clean only when
nothing is wrong - and THE ROW ONLY WHEN THE CARD IS DIRTY. To be made (111;
CLAUDE.md's handover has what was thought out).
AND 22:17: "The update do not disconnect should be in CAPS" - DELIVERY 109: "DO
NOT PULL THE PLUG." in capitals, in the count's words and on "Updating".

## 63. The ResTouch in portrait: asked, not made (2026-12-20)

THE OWNER 22:55: "Can the ResTouch screen be rotated 90 degrees? This would make
it the same width (presto at 240x240) allowing for more space vertically to make
the buttons taller etc". IT CAN: the ILI9488 turns its picture by one register
(MADCTL - 0x28 now, 0xE8 turned 180; without its MV bit the picture is 320 wide
and 480 high). NOT BUILT, NOT TRIED; from the code:
- NOT THE PRESTO'S WIDTH. The Presto's picture is 240 pixels over some 72 mm, the
  ResTouch's in portrait 320 over some 49 mm. What fits is the ResTouch's letters
  and rows as they are (FONT_16, FONT_24, rows 38 high) on a narrower, higher
  picture: nine rows where five are, or higher buttons; a name cut at some 32
  letters, not 50.
- A THIRD LAYOUT FOR EVERY SCREEN. Nine files choose by the width (240 square, or
  480 x 320: home.c, menu.c, library.c, pairui.c, count.c, wifiui.c, keys.c,
  aim.c, touchtest.c), and the rows are five in each.
- THE KEYBOARD: ten keys over 320 pixels, 4.9 mm each on a resistive panel (the
  Presto's are some 7).
- THE DETAILS' LINES (the timings' own screen): up to 29 letters of 16 pixels -
  480. Smaller, or broken anew.
- restouch_screen.c takes 480 x 320 for granted throughout (its strips, its
  lines, the graph); the splash is a landscape picture; the touch is calibrated
  anew after any turn (touch.c keeps which way the picture was).
TOLD: a piece of work over most screens, behind the card's check, the licenses
and themes unless portrait matters more; or the backup stays as it is, its lists
with "More". NOT ANSWERED.

THE DAY'S END, 23:17: "Write session handover" - CLAUDE.md's, at its head, written
anew; delivery 110, no code.

## 64. How a reader is paired, in his words; "Help" (delivery 111)

THE OWNER 2026-12-21 09:21: "On the paired readers menu change the instructions
to... / Open a Reader then select... / Menu -> Library -> Private / The reader
will appear on / this list marked pair. / Tap on it and enter the / code shown on
the reader / The full text will only fit when there are less than 1 paired
readers so add a Help button on the bottom right that repeats these instructions
when they won't fit on the screen / The Help screen should obviously have a Back
button that returns to the calling menu". 09:26: ""on this list" change to
"above" / On the Help screen make the text "on the list"".

NOW (pairui.c; nothing else). 107's line under the rows ("To pair one: open "Get
books from BookManager" on the reader. It is listed here while that is open.",
with three rows or fewer) is gone. In its place HIS SIX LINES, each a line of its
own as he wrote them, on both panels:
- UNDER THE LIST'S ROWS, where all six have room: "Open a Reader then select...
  / Menu -> Library -> Private / The reader will appear above / marked pair. /
  Tap on it and enter the / code shown on the reader". With no row, "No reader
  is paired." stands over them as before.
- WHERE THEY HAVE NO ROOM, nothing of them is under the rows and "Help" is at the
  foot's right ("Back" left, "More" in the middle past five rows, as before).
  It leads to A PAGE OF ITS OWN, titled "Help", with the six lines - there "The
  reader will appear on / the list marked pair." - and "Back" at the foot's
  left, which returns to the list AT THE ROWS IT SHOWED (the second page of a
  long list stays the second page), read anew.
WHEN THEY FIT is reckoned from the layout, not a number written down (help_fits):
the last line and what hangs under it clear of the foot's buttons. BY THE TWO
LAYOUTS THAT IS WITH NO ROW OR ONE, on the Presto and on the ResTouch alike; from
two rows on, "Help". (His "less than 1": by the picture one row leaves the room
- the sixth line stands 19 pixels over the buttons on the Presto. Told him.) A
ROW IS ANY ROW: a reader heard and not paired, with "Pair", counts as a pairing
does - so with one pairing, the lines go and "Help" comes the moment the reader
to be paired is listed.
One text in the code, two wordings of its third and fourth lines (help_lines).
The words are his, kept as written: "pair" small, though the row's word is
"Pair"; no stop at the end. No new memory: `now` and `shown` are as large as
they were.

SEEN ON THE PC: pairui.c and canvas.c as they are over a made-up screen (drawn in
strips, as the ResTouch's), clock and link, under the address checker, both
sizes, 248 checks: for 0 to 8 rows the lines under the rows or "Help", never
both, never neither; the foot's right does nothing while the lines are under the
rows; "Help", its page, a touch on its text and on its foot's right (nothing),
the list changed behind it, "Back" (the list, not "Settings"); "Help" and "Back"
from the second page of seven; a reader that comes and goes while the list is
on, "Help" gone from under the finger, the finger slid off it; the screen busy
when "Help" is let go; and, after it, pairing by a code, "Keep", "End it",
"Back" out - as before. Eight faults put into the new code, one at a time, each
caught. The pictures of both sizes looked at: every line whole on the Presto
(the longest, "The reader will appear above", well inside its 224 pixels).
Both firmwares built, no warnings; the C heap as 110's (the Presto 11.7 KB, the
Plus 2 W 34.8). NOT SEEN: a board.

## 65. 111 on the Presto; a slow reader, the screen's time, what plays where, the menus, the licenses, what is new (delivery 112)

THE OWNER 2026-12-21 10:20, the Presto's /log of 10:00 - 10:07 and a /grab of its
home screen ("updated / Last sent / The Hobbit [0008433844] / to Amazon AFTSS,
10:02"), build 111 on it:
- "When pairing with a Fire Stick the reader took slightly over 10s to respond"
- "After an update make the message more detailed "updated" is a little minimal -
  we could make it something like ... updated system to PicoPanel v x.x.x / [What
  is new - scrollable if needed] / A small changelog of only the latest
  modifications could be displayed"
- "The details shown here are pointless - took me a while to work out what it
  referred to. That is the result of a library scan where the last data sent was
  about The Hobbit. Who needs to know what? / Far more useful would be currently
  playing on which reader (maybe it'll do this if I try?)"
- "Add a Screen Blank menu item like the brightness one. It's a little too quick
  to time out ATM for dev purposes. Also when does the timer restart? I could
  swear it turned off just after I interacted with it by touch recently (i.e.
  touch should reset timeout)"
- "Details now needs moving / Settings is a little on the long side so add a
  "Device" submenu. That can then contain Details, Account, Update and Factory
  Reset / Licenses - add them to the button - a submenu if needed"

SEEN IN THAT LOG, THE PRESTO (much of 107's and 100's "nothing heard yet"):
- 111 came over the WiFi and stayed (10:00:27 "update: build 111 works - it stays").
- A READER ASKED FROM THE PANEL'S LIST, ITS CODE TYPED ON THE DIGITS, PAIRED
  (10:01:29 "paired with Amazon AFTSS - kept on the card") - after the first
  asking was given up (10:00:56 "the reader did not answer in 10 s"); the code was
  shown at the next (10:01:08; and again 10:01:15 - asked twice, by the log).
- THE READER THEN LOOKED THROUGH THE LIBRARY: four or five blocks of each of nine
  books, 10:01:33 - 10:02:15, 0.14 - 1.27 MB/s; the screen DARK AT ONCE (10:01:33,
  "a reader is sent something"), lit 3 s after the last block (10:02:18).
- A PAIRING ENDED AT THE PANEL (10:03:32 "ended at the panel - 0 left, kept on the
  card"); the reader's next call refused, 401 "not paired" (10:03:44); paired
  again, the code up six seconds after "Paired Readers" was opened (10:04:30).
- DARK two minutes after the last touch (10:04:59 "settings left", 10:06:59
  "dark - nothing touched, nothing sent for 2 min"), lit by a touch (10:07:02).
Of 111's "Help" and its six lines: nothing said.

WHAT EACH WAS, AND IS NOW

1. THE SLOW READER. link.c gave a pairing step up after 10 s (STEP_TIMEOUT_MS),
the page after 15. NOW 30 s and 35; while it waits the page says, under "Asking
...", "It shows a code when it has heard. Some readers take half a minute." Why
a Fire Stick takes that long is the reader's to say - a later asking had its
code up within six seconds (10:04:24 - 10:04:30).

2. "IT TURNED OFF JUST AFTER I INTERACTED". It did, by 99's rule: the screen is
dark at once when a reader is sent something, and a touch FROM BEFORE the reader
came did not keep it lit (99 took that out - the owner's Presto "appears to take
a lot longer" to go dark than his ResTouch, touched within the 20 s before). At
10:01:29 he had typed the code's last digit; the reader he had just paired began
to fetch four seconds later, and the pairing's page went dark under his hand.
The time to dark by itself did restart with every touch, then as now (the log's
10:04:59 and 10:06:59). NOW: WITH A PAGE OPEN - "Settings" and everything under
it - THE TOUCH FROM BEFORE COUNTS: 20 s from the last touch, whenever the reader
came. ON THE HOME SCREEN 99's rule stands (nobody is at the panel's buttons
there; a reader that starts to play darkens it at once).

3. "SCREEN BLANK", in "Settings" under "Brightness", made the same way: minus,
what it is at, plus - 1, 2, 5, 10, 30 min, "Never"; 2 min until it is set, as it
was for every panel. KEPT IN THE BOARD'S FLASH behind the brightness
(blank_kept_t, as the brightness is behind the calibration: image_t is as it
was, older firmware writes it back untouched), forgotten by a factory reset.
"NEVER" IS NEVER: not dark by the time, and not for a reader either - his to
say if the screen should still go dark for a reader then. WRITTEN, with the
brightness, when the screen next rests dark - OR A MINUTE AFTER THE LAST CHANGE,
the screen blinking once for it (new: a screen lit for half an hour or for good
would never have written either; main.c's SETTING_LATE_MS).

4. THE HOME SCREEN'S BOX. "Last sent" named the last book any connection had
ended for - a block of a book too, so after a reader had looked through the
library, the last book it had asked a piece of. And while something was sent:
"<reader> is listening", "copies it: N of M MB", "is reading" - the last for
every block. NOW: A SOUND IS "<book> / playing on <reader>", a whole book
"<book> / copying to <reader>: N of M MB"; BLOCKS ARE NOT NAMED (the link cannot
tell a reader that reads from one that looks through the library for covers).
With nothing playing: "Nothing is playing" and, when a sound was played since
the start, "Last played / <book> / on <reader>, 10:42". HIS "maybe it'll do this
if I try?": it did, as "... is listening" - but the screen is dark while it
plays; a touch lights it for 20 s, and then it says so.

5. THE MENUS. "Settings": Library..., Paired Readers..., Brightness, Screen
Blank, System... "System": About, What's New, Licenses..., Device..., Send Log
(to come). "Device": Details, Account and Update (to come), Factory Reset.
"DEVICE" IS UNDER "SYSTEM", NOT BESIDE IT IN "SETTINGS" - beside it "Settings"
would have six rows, and its being too long is why he asked; now no page of
menu.c's rows has more than the five shown ("More" is left to "Licenses"). His
to say if it should be the other way: a row is a line in menu.c. After "Reset"
or its "Cancel", "Device" stands.

6. THE LICENSES (the plan of 2026-12-20, CLAUDE.md's handover 2; licenses/README.md).
"System" > "Licenses..." lists index.txt's fourteen lines, five a page, "More";
one touched shows its page: its name over it, then its name and kind, then its
files in index.txt's order, a blank line between two. THE LIST AND THE TEXTS ARE
MADE AT BUILD TIME: tools/make_licenses.py writes PicoPanel/licenses_data.h from
licenses/ (each file once - apache-2.0.txt is named by three -, its bytes as
they are, what is beyond ASCII as escapes so the header is ASCII), kept in the
repository as portal_page.h is; const, in flash: the .bin is 112 KB larger
(1.23 MB of its 3), no memory taken.

7. A PAGE OF TEXT (textui.c, new) for them and for what is new. The text is
shown where it lies, up to four pieces after one another; where the page stands
is one place in it (a piece, a byte), and the line before is found again from
the beginning of the text's own line - nothing is kept of the lines gone by, so
newlib's 78 KB cost no more memory than a notice of five lines. ITS LINES AS
THEY WERE WRITTEN, each broken again where it is wider than the screen, at a
blank where there is one; what was set in from the margin stays so. Nothing is
joined: a text written 75 letters wide is two or three lines a line on the
Presto, the second short - faithful, not handsome. A letter the font has not
(two of them, in lwip.txt and newlib.txt) is a "?". Nine lines a screen on
both panels. It goes with the finger, a line for a line's height; by its two
arrows a screen less a line, and on by itself while one is held (after 0.5 s, a
screen each 0.18 s: newlib's 370 screens of the Presto in about a minute); a
bar at the right says where it stands; "Back" at the foot's left.

8. WHAT IS NEW (whatsnew.h, new, at the repository's top beside version.h): the
changes of this build in plain words, written anew with each delivery that
changes what the panel does - CLAUDE.md's rule now. WHEN NEW FIRMWARE HAS PROVED
ITSELF (its 15 s on the network, "works - it stays") the panel puts the page
"Updated" on by itself: "Updated system to PicoPanel v0.0.112", then the words;
"Back" leads to the home screen, whose box says "Updated to PicoPanel v0.0.112"
where "updated" was, until something else is to be said there. "System" >
"What's New" has the page again, under "PicoPanel v0.0.112". Left alone for the
screen's time it is gone with the dark, as every page is. A code to be read
takes the screen from it.

SEEN ON THE PC. THE BENCH: home.c, menu.c, pairui.c, textui.c, licenses.c and
canvas.c as they are over a made-up screen (drawn in strips), clock, finger and
link, a step each millisecond, under the address checker, both sizes, 306 checks
- the time to dark at 2 and 5 minutes and never, restarted by a touch; a reader
come on the home screen (dark at once), on "Settings" and on the pairing page
four seconds after a touch (lit till 20 s after it, then dark, the page there at
the next touch), on a page long untouched (dark at once); every page of rows by
its title and its rows' kinds, each row touched, "Back" all the way out; "Screen
Blank"'s and the brightness's minus and plus; "Reset" and "Cancel"; the fourteen
licenses each opened from its row and left again, the list where it stood; the
text by its arrows, held (five screens in 1.3 s and none for letting go), to
both ends, with the finger, a tap on it, an arrow slid off; dark for a reader
and lit again where it stood; gone after its time; "What's New"; "Updated" over
the home screen, over an open page, while dark, and under a code; a reader that
answers after 12 s, and none in 35. THE LINES: textui.c's own functions over
every license file as it lies in licenses/ and as the firmware has it, both
widths, 531,329 checks - no line wider than its room; all the lines together are
the text, letter for letter; back from the end gives the same lines the other
way; a walk of 400 random scrolls stands on a line of that list each time and
never past an end; as many empty lines as the text has; no word cut where the
line had a blank; and each file is in the firmware's data byte for byte. THE
KEPT TIME: store.c on the PC, 15 checks (alone in a new board, with the
brightness and a network, forgotten by the reset, damaged, a save that fails).
main.c's steps of it, cut out by a script. TWENTY-ONE FAULTS put into the new
code, one at a time, each caught (three only after the tests were made
stricter). The pictures of both sizes looked at. Both firmwares built, no
warnings. The C heap: the Presto 11.6 KB (11.7), the Plus 2 W 34.7 (34.8) - the
text page's `now` and `shown`.
NOT RUN: link.c (the 30 s, the box's new words - its strings and a condition
changed, no bench of the link here); main.c's part (the setting written a
minute late, home_updated called after the trial). NOT SEEN: a board.

## 66. 112 on the Presto; "unused" was the wrong word (delivery 113)

THE OWNER 2026-12-21 13:28, the Presto's /log and a /grab of "Paired Readers"
(two rows: "Amazon AFTSS 13:26", "Amazon AFTCUD6595 unused"; "Back" and "Help"
at the foot): "The "unused" reader is actually just offline or specifically not
open".

WHAT HIS LOG SHOWS (SEEN, the Presto): "PicoPanel 0.0.112 ... build 112 runs
from copy B; the other copy is build 111"; the log begins at "---- started ----"
(main.c: no log kept from before - a power-on's) and no "works - it stays"
follows, so this start is not the update's trial: the trial and the page
"Updated" are before it and NOT IN IT, nothing said of them; 1 network kept, the card clean, 9
books, 2 pairings; "Settings" and "Paired Readers" opened and left five times
13:22 - 13:24. HIS PICTURE: with two pairings the six lines are gone and "Help"
is at the foot's right (111, as made); one pairing's time, 13:26.

WHY IT SAID SO. A pairing's last use is link.c's pairs[].used_us, in memory
since 101, set at a good call of its reader's and at the pairing's making. A
restart forgets it: after one EVERY pairing has none until its reader asks for
something, and the row said "unused" - five minutes after this start, of a
reader that was only off. 101 meant the word for telling two pairings of one
name apart on a panel that had run all day; it read as "never used".

NOW (pairui.c, link.c, link.h): the row says "not seen"; the page before ending
a pairing "Not seen since the panel started." ("Not used ..."), "Last seen
13:26." ("Last used ..."), and "Seen since the panel started." while the time
is not known (link.c's word for that is "seen", in the row too). Nothing else:
the times are still in memory.

NOT MADE, OFFERED: the day of the last call kept with the pairing on the card,
so that a row has "20 Dec" after a restart and "never" means never. It is a
line more in picopanel-link.txt, written at most once a day for each reader
and not while a stream goes - HIS TO SAY (the file is the card's; a panel with
older firmware would have to pass over the line). "offline" was not taken for
the word: the panel hears a reader only while its link panel is open or it
asks for something - one that is on and reading a book it has is as silent as
one that is off.

SEEN HERE: pairui.c and canvas.c on the PC, 111's bench again, 248 checks, 0
failed, both sizes; the list as his picture and the three sentences drawn and
looked at, both sizes ("Amazon AFTCUD6595" and "not seen" have room in the
Presto's row); 112's bench of the pages again; both firmwares built, no
warnings. NOT RUN: link.c's one word. NOT SEEN: a board.

THREE AT ONCE (the owner 13:34, a /grab of the Presto's home screen at 13:33,
"3 at once..."; 13:48, the Presto's /log from 13:33:02 on: "Well, I stopped a
couple of them since - it was for a photo"). THE PICTURE: "The Hobbit
[0008433844] / playing on Amazon AFTSS", "Harry Potter and the Deathly Hallows
/ playing on NVIDIA SHIELD Android TV", "7 - The Seventh Gate - Margaret Weis /
playing on MONSTER"; "Readers 4 paired", the signal three bars of four. It is
the most there is: link.c's SLICES_MAX is 3, the box's six lines full with it.

WHAT THE LOG SHOWS (SEEN, the Presto, build 112 or 113 - it does not say):
- MORE WENT ON THAN THE THREE SOUNDS: a copy of the whole of Deathly Hallows to
  the SHIELD (.60; begun 13:31:53 by its end's "678 s", before the log's first
  line), stopped by the reader at 13:43:11 after 698 of 1377 MB; and blocks of
  four other books fetched "beside the book being sent" 13:33:06 - 13:34:24 (a
  reader making its library ready; which reader the lines do not say).
- THE SOUND GOES FIRST, AS MEANT (92, STREAMING FIRST). MONSTER's (.63) sound
  of The Seventh Gate, asked 13:33:04: its first bytes after 58 ms, 14.6 MB in
  18.2 s (0.82 MB/s) and then "has enough for now"; over 13:33:48 - 14879 KB in
  18.8 s of sending, 0.81 MB/s, the longest wait 751 ms; "its card: 2078 pieces
  read ahead by core 1 in 9.2 s, 284 by core 0 at the asking in 0.7 s; on the
  way at a time 15.3 segments (of 16) over 5311 sendings; short of that by the
  player's window 26 times, lwIP's heap 3". The copy's graph for those seconds:
  0.02 MB/s four columns running (16 s), and a block of 334 KB took 13.92 s
  (0.02 MB/s) - both gave way to it. Alone a sound has 1.12 (97).
- A SOUND BESIDE ITS OWN BOOK'S COPY IS THE SLOW ONE: the SHIELD's sound of
  Deathly Hallows, over 13:43:21 - 41113 KB in 100.4 s of sending, 0.42 MB/s,
  asked for 4 times, the longest wait 699 ms, the card's longest read 182 ms;
  "its card: 8411 pieces read ahead by core 1 in 55.3 s, 616 by core 0 at the
  asking in 21.8 s; on the way 11.3 segments (of 16) over 15122 sendings; short
  by the player's window 83 times, lwIP's heap 65". Core 0's 616 pieces took 35
  ms each (1.5 ms when nothing else reads the card, 97's line): they wait for
  the card behind core 1's reading for the copy. NO PLAYER WAITED A SECOND.
- THE COPY: 0.15 - 0.51 MB/s its first 32 s, some 1.1 the next 36, 0.02 - 0.59
  for 40 s from 13:33:01 (the Seventh Gate's sound and the blocks), then some
  1.1 to its end; "held back 48.6 s of that for a player's sound or a reader's
  pages"; resent 322, shut 0, NOMEM 0; the ring full 12836 times (the card
  waiting for the WiFi), the card read at 2.00 MB/s.
- ONE REFUSAL: 13:33:32 MONSTER asked for the whole of The Seventh Gate (/book
  from 0) while the SHIELD's copy held the card's stream - held 5 s, 503
  "another book is being sent - try again" at 13:33:37. One whole-book copy at
  a time (54's end: "the copies of whole books one after another"); a copy of
  1.4 GB holds the stream some twenty minutes. Whether MONSTER asked again is
  not in the log. Its sound was not touched by it (/slice). THE READER'S TO
  TRY AGAIN (handoff-epubunum.md 4).
- THE HOBBIT ON THE FIRE STICK has no line here: it began before 13:33:02 and
  no "over" for it had come by 13:47. The screen stayed dark from 13:33:34
  till a touch at 13:47:24 though the two others were over at 13:43:21 - so
  something was still sent to a reader then; that it was the Fire Stick's
  sound is likely, not seen.
- THE SCREEN, 112's rule on the home screen: lit by a touch at 13:33:07 while
  readers were served, "Paired Readers" and "Settings" left 13:33:12 and :14,
  "screen: dark - a reader is sent something, 20 s after the touch" at
  13:33:34 - twenty seconds after the last of them. A /grab at 13:33:26 of the
  lit screen beside all of it, sent in a second.
NOT A LISTENING TEST - his word: for a photo. What it does not show: the time
from a key to the first sound on any of the three; two sounds' indexes asked
in the same seconds (his 16:33 question in full - here they came a minute
apart); the Fire Stick's figures.

"SCREEN BLANK HAS NO EFFECT" (the owner 13:53: "I've set it to 30 and it still
blanks after my earlier test setting on 1m"). NOT FOUND IN THE CODE: his steps
on the PC bench (1 min kept, raised by "Settings"' plus to 2, 5, 10, 30, the
main loop's facts 4 a second) stay lit 90 s on "Settings", then 30 min on the
home screen, dark by 31 - home.c, menu.c; store.c and main.c's blank_step read
and benched before (112). WHAT DOES OVERRIDE IT, BY DESIGN (99, 112): while a
reader is sent anything the screen is dark 20 s after the last touch (on the
home screen at once) whatever Screen Blank says - "Never" alone keeps it lit.
His 13:48 log has the Fire Stick's Hobbit still being sent at 13:47. ASKED: the
"screen: dark - ..." line of the time ("nothing touched, nothing sent for N
min" - N would say a fault; "a reader is sent something" - the rule), and
whether Screen Blank's time should hold while a reader plays too.

HOW MANY SOUNDS AT ONCE (his question 13:53). By the WiFi: some 1.1 MB/s in
all, an audiobook plays at 8 - 16 KB/s (64 - 128 kbit/s) - dozens. By the code:
SLICES_MAX 3 (sound_t 176 bytes each); CONNS_MAX 6 for everything at once (each
lconn_t 2584 bytes, static SRAM); each sound's FIL malloc'd, some 570 bytes of
the C heap; lwIP's 48 KB not more with more sounds - SLICE_IN_FLIGHT is shared
(pump_slice divides it). The Presto's C heap 11.6 KB: six sounds want some 10
connections, 10 KB more - all of it, unless conns go to PSRAM. The start is
what is slow: each play reads its index (6 - 16 MB) first, and those that
start together share the 1.1 MB/s; core 1 reads ahead for one sound only.

A BOARD OF ITS OWN FOR THE KICKSTARTER (the owner 15:18: "we'll be able to
specify exactly the spec we desire - well, within limits ... possiblky we could
spec the same as a Pico Plus 2w with WiFi 5?"). Answered, nothing decided:
- THE PICO PLUS 2 W'S OWN SPEC (RP2350B, 16 MB flash, 8 MB PSRAM, the RM2
  module) runs this firmware unchanged; the RM2 is a radio module with its
  certification done, which a board of its own then mostly inherits.
- WIFI 5 / 5 GHz: no radio for the RP2350 with a driver in the Pico SDK but the
  CYW43439 (2.4 GHz only) - cyw43-driver is that chip's. A dual-band board
  exists (Elecrow's Pico W5: a Realtek RTL8720DN "BW16" module, 802.11n on
  2.4 and 5 GHz - looked up, not tried); it is a second processor with its own
  network stack, not driven by lwIP here - another way of talking to the radio
  throughout link.c, main.c and setup. Dual-band 802.11ac parts (the CYW43455
  of the Pi 3B+ - 5) want SDIO and a driver nobody has for the RP2350.
- WHAT 5 GHZ WOULD AND WOULD NOT GIVE: a panel on a 5 GHz-only network or a
  mesh that keeps devices off 2.4 (kickstarter.md: the Zero has the same
  limit), and a quieter band - YES. Much more speed - NOT LIKELY: the Pico's
  ceiling is its one-line bus to the radio and lwIP's memory (some 2 MB/s from
  memory at best, 4 above), not the air. And 5 GHz carries less far through
  walls: a panel in a distant room (MEASURING's rule) may do worse on it.
- AN ANTENNA (the owner 15:24: "important for kickstart - wifi antenna. I
  can't see an obvious way to attach one to the Presto or Plus 2W"). THERE IS
  NONE TO ATTACH: the Plus 2 W's RM2 has its antenna on the module itself and
  no connector (Raspberry Pi's product brief: "an on-board single 2.4GHz
  antenna", "full modular certification" - looked up 2026-12-21); the
  certification is for that antenna. The Presto's radio is the same chip -
  whether it is an RM2 too was not looked at. For a board of our own: the
  same CYW43439 comes in other makers' modules with an antenna pin instead
  (Murata's Type 1YN is the one known here - not looked up), certified with
  the antennas their makers list; the driver and this firmware are the same
  for any CYW43439. Or the RM2 kept, at the case's edge, nothing metal near
  it - the Presto's stand already made a difference where the signal was
  weak (4).

## 67. The ResTouch's card, and our own check of it (delivery 116, 2026-12-21)

THE CARD IN THE PC, 21:38 (the owner): dirty, "Windows claims there are errors and
offered to fix them. I declined". 21:41, chkdsk without /f: 160 KB of lost chains
(five clusters of 32 KB), 13 files, 3,905,284 clusters, 3,697,443 free; no other
fault named. So this time there is more than a mark (17's card had none). What
left them is not known: a write cut short, the panel's or the PC's.

21:45: "I'd like our own code to check the card before I change it in any way."
UNTIL IT HAS BEEN CHECKED the card does not go into a panel either: a panel may
write its catalogue and link files at a mount.

MADE: PicoPanel/fatcheck.c - the FAT read whole and its two copies compared; every
chain from the top folder down marked in a map of a bit a cluster (shared, broken,
shorter or longer than the size, entries that cannot be); the FAT again: in use and
in no chain is lost. It is handed a function that reads and knows none that writes.
tools/card_check.c runs it on Windows (card_check F:, as administrator, the volume
opened for reading alone) and says what KIND of thing each lost chain begins with -
never the bytes, they may be the link's keys.
- FOR THE FIRMWARE: 3 KB of code, some 4 KB of work memory, the map (488 KB for
  128 GB) and 1 KB or more of room for the FAT; a card whose map does not fit is
  refused, not guessed.
- THE TWO MARKS DO NOT ALWAYS AGREE: this card's FAT[1], 0x7fffffff, says clean by
  both its bits; only the boot sector's byte 0x41 says dirty. "Eject Card" must
  put right both.
- TRIED ON IMAGES: 18 made cases (17 faults and marks, each told or, where it is no
  fault, passed), fsck.fat beside it; then 600 with random damage, no crash. 27 were
  right here and not to fsck.fat: all but one because it reads on past a folder's
  end mark, where the specification says nothing counts; the one is a short name
  fsck.fat calls bad.
- NOT LOOKED AT: what is in the files; double names; dates; the spare boot sector;
  long-name pieces left alone.
OPEN: by his rule (62: the mark made clean only when nothing is wrong) the panel
would refuse this very card. Whether it may free lost clusters itself: his to say.

## 68. The panel and the card's library: two things (delivery 117, 2026-12-24)

THE OWNER 14:45: "If you switch the SD Cards in the PicoPanels the Panels need
re-pairing, this is obviously wrong". The id travelled with the card since 15, and
was called "right for swaps on one panel" (17, 26, 45): with two panels a swap of
cards was a swap of panels.

READ IN THE CODE AND RUN ON A PC, 116's own functions: with a reader paired with
both, a clean swap kept the pairings (names and nicks crossed); paired with one, that
panel was "not paired"; a blank card with the power off was a new panel; ONE FAILED
READ of the settings file in a running panel was taken for "none", and the card's id
and pairings written over with the panel's.

HIS DESIGN (15:20): the panel has an id and a nick, in flash; a library has an id, on
the card; cards go where they like. The spec: epubunum's notes/Link-libraries.md.

FLASH, from the end: the last sector untouched (E10), store.c's two, ident.c's two.
The two firmware copies end at 10 MB. An image of ident.c's is about 2 KB, eight
pairings of the longest kind.

## 69. A folder of .mp3 files is one book on the panel (delivery 118, 2026-12-28)

THE OWNER 16:30: "I just added 5 audiobooks of mp3s which resulted in 145 "new
books"" - each book a folder of its own, "Landover/Terry Brooks (Magic Kingdom of
Landover) - 02 Black Unicorn" with 26 files. 73 had left it open (37).

READ IN THE CODE: the panel's count, its "Library" and the scan's line in /log were
by files. epubunum's reader (2da7272) asks once a folder and puts the files together
by their album tag, or by their names' numbers; bookmanagerd counts a folder's .mp3
files as one (uLibrary.pas, Totals).

NOW, AS BOOKMANAGERD: the .mp3 files of one folder are one book in the panel's count
and in "Library" - the folder's name, "Audiobook (26 MP3)", the size of them all. One
.mp3 alone in a folder keeps its file's name; those loose in the card's top folder
stay a book each. The scan says "18 books in 163 files - files: 145 new, ...".
- NOT CHANGED: /books, /book, /slice, the revision, and "books" of /libraries (the
  list's length): the reader needs every file, and it reads the tags.
- The catalogue's table is as it was - a card goes between builds; nothing is made
  again.
- WRONG FOR a folder of many books of one .mp3 each: shown as one. The panel does
  not read tags. "CD 1", "CD 2" under a book are two, by those names.

SEEN ON A PC, catalog.c as it is, under ASan and UBSan: five folders of 145 files
among others, five books; the list the same forward and backward; 117's catalogue
taken as it was. 6000 files (1100 books): 3.7 ms a page of the list, 39 before.
SQLite's stack 6.1 KB, 6.8 before (32 bit PC). NOT SEEN: a board.

## 70. A sound taken by blocks (delivery 119)

THE OWNER, 2026-12-29 09:51: "PicoPanel plays all media types but the main menu
display shows "Nothing is playing"". The Presto's log of 09:48:37 - 09:49:20: /book
alone, not one /slice.

ReaderTizen gives its player the sound itself (its src/Feed.ts): a piece of 4 s,
then 8, 16 and 20 s, until 300 s are ahead, then one as each 20 s are heard. In the
log, Chamber of Secrets: 62854 bytes from 7546572, 125798 from 7609426, 251538, then
some 314 KB each, every one begun at the byte the one before it ended; 09:48:57,
09:49:00, 09:49:20. An .mp3's begin some 600 bytes before that (its last frame was
cut). Between them its index, 16 KB at a time, and the pages.

So a sound by blocks is told by pieces that follow each other, and what else does
follow is kept out: a picture or an index read at once comes in full blocks of 512 KB
(Books.ts), an .m4b's index in 16 KB, a comic's pictures have a zip header between.
Two pieces that follow: it plays. A minute with none: it does not.

What this cannot know: a pause (the box says "playing" for up to a minute more), the
last 5 minutes of a book (all given, still heard), a book played from the reader's own
copy. The reader would have to say so.

NOT SEEN: a board.

## 71. A reader says what it plays (delivery 120)

What 70 could not know - a pause, a stop, a book's last 5 minutes, a book played from
the reader's own copy - the reader says: POST /playing?library=L&path=P&state=playing,
paused or stopped. Agreed with ReaderTizen's session (2026-12-29 10:19), whose words
are the reason for most of it:
- the file heard, not the one fetched ahead; file after file of a folder with no
  "stopped" between; "paused" with no "playing" before it, when the TV comes back;
- a TV that goes off says nothing more: 90 s of silence and it is gone;
- "a paused book left open repeats it every 30 s, perhaps for hours": it keeps no
  screen, lit or dark, and no speed;
- 404 "no such call" stays what a server without the call answers;
- fields not known are passed over (a position may come).

Asked for with it: its /book pieces at a /slice's priority. A block had 2 segments on
the way while another's sound waited (92); a piece of what plays has the connection's
16. On the PC: 23360 bytes on the way at once, a page beside it 2920.

NOT SEEN: a board; the speed of two readers at once on the air.

## 72. The first call after some minutes had no answer (delivery 121)

SEEN BY TWO READERS ON TWO TVS. ReaderTizen (2026-12-29 and 30): a PicoPanel silent
for 11 s, and 15 s or more, at a start. ReaderRoku (2026-12-30): "no answer in 5 s"
at 17:31, 17:47, 18:26 and 18:53, then answered at the next asking; its announcements
were heard meanwhile. The panel's log had not a line of it. It was taken for the
install's doing until 18:26: no install, the panel left alone for four minutes.

WHAT LWIP DOES. It keeps a device's hardware address for 5 minutes from when it learnt it
(ARP_MAXAGE), used or not. A SYN from a device it has forgotten cannot be answered: it
asks the network by a broadcast, once a second, five times, and the SYN-ACK waits. ON A
PC, lwIP 2.2 with this firmware's settings, the questions lost: no SYN-ACK in 5 s. A
broadcast goes over the WiFi once, slowly, to whoever listens at that moment.

WHAT IT DOES NOW. The call has its sender's hardware address in its own frame. knock.c is
lwIP's hook for a packet that came: a SYN to 47821 from this network whose address is not
kept, or kept as another's, is told to lwIP as an ARP answer would have been. The SYN-ACK
goes out at once, no question asked.

WHAT THE LOG SAYS, so that the next silence can be told:
- "link: A calls after N s - lwIP had forgotten where it is: told by its call" (N over 60);
- "link: A was answered late - N calls, its connection made M ms after the first": the calls
  came and our answers did not get there;
- nothing at all, and the reader heard nothing: the call never came here.
Two silences in on_accept have a line too: no connection left in lwIP, and all taken.

NOT KNOWN: that this was it. The first start after some minutes alone says so. (A counter-
example: ReaderRoku at 16:21, after twelve minutes, was answered at once - a question that
was not lost.)

NOT SEEN: a board.

## 73. "Format Card" at the panel (delivery 122)

THE OWNER, 2026-12-31: 16:51 "I thought PicoPanel had a Format option..." - it had, since delivery 39,
by /format alone (17), an address to be known -; 17:04 "Yes, it needs to go in PicoPanel - I
needed to format a SD for just kids books"; "Windows won't do it....".

- WHERE: "Settings", "System...", "Device...", over "Factory Reset". "Device" has five rows with it,
  as many as a page shows (menu.c's ROWS): the next one there brings "More".
- THE PAGE says what is in the slot (FAT32 and its books; exFAT, NTFS, blank: what 17 names), and
  why not now: no card; a reader has a book from it, or plays; a file timed. Then "Cancel" and "Format".
- NO CODE is asked, as at "Factory Reset": who touches the panel sees it. Ten seconds with "Cancel"
  (count.c) come first, the readers told meanwhile as before a reset.
- The format is 17's and 42's own, card_format, not touched. Its page: "Formatting", then "Done", or
  "Failed" and what the card is.
- SEEN HERE: menu.c, count.c, canvas.c on a PC, both sizes, each page and touch, under the sanitizers;
  both firmwares built, no warnings of ours. NOT SEEN: a board.

## 74. A card not read asks by itself (delivery 123)

THE OWNER, 2027-01-01: 18:13 "PicoPanel only supports fat32 - rufus has exfat and others - legality?";
18:17 "just want to allow exfat as windows won't format fat32". NO EXFAT STANDS (25; nothing new
found). What was wanted is a large card made ready without Windows: 122's page, put before who
puts such a card in. 18:19 "OK do 123".

WINDOWS, since May 2026 (read on the web, not tried): `format X: /FS:FAT32 /Q` makes FAT32 up to
2 TB on Windows 11 24H2 and 25H2; Explorer's own Format still stops at 32 GB.

- WHICH CARDS (card_offer): named exFAT, NTFS, GPT, Linux, or blank. NOT "FAT32 - damaged",
  "unreadable", "no file system known", another partition type: books may be on it, or it was only
  badly read. Those are named as before, and "Format Card" in "Device" takes them.
- ONCE a card: "Cancel" is the answer until it is put in again. At the panel's start too, for
  one that is in already. A format that failed is not asked again.
- OVER THE HOME SCREEN ALONE: it waits while a page is open, a code is on the screen, a reader is
  sent something, a finger is on it. Left alone until the screen goes dark it was not answered: it is
  there at the next light. The card taken out: it goes.
- THE FIRST SECOND a touch does nothing: "Format" is where the home screen's "Settings" was.
- "Format" leads to 122's ten seconds with "Cancel", and card_format, not touched.
- SEEN HERE: home.c, menu.c, canvas.c on a PC, both sizes, 45 checks each, under the sanitizers, and
  five faults put in: three caught, two changed nothing seen (the waits for a code and for a reader, which
  the code's own branch and the dark screen hold too); card.c's naming on eleven made-up cards; both firmwares
  built (GCC 13.2), no warnings of ours. NOT SEEN: a board; 122's format from the panel was not reported
  on either.

## 75. A card put in comes before anything else (delivery 124)

THE OWNER, 2027-01-02, 123 on the ResTouch. 10:36: the update's "What's New" was on, a card of another
file system put in - "nothing happened. I pressed back and the correct format page + explanation came up so I
formatted it. What SHOULD have happened was as soon as I inserted the "bad" card it should have immediately
switched to the "bad card" format page regardless of the currently displaying page." 10:41, the good card back in
on another page: "There was no indication I'd inserted a card. If a "good" card is inserted it should at least go to
the homepage or maybe the Library page to show what's on the card (if there are zero books library is pointless I
guess). So, inserting a card is a high-priority event that should be handled accordingly."
SO 122'S FORMAT FROM THE PANEL IS SEEN ON A BOARD (the ResTouch), and 123's page.

- A CARD NOT READ: "Format Card" is a layer over the page that is on (home.c's `offered`; menu.c keeps what
  "Settings" was). "Cancel", or the card taken out, leads back to that page; "Format" to the home screen.
- ANY OTHER CARD (home_card_in): every page goes, the home screen at once, the library as soon as the
  catalogue has a book - unless the panel was touched before. "Back" there: the home screen. None: it stays there.
- BOTH light a dark screen, for 20 s though a reader is sent something (as a touch does).
- A CODE ON THE SCREEN is waited for, by both: decided here, told the owner. A finger on the panel too.
- NOT for what is in at the start: a readable card then leaves the home screen on.
- THE SLOT is looked at each second while no card is in use (each 3 s else); a card that answers but will not start
  has 6 tries for it, not 3. One failed read of a card that is still there is no card put in (card_put_in).
- SEEN HERE: home.c, menu.c, canvas.c on a PC, both sizes, 70 checks each, under the sanitizers, five faults put
  in, each caught; card_watch on a made-up slot; both firmwares built (GCC 13.2), no warnings. NOT SEEN: a board.
