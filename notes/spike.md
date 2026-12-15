# The spike - before deciding anything

Where it began: fpcBookManager's notes/kickstarter.md section 14 (the
Pico model, the Presto 14.7, the ResTouch on the Plus 2 W 14.8). What is
there is not repeated here; this note is where the spike's plan and its
results now live. The owner, 2026-12-15 14:09: a repository of its own,
C/C++ after the MicroPython tests (Free Pascal can target a Pico, but the
WiFi's stack - cyw43, lwIP, mbedTLS - and the boards' drivers are C and
C++).

## 1. The boards (both with the owner since 2026-12-15)

| | Presto | Plus 2 W on the ResTouch 3.5 |
|---|---|---|
| Chip | RP2350B, 8 MB PSRAM, 16 MB flash | the same |
| Radio | RM2 (CYW43439), gSPI by PIO | the same |
| Screen | 480 x 480 ST7701, fed by the chip every frame (PIO + DMA) | 480 x 320 ILI9488, its own memory, written when changed |
| Touch | capacitive | resistive (XPT2046), calibrated |
| Card | SD slot | SD slot wired for SDIO: GPIO 5 CLK, 18 CMD, 19 - 22 D0 - D3 - a PIO driver |
| Pico SDK board | `pimoroni_presto` | `pimoroni_pico_plus2_w_rp2350` |
| First seen | arrived 14:05, its demos running | together and on USB-C 14:05, the backlight on (nothing drives the screen yet) |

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

1. THE PRESTO in MicroPython - `spike/speedtest.py`, MODE "off", "still",
   "draw"; bytes from memory, so the WiFi alone is timed. BEFORE any C
   goes onto it (toolchain.md 5).
2. THE PLUS 2 W in MicroPython - the same, MODE "off": the baseline.
3. THE SAME IN C - `spike/speedtest_c` on both: MicroPython's cost seen
   by the difference, and C's numbers the ones that count.
4. THE RESTOUCH'S SCREEN, TOUCH AND CARD - Waveshare's demo (its SPI
   line settles SPI0 or SPI1); the card by a PIO SDIO driver.
5. THE REAL SPIKE in C: /info, /books, /book (link 1) from the card,
   announced by UDP, a real reader (the Boox) - the same book from the
   same card on both boards; then questions 3 - 5.

Every timing: three runs, the board where it would sit, its RSSI written
down (distance from the router changes more than anything else).

## 4. Results

| When | Board | Test | Mode | RSSI dBm | MB/s | Notes |
|---|---|---|---|---|---|---|
| | | | | | | |

For comparison: the Zero 2 W sent an 842 MB book at 2.47 MB/s
(measured 2026-12-12, fpcBookManager notes/download-while-playing.md 1).

## 5. Not known yet - to check on the boards

- Waveshare's page says the LCD is on SPI0; GPIO 10 - 12 are SPI1's.
- Whether carlk3's no-OS-FatFS-SD-SDIO-SPI-RPi-Pico takes the ResTouch's
  SD pins (CLK 5 is far from D0 19).
- The Plus 2 W's A2 silicon (erratum RP2350-E9) and the touch IRQ (GPIO
  17): expected fine, the XPT2046 drives it low; else poll.
- Range: the Plus 2 W behind the ResTouch's board, the Presto in its
  aluminium stand.
