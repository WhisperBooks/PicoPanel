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
applies them on the Mac (`unzip -o ~/Downloads/PicoPanel-NN-topic.zip`
in the repository's root) and pushes from there.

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
- The owner's toolchains: notes/toolchain.md (the Mac and the Pi 5;
  what he has set up is not known yet).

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

Last number used: 01
