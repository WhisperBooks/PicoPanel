# CLAUDE.md - working rules for this repository

Read README.md first, then this file, then notes/spike.md. Keep all three
up to date with every change. The rules follow fpcBookManager's and
epubunum's CLAUDE.md (same owner, same conventions); where this file is
silent, those apply.

## What this is

PicoPanel: a BookManager in firmware on an RP2350 board - the books on
an SD card, served over WiFi by epubunum's link, with the server's own
screen and touch on the same board. fpcBookManager (Free Pascal,
bookmanagerd + bookpanel on a Raspberry Pi) is the working reference
for everything a reader sees; epubunum's notes/Link-protocol.md is the
link's own text.

THE SPIKE FIRST (notes/spike.md): measure before building. Nothing of
the product exists yet.

## Rules

- LANGUAGES (the owner 2026-12-15 14:09): C/C++ on Raspberry Pi's Pico
  SDK for the firmware; MicroPython for throwaway measurements only
  (spike/*.py) - never product code in Python. The spike's C is C11.
  The product's language (C or C++17 written plainly, for Pimoroni's C++
  drivers) is decided when it begins - ask.
- The Pico SDK is the floor: 2.3.1 is what was built here. Libraries
  only from the SDK (cyw43-driver, lwIP, mbedTLS, TinyUSB, btstack) or
  named in notes with why (a PIO SDIO driver, Pimoroni's Presto drivers)
  - nothing else brought in silently. In the spike so far: Pimoroni's
  ST7701 driver written again in C (presto_screen.c, MIT - their notice
  kept in it and in presto_st7701.pio), Daniel Hepper's font8x8
  (public domain) - notes/spike.md 7; and the ResTouch's setup values
  and command format from Waveshare's demo (LCD_Driver.c), not their
  code - notes/spike.md 8; and Carl Kugler's no-OS-FatFS-SD-SDIO-SPI-
  RPi-Pico with ChaN's FatFs, VENDORED in lib/ (VENDORED.txt: tag,
  commit, what was taken) - notes/spike.md 9. Vendored code is not held
  to this file's rules (ASCII, comments) and is built with the SDK's
  flags; FatFs's settings are ours (spike/speedtest_c/ffconf.h).
- NOTHING ON A BOARD IS SEEN HERE: the cloud workspace builds (below) but
  has no board. Say in every delivery, ONCE, what was built here and
  what only the boards can show.
- THE OWNER BUILDS AND TESTS EACH DELIVERY AS IT COMES (fpcBookManager's
  rule): "next" after a delivery means it built and was right; what is
  wrong he says. Never ask him for a build before going on.
- ASCII-only sources; a comment on every declaration (a function, a
  type, a field, a constant, a #define).
- No warnings: a build here with a warning is not delivered. Our own
  sources build with -Wall -Wextra (CMakeLists.txt; the SDK's as it
  builds them).
- SECRETS (fpcBookManager's rules, the same): a token, the link site's
  key, a pairing code or an activation key is never logged, never
  printed, never in an answer other than the one that hands it over. The
  WiFi password of a spike build is compiled in from wifi.cmake (git
  ignores it) - never in a tracked file, never printed.
- NO EXFAT, EVER (the owner 2026-12-15 14:36; Microsoft: "a license is
  required in order to implement exFAT and use it in a product or
  device", open source or not - only the Linux kernel's own driver is
  covered, by the GPLv2, and this is not Linux). The card is FAT32:
  FatFs with FF_FS_EXFAT 0. An exFAT card is reported, not read; the
  firmware may offer to format it FAT32 (asked first - it erases the
  card). A book is at most 4 GB (FAT32's limit) - none seen is near it.
- MEASURING (2026-12-15, notes/spike.md 4): never on the owner's desk (a
  laptop and two monitors cut a board to a sixth); by the router (the
  hall, a metre or two off) and where a box would sit; two or three
  rounds of the modes by the loop, the board untouched, the best kept;
  the RSSI written down where it can be seen. A result goes into
  spike.md 4 with its board, code, place and date. The hall is NOT "the
  Zero's spot" (the owner 2026-12-16 11:19: the Zero usually sits at
  the end of the bed). Where the signal is weak one run says little
  (40 % between rounds at the end of the bed).
- THE BOARDS (2026-12-15 18:28): the Presto; a Pico Plus 2 W getting
  headers, then ON THE RESTOUCH (the Presto's twin but for the screen); a
  Pico 2 WH from 12-16 (the cheaper board); a Pico Plus 2 WITHOUT WiFi
  (no-network work: the card, touch). Never say a board has a radio, or
  what goes where, without the owner saying so - the "Plus 2 W" on the
  ResTouch was a Plus 2 (an afternoon lost), and delivery 04 put the
  Pico 2 WH on the ResTouch where the owner meant the Plus 2 W.
- WHAT A CALLER SAYS IS CHECKED BEFORE IT IS USED: numbers clamped before
  use, a path served only when it is an .epub inside the book folder.
- A change to what a reader sees is a change to the link: it belongs in
  epubunum's notes/Link-protocol.md first.
- No absolute paths, user names, machine names, e-mail addresses or
  WiFi names in tracked files.
- VERSIONS: every delivery sets PICOPANEL_BUILD in version.h.
- A ZIP WITH A CMakeLists.txt RESETS THE BOARD (2026-12-16 09:03): the
  extension's Switch Board keeps its choice in the line
  `set(PICO_BOARD ... CACHE STRING "Board type")` of CMakeLists.txt, so
  a delivery carrying that file puts the board back to the Plus 2 W.
  Ship CMakeLists.txt only when it really changes (07 carried it for a
  comment - the owner's next build was the Plus 2 W's on the Presto,
  "no image"); when it does, say in the delivery, at the top: Switch
  Board again. The board's first serial line names the board built for
  - check it first when a board misbehaves.

## Deliveries

The repository is WhisperBooks/PicoPanel. Zips are
PicoPanel-NN-topic.zip: only the files changed since the one before,
paths from the repository's root. Never commit or push. The owner
builds on Windows (2026-12-15 14:30) and applies each zip in the
repository's root (PowerShell: `Expand-Archive -Force
$HOME\Downloads\PicoPanel-NN-topic.zip .`; or `unzip -o` where there is
one).

- THE CLOUD WORKSPACE BUILDS THE FIRMWARE (delivery 01): `apt-get install
  cmake gcc-arm-none-eabi libnewlib-arm-none-eabi
  libstdc++-arm-none-eabi-newlib build-essential`; the Pico SDK cloned
  (`git clone --depth 1 https://github.com/raspberrypi/pico-sdk.git`,
  then `git submodule update --init --depth 1` for lib/cyw43-driver,
  lib/lwip, lib/mbedtls, lib/tinyusb, lib/btstack); PICO_SDK_PATH set;
  picotool is fetched and built by the SDK at the first build. Build for
  BOTH boards (pimoroni_pico_plus2_w_rp2350, pimoroni_presto) before
  delivering, with a made-up WiFi (-DWIFI_SSID=test
  -DWIFI_PASSWORD=testtest).
- THE OWNER'S TOOLCHAIN IS WINDOWS ONLY (2026-12-15 14:30 - 14:31: "windows
  build host", "should not need the Pi5 either"): VS Code's Raspberry Pi
  Pico extension, Thonny, a Raspberry Pi Debug Probe - notes/toolchain.md.
  Never write a step that needs a Mac, a Pi or WSL. Commands for him are
  PowerShell (curl.exe, not curl).
- EVERY CMakeLists.txt OF A PROGRAM BEGINS WITH THE EXTENSION'S BLOCK
  ("DO NOT EDIT THE FOLLOWING LINES ...") word for word, versions from
  its bundle for the SDK used (pico-vscode's data/<version>/
  versionBundles.json: SDK 2.3.1 = toolchain 15_2_Rel1, picotool
  2.3.1), so the extension takes it as it is. Test it here with a fake
  .pico-sdk folder in a fake HOME (its scripts/pico-vscode.cmake, the SDK
  as sdk/2.3.1, /usr as toolchain/15_2_Rel1) and PICO_SDK_PATH unset.

## Where things stand

Delivery 01 (the repository's first): THE SPIKE'S START. Files:
README.md, CLAUDE.md, .gitignore, version.h (1), wifi.cmake.example,
notes/spike.md, notes/toolchain.md, spike/speedtest.py,
spike/speedtest_c/ (CMakeLists.txt, pico_sdk_import.cmake from SDK
2.3.1, lwipopts.h, main.c).
- WHY (the owner, 2026-12-15): 13:26 - 14:09 in fpcBookManager's
  session (its deliveries 77 - 78): the ResTouch 3.5 on the Pico Plus 2
  W and the Presto, both on his desk by 14:05; "this should go in a new
  repo ... C/C++ seems a better fit after Python tests"; 14:16 this
  repository (an empty .gitignore); 14:17 "I'll need to sort out the
  toolchains = C/C++ + MicroPython" - notes/toolchain.md.
- spike/speedtest.py: the MicroPython timing given in that session
  (14:05) - WiFi joined, power saving off, GET /N answered with N MB from
  memory; MODE off / still / draw for the Presto's screen.
- spike/speedtest_c: the same in C - lwIP's raw API by polling, the body
  pointed at (tcp_write without copy) from a static 64 KB pattern, 16
  segments in flight (lwipopts.h), timed from the header given to lwIP to
  the last byte acknowledged; prints on USB serial. One connection at a
  time. No screen started.
- SEEN HERE: speedtest_c built for pimoroni_pico_plus2_w_rp2350 and
  pimoroni_presto (SDK 2.3.1, arm-none-eabi-gcc 13.2.1), no warnings;
  speedtest.py parses (CPython's compiler - not MicroPython's).
- NOT SEEN: either test on a board; the toolchain steps on the Mac or the
  Pi.

Delivery 02 (on top of 01): WINDOWS ONLY. Files: notes/toolchain.md
(written anew), spike/speedtest_c/CMakeLists.txt, spike/speedtest_c/main.c
and spike/speedtest.py (the curl line they print), README.md,
notes/spike.md, .gitignore, CLAUDE.md, version.h (2).
- WHY (the owner 2026-12-15): 14:30 "windows build host so toolchain is
  bad"; 14:31 "This should not need the Pi5 either"; 14:33 "I also have
  a PicoProbe upstairs" (a Raspberry Pi Debug Probe).
- NOW: toolchain.md is Windows alone - VS Code's Raspberry Pi Pico
  extension (it fetches SDK, toolchain, CMake, Ninja, picotool, OpenOCD
  into %USERPROFILE%\.pico-sdk; Import Project), Thonny for
  MicroPython, the Debug Probe by SWD (Debug Project; cmsis-dap), USB
  serial by VS Code's Serial Monitor or PuTTY, the timing by curl.exe in
  PowerShell, the 128 GB cards to FAT32 by Rufus. CMakeLists.txt begins
  with the extension's own block (read from pico-vscode's
  scripts/pico_project.py and pico-vscode.cmake, extension 0.23.1), and
  PICO_BOARD is a cache entry (the extension's board choice).
- SEEN HERE: speedtest_c built for both boards by PICO_SDK_PATH, and for
  the Presto by the extension's layout alone (a fake .pico-sdk, no
  PICO_SDK_PATH) - no warnings.
- NOT SEEN: anything on Windows; whether Import leaves CMakeLists.txt
  alone; where the Plus 2 W's debug connector is with the ResTouch on;
  the Presto's SWD.

Delivery 03 (on top of 02): NO EXFAT. Files: CLAUDE.md (the rule),
notes/spike.md, notes/toolchain.md (7), version.h (3).
- WHY (the owner 2026-12-15 14:36): Microsoft says a licence is required
  to implement exFAT in a product or device; its licensing pages agree
  (fpcBookManager delivery 79, kickstarter.md 14.8.4). The 128 GB cards
  go FAT32 for good, by Rufus on Windows.
- SEEN HERE: nothing to build (notes and the version only); speedtest_c
  still builds for both boards.

Delivery 04 (on top of 03): THE FIRST NUMBERS. Files: notes/spike.md
(the boards corrected, results 4, the order 3, covers 6),
notes/toolchain.md (board names, 4's firmware, 8 new: what the first day
on Windows taught), README.md, .gitattributes (new), CLAUDE.md,
spike/speedtest_c/CMakeLists.txt, version.h (4).
- WHY (the owner 2026-12-15, 14:45 - 18:18): the extension imported and
  built on Windows; the C test on the "Plus 2 W" on the ResTouch said
  "Failed to start CYW43" - 16:32 "it's not a W"; the Plus 2 W found
  (no headers) and timed on USB; the Presto timed in MicroPython and in C
  at the desk, the end of the bed and by the router (spike.md 4).
- IN SHORT: a Pico in C 1.5 - 1.6 MB/s by the router (the Presto 1.60,
  the Plus 2 W 1.45) - two-thirds of the Zero 2 W; MicroPython a third of
  C; the desk's noise a sixth; the Presto's stand directional where the
  signal is weak, free by the router.
- .gitattributes: everything LF - the extension's pattern for the board
  line fails on CRLF ("Board: unknown" was seen with CRLF). Once after
  applying: `git add --renormalize .`, commit.
- CMakeLists.txt stops when wifi.cmake still has the example's words (the
  board looked for "your-ssid" with an old .uf2 - 17:17).
- covers (spike.md 6): the owner's idea, written down, not decided - a
  link change, epubunum first.
- SEEN HERE: speedtest_c built for pimoroni_presto,
  pimoroni_pico_plus2_w_rp2350 and pico2_w, no warnings; a configure with
  wifi.cmake's example words stops with the new message.
- NOT SEEN: .gitattributes on the owner's Windows checkout.

Delivery 05 (on top of 04): WHICH BOARD GOES WHERE. Files:
notes/spike.md (1, 3, 5), README.md, CLAUDE.md, version.h (5).
- WHY (the owner 2026-12-15 18:28): "wrong" - headers go onto the Pico
  Plus 2 W and it goes on the ResTouch; the Pico 2 WH (tomorrow) is
  besides. 04 had put the Pico 2 WH on the ResTouch.
- SEEN HERE: nothing to build but the version (speedtest_c not changed).

Delivery 06 (on top of 05): THE PRESTO'S SCREEN WHILE SENDING (spike.md
3.2, 7). Files: spike/speedtest_c/main.c, CMakeLists.txt,
presto_screen.c, presto_screen.h, presto_st7701.pio, font8x8.h (the last
four new); notes/spike.md (3, 4, 7 new), notes/toolchain.md (1: pioasm),
README.md, CLAUDE.md, version.h (6).
- WHY: "next" after 05 - spike.md 3.2, the next step: the Presto's
  screen fed while sending, in C.
- NOW: on the Presto, speedtest_c starts the screen at power-on (still,
  the address shown) and the address sets the mode: /64/off, /64/still,
  /64/draw, /64/half (240 x 240 from SRAM); /64 keeps the last. Core 1
  does all of the screen (setup, feed interrupts, drawing); core 0
  sends. The board's line adds the mode, pictures/s drawn and frames/s
  fed. The feed is Pimoroni's driver in C (the timing words checked
  against theirs here, two frames, the same). The picture (450 KB) is in
  PSRAM by the SDK's hardware_psram. Other boards: no screen, /N or
  /N/off (anything else refused, 400).
- SEEN HERE: speedtest_c built for pimoroni_presto,
  pimoroni_pico_plus2_w_rp2350 and pico2_w, our files with -Wall
  -Wextra, no warnings; the Presto's also by the extension's layout (a
  fake .pico-sdk, no PICO_SDK_PATH), the same .uf2; the address parser
  run on the PC (13 requests as meant); the picture placed at 0x11000000
  (PSRAM) and the interrupts in SRAM (the map).
- NOT SEEN: anything on the Presto - the panel starting from this C,
  its colours, off and back on, half; pioasm by the extension on
  Windows.

Delivery 07 (on top of 06): THE PICTURE IN SRAM. Files:
spike/speedtest_c/presto_screen.c, presto_screen.h, main.c, lwipopts.h,
CMakeLists.txt; notes/spike.md (3, 4, 7), CLAUDE.md, version.h (7).
- WHY (the owner 2026-12-16 08:49, a photo): "Messy screen" - 06's
  panel started, text white on black, but every bright pixel streaked
  to the right: the picture was in PSRAM, which gives about 20 MB/s
  when the flash's reads break in, and the panel takes 25 (spike.md 7).
  Pimoroni's MicroPython keeps the picture in SRAM.
- NOW: the 480 x 480 picture in SRAM (450 KB; half uses its first
  quarter); on the Presto lwIP's heap and pools in PSRAM (as Pimoroni's
  MicroPython) and the pattern 8 KB; about 40 KB of SRAM left. The
  Presto's "off" now has lwIP in PSRAM - not delivery 04's. The other
  boards unchanged in what they run.
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w (and the Presto's by the extension's layout), -Wall -Wextra,
  no warnings; the map: the picture in SRAM, lwIP's memory at
  0x11000000 on the Presto, in SRAM on the others.
- NOT SEEN: the Presto - a clean picture, the colours, off and back
  on, half, and the timings.

Delivery 08 (on top of 07): NOTES ONLY. Files: CLAUDE.md (the rule
above), notes/toolchain.md (8), version.h (8).
- WHY (the owner 2026-12-16 08:57 - 09:03): "no image" after 07; the
  serial line said "on pimoroni_pico_plus2_w_rp2350" - 07's
  CMakeLists.txt had reset the board. Its timing (0.39 MB/s, -70 dBm,
  stopped at 57 %) was the Plus 2 W's build at the desk: not a result.
- SEEN HERE: nothing to build but the version.

Delivery 09 (on top of 08): THE PRESTO'S RESULTS; THE RESTOUCH'S SCREEN.
Files: spike/speedtest_c/screen.h (presto_screen.h renamed - the owner
deletes presto_screen.h), restouch_screen.c (new), presto_screen.c,
main.c, lwipopts.h, CMakeLists.txt (the board to Switch again);
notes/spike.md (3, 4, 5, 7, 8 new), README.md, CLAUDE.md, version.h (9).
- WHY (the owner 2026-12-16 09:23 - 09:43): the Presto timed in four
  modes (two rounds, his room) with photos; "if it's expected just
  continue" - spike.md 3.2's next: the ResTouch's screen.
- PRESTO, IN SHORT: no cost to the sending that can be measured (still,
  draw, half within the noise; draw redrew 157 pictures/s); colours,
  off and back on right; draw's stripes expected. Its "off" by the
  router still wanted (lwIP in PSRAM against 04's 1.60).
- NOW: the Plus 2 W and Pico 2 W builds drive the ResTouch's ILI9488 on
  SPI1 (37.5 MHz), core 1 drawing in 32-line strips sent by DMA; off,
  still (one picture, then nothing), draw; no half. SCREEN_PRESTO and
  SCREEN_RESTOUCH from CMakeLists.txt; lwIP in PSRAM on the Presto only.
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w (and the Plus 2 W's by the extension's layout), -Wall -Wextra,
  no warnings; the strip drawing run on the PC and its ten strips put
  together into the right picture.
- NOT SEEN: the ResTouch's panel from this code at all - its setup,
  the command format, 37.5 MHz, which way up; any timing.

Delivery 10 (on top of 09): THE RESTOUCH TIMED - NOTES ONLY. Files:
notes/spike.md (3, 4, 8), CLAUDE.md, version.h (10).
- WHY (the owner 2026-12-16 09:59 - 10:43): the ResTouch on the Plus 2
  W, photos and runs - single runs at the end of the bed, then three
  rounds there and by the router.
- IN SHORT: the ResTouch's screen costs the sending nothing that can be
  measured (by the router off 1.65, still 1.73, draw 1.70 at best -
  the best Pico figure yet); it does not shade the radio; the backlight
  idea from the single runs was noise (40 % between rounds at the end
  of the bed). Question 2.2 answered for both screens.
- SEEN HERE: nothing to build but the version.

Delivery 11 (on top of 10): WHAT LWIP IN PSRAM COSTS; THE ZERO TIMED.
Files: spike/speedtest_c/CMakeLists.txt (a function per firmware; the
board to Switch again), lwipopts.h, presto_screen.c, main.c;
notes/spike.md (3, 4, 7), README.md, CLAUDE.md, version.h (11).
- WHY (the owner 2026-12-16 10:59 - 11:41): the Presto timed three
  inches from the router three ways round, 1.3 - 1.4 at best against
  04's 1.60; the Zero 2 W by the router by the same curl test, 3.13;
  the Boox broken, the SHIELD for step 5; the Zero usually at the end
  of the bed, not in the hall.
- NOW: on the Presto, Compile makes speedtest.uf2 and speedtest_sram.uf2
  (lwIP in SRAM, the picture 240 x 240 in every mode) - off against off
  in one spot says what lwIP in PSRAM costs. Other boards: as before.
- SEEN HERE: built for pimoroni_presto (both firmwares),
  pimoroni_pico_plus2_w_rp2350 and pico2_w, -Wall -Wextra, no warnings;
  the Presto's by the extension's layout, the same .uf2s; the map:
  speedtest_sram's lwIP heap and pools in SRAM, speedtest's at
  0x11000000.
- NOT SEEN: speedtest_sram on the Presto at all.

Delivery 12 (on top of 11): THE PRESTO FAST; THE CARD. Files: lib/
(new: no-OS-FatFS-SD-SDIO-SPI-RPi-Pico, vendored), spike/speedtest_c/
card.c, card.h, ffconf.h (new), main.c, CMakeLists.txt (the board to
Switch again); notes/spike.md (3, 4, 9 new), README.md, CLAUDE.md,
version.h (12).
- WHY (the owner 2026-12-16 11:45 - 12:10): speedtest_sram ran 1.9 -
  2.0 MB/s by the router - lwIP in PSRAM had cost a third; the Zero 2 W
  3.13 and the Pi 5 (wired 117, WiFi 15 - 26) by curl; "what will the
  picture be for?" - bookpanel's codes, QR code and lists, so 240 x 240
  ("OK"); "what's next? SD?"; the Harry Potter books on a FAT32 card.
- NOW: the Presto's one firmware has lwIP in SRAM and the 240 x 240
  picture (speedtest_sram is gone); it mounts the card and picks its
  biggest file: /N/read times the card alone, /N/card card and WiFi.
  SPI0 at 25 MHz, not SDIO (spike.md 9). Other boards: no card yet.
- SEEN HERE: built for pimoroni_presto (also by the extension's
  layout, the same .uf2), pimoroni_pico_plus2_w_rp2350 and pico2_w, our
  files -Wall -Wextra, no warnings (the library's too, with the SDK's
  flags); our ffconf.h first in the include path and no exFAT code in
  ff.c.o; the address's new words run on the PC.
- NOT SEEN: any card read on the board - the driver's start on the
  Presto's SPI0, 25 MHz, the speed.

Delivery 13 (on top of 12): THE CARD READ AHEAD. Files:
spike/speedtest_c/card.c, card.h, main.c, presto_screen.c;
notes/spike.md (9), CLAUDE.md, version.h (13). No CMakeLists.txt: the
board stays as switched.
- WHY (the owner 2026-12-16 12:50 - 13:03, at the desk): the card
  alone read 2.43 MB/s; card to WiFi 0.56 against the WiFi alone's
  1.03 - core 0 reading the card left the WiFi unserved.
- NOW: /N/card - core 1 reads the file ahead into four 16 KB buffers,
  core 0 sends from them (the main loop gives lwIP what is ready).
  /N/read unchanged.
- SEEN HERE: built for the three boards, -Wall -Wextra, no warnings.
- NOT SEEN: the stream on the board - core 1 reading the card while the
  screen's interrupts run there; the speed.

Delivery 14 (on top of 13): NOTES ONLY. Files: notes/spike.md (9),
CLAUDE.md, version.h (14).
- WHY (the owner 2026-12-16 13:11 - 13:25): builds 12 and 13 by the
  router, the same spot: card 0.85 -> 1.2 against off 1.2 - 1.5 - the
  read-ahead works; a ceiling near 1.2 to watch.
- SEEN HERE: nothing to build but the version.

Delivery 15 (on top of 14): THE LINK - A REAL BOOK TO THE SHIELD. Files:
spike/speedtest_c/link.c, link.h, sha256.c, sha256.h (new), card.c,
card.h, main.c, lwipopts.h, CMakeLists.txt (the board to Switch again);
notes/spike.md (3, 4, 10 new), README.md, CLAUDE.md, version.h (15).
- WHY (the owner 2026-12-16 16:57 - 17:03): the Pico 2 WH on the
  ResTouch timed (1.75 by the router, the screen nothing); "ok" to step
  5; "What do Zero's do when code is on? ... That's the one to use":
  link 2, pairing by the reader's code. Left open by him, assumed: the
  code typed from the PC (a touch keypad later), pairings on the card.
- NOW: the Presto announces itself as BookManager (link 2) and serves
  /info (proved), /books, /book (from the card, core 1 reading ahead),
  /bye - signed calls; pairs with a reader that shows a code, from the
  PC (/readers, /pair/N, /code/NNNNNN on port 8000); the token kept on
  the card. No /slice yet.
- SEEN HERE: built for the three boards (and the Presto's by the
  extension's layout), -Wall -Wextra, no warnings; the hashes' self-test
  (FIPS, RFC 4231, Link-protocol 12a and 12c) run on the PC - passed;
  the request parsing run on the PC (a signed target's '+' kept, a
  query's made a blank, headers of any case, an announcement's JSON).
- NOT SEEN: any of the link on the board or with the SHIELD - the
  announcements heard, the pairing, the proof the SHIELD checks, /books
  as it reads them, a book's download and its speed.

Delivery 16 (on top of 15): A BIGGER READ-AHEAD, /N/stream, PROGRESS ON
THE SCREEN. Files: spike/speedtest_c/card.h, link.c, link.h, main.c,
presto_screen.c, restouch_screen.c, screen.h; notes/spike.md (10, 11
new), CLAUDE.md, version.h (16). No CMakeLists.txt: the board stays.
- WHY (the owner 2026-12-16 17:20 - 17:59): 797 MB to the SHIELD in
  628.6 s = 1.33 MB/s, steady, paired first time; "some info on the
  screen might have helped - e.g. sending <bookname> with a progress
  readout on the next line every second (same line)"; "leave OTP for
  the very end as an optional enhancement".
- NOW: the read-ahead 4 x 32 KB (was 4 x 16 KB; SRAM's end 0x2006f5fc,
  64 KB more, 68 KB still free below the stacks); /N/stream times core
  1's read-ahead alone; a link download shows "sending <book>" and
  "N / M MB R MB/s" each second (posted to core 1 without waiting,
  dropped if it has not drawn the one before; the signal not read
  again), then the rate and time at its end. /N/card and /N/read
  refused while a book is being sent.
- SEEN HERE: built for the three boards (and the Presto's by the
  extension's layout - the same .uf2), -Wall -Wextra, no warnings.
- NOT SEEN: anything on the board - /stream's speed, whether the bigger
  slots lift the link from 1.33, the progress lines.

Last number used: 16
