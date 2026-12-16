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

A REAL BOOK TO THE SHIELD (10, 2026-12-16): 797 MB in 628.6 s = 1.33 MB/s,
steady - the card's read-ahead the likely limit, not the WiFi.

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
