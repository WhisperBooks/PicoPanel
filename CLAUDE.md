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
  - nothing else brought in silently.
- NOTHING ON A BOARD IS SEEN HERE: the cloud workspace builds (below) but
  has no board. Say in every delivery, ONCE, what was built here and
  what only the boards can show.
- THE OWNER BUILDS AND TESTS EACH DELIVERY AS IT COMES (fpcBookManager's
  rule): "next" after a delivery means it built and was right; what is
  wrong he says. Never ask him for a build before going on.
- ASCII-only sources; a comment on every declaration (a function, a
  type, a field, a constant, a #define).
- No warnings: a build here with a warning is not delivered.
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
  hall - the Zeros' spot) and where a box would sit; two or three runs,
  the best kept; the RSSI written down where it can be seen. A result
  goes into spike.md 4 with its board, code, place and date.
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

Last number used: 05
