# The toolchains - C/C++ and MicroPython, on Windows

The owner, 2026-12-15: 14:17 "I'll need to sort out the toolchains =
C/C++ + MicroPython"; 14:30 "windows build host"; 14:31 "This should not
need the Pi5 either"; 14:33 a Raspberry Pi Debug Probe ("PicoProbe") too.
So ONE machine: Windows 10/11 builds, flashes, times and debugs. No Mac,
no Pi, no WSL.

SEEN HERE (the cloud workspace, Linux): Pico SDK 2.3.1 builds
spike/speedtest_c for both boards, no warnings - by PICO_SDK_PATH, and
by the extension's own layout (a .pico-sdk folder as the extension makes
it, with no PICO_SDK_PATH: the block at the top of its CMakeLists.txt
found the SDK and the compiler). NOT SEEN: anything on Windows.

## 1. C/C++: VS Code and Raspberry Pi's extension

1. Install Visual Studio Code (1.105.1 or later).
2. Extensions: install **Raspberry Pi Pico** (by Raspberry Pi). Its
   README: "Raspberry Pi OS and Windows - No additional requirements are
   needed." It downloads the SDK, the Arm toolchain, CMake, Ninja,
   picotool and OpenOCD itself, into `%USERPROFILE%\.pico-sdk`.
3. The Pico icon (left bar) > **Import Project** > the folder
   `spike\speedtest_c` of the repository. SDK 2.3.1 when it asks (the
   CMakeLists.txt names it: the extension then fetches toolchain
   15_2_Rel1 and picotool 2.3.1 to go with it). Board: the Plus 2 W
   (`pimoroni_pico_plus2_w_rp2350`) or `pimoroni_presto`.
4. **Compile** (the status bar). The .uf2: `spike\speedtest_c\build\speedtest.uf2`.

CMakeLists.txt already holds the block the extension writes into a
project ("DO NOT EDIT THE FOLLOWING LINES ..."), word for word: the
extension should take the folder as its own and not edit a tracked
file. If Import changes CMakeLists.txt all the same, say so - a
delivery would overwrite the change. The `.vscode` folder it makes is
the machine's own: git ignores it.

THE WIFI: copy `wifi.cmake.example` (the repository's root) to
`wifi.cmake` and fill it in - git ignores it. 2.4 GHz networks only.
THE PASSWORD IS IN THE .uf2: never pass one on.

## 2. Putting a .uf2 on a board

Hold BOOT, plug in USB-C (or hold BOOT and press RESET), and a drive
called RP2350 appears in Explorer: copy the .uf2 onto it. The board
restarts into it. (With the Debug Probe: the extension's **Run** /
**Flash** sends it by SWD instead - 5.)

THE PRESTO FIRST: its MicroPython timings, and its files copied off
(Thonny's Files pane: right-click > Download), BEFORE any C build goes
onto it. A C build may overwrite its launcher and examples, and putting
MicroPython back does not bring them back. The Plus 2 W has nothing of
yours on it to lose.

## 3. The board's prints (USB serial)

The C test prints on USB serial (a COM port). Any of:
- VS Code: the Serial Monitor (Microsoft's extension; the Pico extension
  may suggest it) - the board's COM port.
- PuTTY: Connection type Serial, the COM port (Device Manager > Ports),
  any speed.
- Thonny (below) - only while it is not talking MicroPython to the board.
The first lines wait up to 5 s for a terminal; or press RESET once the
terminal is open.

## 4. MicroPython: Thonny

1. Thonny (thonny.org - the Windows installer has its own Python).
2. Tools > Options > Interpreter: **MicroPython (Raspberry Pi Pico)**,
   the board's COM port.
3. Open `spike\speedtest.py`, set MODE at its top, **Run current script**
   (F5): it runs on the board, its prints in Thonny's Shell. Stop (Ctrl+F2)
   before the next.

Firmware:
- Presto: comes with Pimoroni's MicroPython, launcher and examples.
  Newer: Pimoroni's `presto` repository's releases.
- Pico Plus 2 W: Pimoroni's `pimoroni-pico-rp2350` releases. Owners on
  Pimoroni's forum report its `pico_plus2_rp2350` build has the WiFi for
  the Plus 2 W (the name says nothing of it); a build named for the Plus
  2 W, if a release lists one, is the one to take. Onto the board as in 2.

## 5. The Raspberry Pi Debug Probe

The probe on USB, its SWD lead to the board's debug connector: the
extension's **Debug Project** (F5 in VS Code) flashes by SWD, stops at
main() and steps through - OpenOCD with `interface/cmsis-dap.cfg`, both
fetched by the extension. No BOOT button, no drive: the quickest way to
try a build again and again. Its UART lead gives a second serial port
(a COM port of the probe's own) for a firmware that prints on a UART.

- Pico Plus 2 W: a 3-pin JST-SH debug connector on the board (the
  probe's SWD lead fits) - check which end the ResTouch leaves free.
- Presto: whether its SWD is reachable in its stand - to check.
- Debugging needs a Debug build (the extension's CMake build type);
  speed is timed only on Release.

## 6. The timing from Windows

Windows 10/11 has curl. In PowerShell, `curl.exe` (plain `curl` there is
PowerShell's Invoke-WebRequest):

    curl.exe -o NUL -w "%{size_download} bytes  %{time_total} s  %{speed_download} B/s`n" http://IP:8000/64

(`n is PowerShell's newline.) Three runs each; the board where it would
sit; its RSSI written down (spike.md 4). The Windows machine on wired
Ethernet if it can be, so its own WiFi is not in the timing.

## 7. The SD cards

- 32 GB (SDHC): FAT32 as it comes. Nothing to do.
- 128 GB (SDXC, 2026-12-15 evening): exFAT as they come - make them
  FAT32. Windows's own Format offers no FAT32 above 32 GB; Rufus ("Boot
  selection: Non bootable", "File system: Large FAT32") does it. FAT32
  for good, not only for the spike: the firmware will never read exFAT
  (CLAUDE.md - Microsoft's licence).
- Books copied on from Windows Explorer: copy into a folder, then move
  the finished books into the book folder (fpcBookManager
  notes/books-not-whole.md - a half-copied book is still listed).
