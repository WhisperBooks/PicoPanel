# The toolchains - C/C++ and MicroPython

The owner, 2026-12-15 14:17: "I'll need to sort out the toolchains =
C/C++ + MicroPython". For the Mac (Apple silicon; where the zips are
applied and pushed) and the Pi 5 (Debian 13). Either builds; both may.

SEEN HERE (the cloud workspace, x86-64 Ubuntu): Pico SDK 2.3.1 with
apt's arm-none-eabi-gcc 13.2.1 and CMake 3.28 builds spike/speedtest_c
for pimoroni_pico_plus2_w_rp2350 and pimoroni_presto, no warnings. NOT
SEEN: anything below on the Mac or the Pi.

## 1. C/C++: the Pico SDK

Two ways; the second is what this repository's READMEs write.

### 1a. VS Code and Raspberry Pi's "Raspberry Pi Pico" extension

It downloads the SDK, the Arm toolchain, CMake, Ninja and picotool by
itself, per SDK version, on macOS, Windows and Linux (the Pi too).
Easiest for a first build; open `spike/speedtest_c` with its "Import
Project" and choose the board. The WiFi comes from `wifi.cmake` (3).

### 1b. By hand

**Mac:**

    xcode-select --install                    # already there for fpc: git, clang
    brew install cmake ninja
    brew install --cask gcc-arm-embedded      # Arm's toolchain, WITH its C library
    mkdir -p ~/pico && cd ~/pico
    git clone -b 2.3.1 https://github.com/raspberrypi/pico-sdk.git
    cd pico-sdk && git submodule update --init
    echo 'export PICO_SDK_PATH=$HOME/pico/pico-sdk' >> ~/.zshrc

The cask, not Homebrew's `arm-none-eabi-gcc` formula: as far as is
known here the formula comes without newlib, the C library the SDK
links - to check if the cask is unwanted.

**Pi 5:**

    sudo apt install cmake ninja-build build-essential git \
        gcc-arm-none-eabi libnewlib-arm-none-eabi libstdc++-arm-none-eabi-newlib
    mkdir -p ~/pico && cd ~/pico
    git clone -b 2.3.1 https://github.com/raspberrypi/pico-sdk.git
    cd pico-sdk && git submodule update --init
    echo 'export PICO_SDK_PATH=$HOME/pico/pico-sdk' >> ~/.bashrc

**picotool** (makes the .uf2): when none is installed, the SDK fetches
it from GitHub and builds it with the host's compiler at the first
build - seen here ("No installed picotool with version 2.3.0 found -
building from source"). Once for every build folder unless
`PICOTOOL_FETCH_FROM_GIT_PATH=$HOME/pico/picotool` is in the
environment (built once, kept there). Without libusb it still makes
.uf2 files; only its talking to a board over USB needs libusb
(`brew install libusb pkg-config` / `sudo apt install libusb-1.0-0-dev
pkg-config`) - not needed: a .uf2 is dropped onto the board's drive.

`git submodule update --init` takes all the SDK's submodules (TinyUSB is
the big one); the WiFi needs lib/cyw43-driver, lib/lwip and lib/mbedtls,
USB serial needs lib/tinyusb.

## 2. A build

    cd spike/speedtest_c
    cmake -B build -G Ninja -DPICO_BOARD=pimoroni_pico_plus2_w_rp2350
    cmake --build build

`-DPICO_BOARD=pimoroni_presto` for the Presto (a build folder each:
`-B build-presto`). The board: hold BOOT (the Presto: its BOOT button
on the back - to check which), plug in USB-C, drop `build/speedtest.uf2`
onto the drive RP2350 that appears. Its prints: USB serial -
`screen /dev/tty.usbmodem* 115200` on the Mac, `screen /dev/ttyACM0` on
the Pi (Ctrl-A K ends), or Thonny's/VS Code's serial monitor. The first
lines wait up to 5 s for a terminal.

## 3. The WiFi for C builds

`cp wifi.cmake.example wifi.cmake` at the repository's root, filled in.
git ignores it. `-DWIFI_SSID=... -DWIFI_PASSWORD=...` or the
environment's `WIFI_SSID` / `WIFI_PASSWORD` do instead. THE PASSWORD IS
IN THE .uf2: never pass one on. 2.4 GHz networks only.

## 4. MicroPython

**Firmware:**
- Presto: comes with Pimoroni's MicroPython, a launcher and examples.
  Newer firmware: Pimoroni's `presto` repository's releases.
- Pico Plus 2 W: Pimoroni's `pimoroni-pico-rp2350` releases. Owners on
  Pimoroni's forum report the `pico_plus2_rp2350` build has the WiFi
  for the Plus 2 W (the name says nothing of it); a build named for the
  Plus 2 W, if a release lists one, is the one to take.

**Tools** (either):
- Thonny (thonny.org; `brew install --cask thonny`; on Raspberry Pi
  OS's desktop already): Tools > Options > Interpreter > MicroPython
  (Raspberry Pi Pico), the port. Its Files pane copies to and from the
  board.
- mpremote (`pipx install mpremote`, or `pip install --user mpremote`),
  from a terminal - the Pi 5 without a desktop too:

      mpremote run spike/speedtest.py          # runs it, prints here, saves nothing
      mpremote cp spike/speedtest.py :          # saves it on the board
      mpremote ls                               # what is on the board

## 5. Moving a board between MicroPython and C

A .uf2 dropped onto the board replaces its firmware. MicroPython's files
(the Presto's launcher and examples) are in the same flash: a C build may
overwrite them, and putting MicroPython back does not bring them back.
SO, ON THE PRESTO: the MicroPython timings first (spike.md); then copy
its files off (Thonny's Files pane, or `mpremote cp -r :lib .` and each
file) before the first C build goes on. The Plus 2 W has nothing of
yours on it to lose.
