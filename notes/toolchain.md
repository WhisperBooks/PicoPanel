# The toolchains - C/C++ and MicroPython, on Windows

The owner, 2026-12-15: 14:17 "I'll need to sort out the toolchains =
C/C++ + MicroPython"; 14:30 "windows build host"; 14:31 "This should not
need the Pi5 either"; 14:33 a Raspberry Pi Debug Probe ("PicoProbe") too.
So ONE machine: Windows 10/11 builds, flashes, times and debugs. No Mac,
no Pi, no WSL.

SEEN HERE (the cloud workspace, Linux): Pico SDK 2.3.1 builds
PicoPanel/ (spike/speedtest_c until delivery 104) for both boards, no warnings - by PICO_SDK_PATH, and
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
   `PicoPanel` of the repository (it was `spike\speedtest_c` until delivery
   104 - AFTER THE MOVE: import the new folder, and delete its `build`
   folder once, CMake keeps the old path in it). SDK 2.3.1 when it asks (the
   CMakeLists.txt names it: the extension then fetches toolchain
   15_2_Rel1 and picotool 2.3.1 to go with it). Board (Switch Board,
   below): `pimoroni_presto`, `pimoroni_pico_plus2_w_rp2350`,
   `pico2_w`, or `pimoroni_pico_plus2_rp2350` (the Plus 2 - no WiFi).
4. **Compile** (the status bar). The .uf2: `PicoPanel\build\PicoPanel.uf2`.
   For the Presto the build also runs pioasm on `presto_st7701.pio`
   (since delivery 06); the extension brings pioasm with the SDK
   (`%USERPROFILE%\.pico-sdk\tools\2.3.1\pioasm`) - not seen on
   Windows yet.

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
3. Open `spike\speedtest.py` (not in the repository since the move of
   2026-12-20: `git show a853cda:spike/speedtest.py`), set MODE at its top, **Run current script**
   (F5): it runs on the board, its prints in Thonny's Shell. Stop (Ctrl+F2)
   before the next.

Firmware:
- Presto: comes with Pimoroni's MicroPython, launcher and examples.
  Newer: Pimoroni's `presto` repository's releases.
- Pico Plus 2 W: Pimoroni's `pimoroni-pico` releases (v1.29.0-2 has
  `pico_plus2-v1.29.0-2-pimoroni-micropython.uf2`; the older
  `pimoroni-pico-rp2350` is archived). Its notes of before said the Plus 2
  build is the one with WiFi for the Plus 2 W too - not tried here yet.
- Pico 2 W: the same release's `pico2_w-...uf2`, or micropython.org's.
  Onto the board as in 2.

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

## 8. What 2026-12-15 taught (the first day on Windows)

- TRUST THE FOLDER: VS Code opens an imported folder in Restricted Mode,
  where the extension does nothing - the bar at the top: Manage > Trust.
- THE EXTENSION'S SIDEBAR is the Pico-board icon (not MicroPico's, just
  above it): Import Project, Compile Project, Run Project (USB), Clean
  CMake, Switch Board, Debug Project. Or Ctrl+Shift+P, "Raspberry Pi
  Pico: ...".
- "Board: unknown" is read once, when the folder opens: Developer: Reload
  Window after a CMakeLists.txt changes. Switch Board rewrites the line
  `set(PICO_BOARD ... CACHE STRING "Board type")` of CMakeLists.txt (a
  tracked file: switch back before a commit), deletes `build` and
  configures again - Compile again after it.
- A DELIVERY WITH A CMakeLists.txt PUTS THE BOARD BACK to the Plus 2 W
  (the line Switch Board rewrites is in it): Switch Board again after
  applying one. The board's first serial line says which board the
  .uf2 was built for ("on pimoroni_presto") - 2026-12-16: a Plus 2 W
  build ran on the Presto, WiFi and all, and showed no picture.
- "CMake could not be reconfigured" hides CMake's own words: Help >
  Toggle Developer Tools > Console has them. The first time it was
  wifi.cmake missing.
- A CHANGED wifi.cmake is taken at the next Compile - but a .uf2 copied
  without compiling is the old one (the board said "joining your-ssid"):
  compare `Get-Item wifi.cmake, PicoPanel\build\PicoPanel.uf2`
  times. Since delivery 04 the build stops while wifi.cmake still says
  your-ssid.
- LINE ENDINGS: `.gitattributes` keeps LF (the extension needs it).
  After delivery 04 is applied, once: `git add --renormalize .` and a
  commit.
- WHICH COM PORT: Raspberry Pi's USB vendor is 2E8A; product 0005 is
  MicroPython, 0009 the Pico SDK's USB serial (our C test):

      Get-CimInstance Win32_PnPEntity | Where-Object { $_.Name -match '\(COM\d+\)' } | Select-Object Name, DeviceID

- A SERIAL MONITOR WITHOUT INSTALLING ANYTHING (DtrEnable: without it the
  board takes the port as closed and sends nothing; a reset of the board
  closes the port - run it again):

      $p = New-Object System.IO.Ports.SerialPort COM11,115200; $p.DtrEnable = $true; $p.Open(); while ($true) { $p.ReadLine() }

- BOOT HELD = no COM port, an RP2350 drive (and no MicroPython).
- A FULL BACKUP of a board, held in BOOT (all its flash - firmware and
  files; copied back onto the drive to restore):

      & "$env:USERPROFILE\.pico-sdk\picotool\2.3.1\picotool\picotool.exe" save -a presto-backup.uf2

- A MICROPYTHON TEST THAT STARTS ON ITS OWN (away from the PC, on a
  charger): Thonny has no Rename - from its Shell,
  `import os; os.rename('main.py', 'launcher.py')`, then File > Save
  copy... > Raspberry Pi Pico > `main.py`. Back:
  `import os; os.remove('main.py'); os.rename('launcher.py', 'main.py')`.
- A C TEST RUNS ON ITS OWN from power-on: flash at the PC, then any
  charger. The router gives the same address again (same radio).
- NEVER TIME ON THE DESK: the laptop and two monitors cut the bare Plus 2
  W to a sixth (spike.md 4).
- Pimoroni's MicroPython for the RP2350 boards moved back into
  `pimoroni-pico`'s releases (v1.29.0-2: `pico_plus2-...uf2`,
  `pico2_w-...uf2`); `pimoroni-pico-rp2350` is archived.


## Unpacking a delivery: not with the zip's times (2026-12-20)

A zip keeps each file's time, and Windows gives it back on unpacking. Ninja
builds a file again only when it is NEWER than what was built from it: a
delivery whose files were written before the last build of a folder is not
compiled there, and the old .uf2 stands (the owner 2026-12-20 22:06: "My last
build for ResTouch didn't compile 107 but left me 106" - 107's files are of
21:48 to 21:50, the ResTouch's 106 was built after that; the Presto's, built
before, took 107). UNPACK WITH THE TIME OF UNPACKING, at the repository's top:

    tar -xmf C:\path\PicoPanel-NNN-topic.zip

(Windows' own tar reads a zip; m: the files get the time they are unpacked at.)
When it has happened: `& $cm --build build-plus2w --clean-first`, once.

## Building from the command line (the owner 2026-12-16 20:16 asked)

The extension's own CMake and Ninja, a folder for each board or trial
(build-* is git-ignored; leave the extension's own build/ alone). In
PowerShell, in PicoPanel:

    $cm = (Get-ChildItem "$env:USERPROFILE\.pico-sdk\cmake\*\bin\cmake.exe" | Select-Object -Last 1).FullName
    $nj = (Get-ChildItem "$env:USERPROFILE\.pico-sdk\ninja\*\ninja.exe" | Select-Object -Last 1).FullName
    & $cm -S . -B build-presto -G Ninja -DCMAKE_MAKE_PROGRAM="$nj" -DPICO_BOARD=pimoroni_presto
    & $cm --build build-presto

-DPICO_BOARD on the command line wins over CMakeLists.txt's board
line. Delivery 25's trial without lwIP's copy, beside it:

    & $cm -S . -B build-nocopy -G Ninja -DCMAKE_MAKE_PROGRAM="$nj" -DPICO_BOARD=pimoroni_presto -DSPEEDTEST_NO_COPY=ON
    & $cm --build build-nocopy

The .uf2 is in each folder. (Not -DCMAKE_C_FLAGS=...: it replaces the
SDK's own compiler flags and the build fails - tried here.)

$cm AND $nj LAST ONLY FOR THE WINDOW THAT SET THEM (the owner 2026-12-17
11:25: "The expression after '&' ... was not valid" from his
C:\utils\pico-build-presto.ps1 - $cm empty). A .ps1 has its own scope:
it does not see variables set at the prompt, nor the prompt its. A
script of the build sets them itself - its first two lines the $cm and
$nj lines above, then the configure and build. Run as
`. C:\utils\pico-build-presto.ps1` (a dot and a space first) to keep
$cm and $nj in the window afterwards.

THE RESTOUCH BOARDS' SCRIPTS (2026-12-17 17:41): delivery 47's
pico-build-restouch.ps1 FAILED - PowerShell does not put a variable's
value into a native command's argument that begins with "-" unless the
whole argument is quoted ("-DPICO_BOARD=$pico"), so CMake got the board
'$pico'. (And a script downloaded is blocked until Unblock-File - one
typed into Notepad is not.) In its place two plain copies of the
Presto's script, each with its board written in:
pico-build-plus2w.ps1 (pimoroni_pico_plus2_w_rp2350, build-plus2w) and
pico-build-pico2w.ps1 (pico2_w, build-pico2w) - given 17:41, the Plus
2 W's in use since 17:52. Both ResTouch builds
drive the ResTouch's screen and card. The picture turned 180 degrees
(delivery 48): -DPICOPANEL_ROTATE_180=ON added to the configure line
(the build folder keeps it; =OFF to turn it back).
