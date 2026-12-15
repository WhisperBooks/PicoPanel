# PicoPanel - a BookManager on a Pico

A BookManager in firmware on an RP2350 board with WiFi, a touch screen
and an SD card: the books on the card, served over WiFi to epubunum's
readers, and the server's own screen on the same board. What
[fpcBookManager](https://github.com/WhisperBooks/fpcBookManager)'s
`bookmanagerd` + `bookpanel` do on a Raspberry Pi, without Linux.

**Where it is: the spike.** Nothing of the product is written yet. The
first thing is to measure - how fast a book goes out over the boards'
WiFi, with the screen still, drawing, or off - before deciding anything
(notes/spike.md). fpcBookManager's notes/kickstarter.md section 14 is
where this began.

| Folder | What it is |
|---|---|
| `spike/` | The timing tests: `speedtest.py` (MicroPython, throwaway) and `speedtest_c/` (the same test in C on the Pico SDK). |
| `notes/` | `spike.md` - the boards, the questions, the order, the results; `toolchain.md` - the Pico SDK and MicroPython on the Mac and the Pi 5. |
| `version.h` | The build number: the delivery that last changed the repository. |
| `wifi.cmake.example` | The WiFi for C builds: copied to `wifi.cmake`, which git ignores. |

## The boards

| Board | Chip, memory | Radio | Screen, touch | Card |
|---|---|---|---|---|
| Pimoroni Presto (a whole device) | RP2350B, 8 MB PSRAM, 16 MB flash | RM2 (CYW43439) | 4", 480 x 480, ST7701 fed every frame by the chip; capacitive | yes |
| Pimoroni Pico Plus 2 W on a Waveshare Pico-ResTouch-LCD-3.5 | RP2350B, 8 MB PSRAM, 16 MB flash | RM2 (CYW43439) | 3.5", 480 x 320, ILI9488 with its own memory; resistive (XPT2046) | yes, SDIO pins (a PIO driver) |

The same chip, radio and memory; only the screens differ - so the two
side by side say what a screen fed all the time costs the network.

## The link

The firmware is to speak **the link** of
[epubunum](https://github.com/WhisperBooks/Epubunum) (its
`notes/Link-protocol.md`): to a reader it is a BookManager.
fpcBookManager's `server/` and `common/` (Free Pascal) are the working
reference - its `server/linktest.lpr` test vectors are this firmware's
check that its proofs are the same.

## Building the C timing test

The Pico SDK (2.3.1 here) and an Arm toolchain (`arm-none-eabi-gcc`) -
from Raspberry Pi's VS Code extension, or by hand with `PICO_SDK_PATH`
set: **notes/toolchain.md** for the Mac and the Pi 5. The WiFi: copy
`wifi.cmake.example` to `wifi.cmake` (git ignores it) and fill it in.

    cd spike/speedtest_c
    cmake -B build -DPICO_BOARD=pimoroni_pico_plus2_w_rp2350     # or pimoroni_presto
    cmake --build build

`build/speedtest.uf2`: hold BOOT, plug in, drop it onto the drive.
**The WiFi password is compiled into the .uf2** - never pass one on.
**On the Presto, do the MicroPython timings and copy its files off
first** - a C build may overwrite its launcher and examples
(notes/toolchain.md 5). The board prints to USB serial (any terminal):
its address, then each timing. Fetched from another computer as with
the MicroPython test:

    curl -o /dev/null -w '%{size_download} bytes  %{time_total} s  %{speed_download} B/s\n' http://IP:8000/64

## The MicroPython test

`spike/speedtest.py`, from Thonny, on Pimoroni's MicroPython (the Presto
comes with it; the Plus 2 W takes the `pico_plus2_rp2350` build of
`pimoroni-pico-rp2350`). How to run it is at its top.
