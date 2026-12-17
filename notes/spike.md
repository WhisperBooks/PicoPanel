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
pico-examples' DHCP and DNS servers (BSD 3-clause) for the portal, a QR
code of "WIFI:T:WPA;S:<name>;P:<password>;;" by fpcBookManager's own
panel/uPanelQr.pas written again in C; the network kept on the card
(sealed with the OTP key later - 11). Asked of the owner: where the
Zero's own is, to match it. THE TIME ZONE COMES WITH IT (the owner
22:17 - 22:19, "Phone setting it is a good plan"): the phone's browser
knows its zone - the setup page sends it with the network, stored as a
POSIX rule for clock.c (15). Proposed as delivery 38 (19 went to the
sending without the copy, 20 - 29 to the graph, /grab, /log, /reset, a stopped book, 30 to the time, 31 to the session's handover, 34 to the morning's comparison, 35 to the watchdog, 36 to a book held for the stream, 37 to its first run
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
