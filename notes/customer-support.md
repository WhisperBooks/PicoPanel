# Customer support - what a panel can be brought back from, and with what

Started 2026-12-20 (the owner 22:31: "I'm just looking into things and asking a
question. Make a note in notes/customer-support.md"). QUESTIONS AND WHAT IS KNOWN
OF THEIR ANSWERS, for when panels are in other people's hands. NOTHING HERE IS
BUILT; where a thing was not tried, it says so.

## 1. The plug pulled during an update

The owner 22:26, of the update's "DO NOT PULL THE PLUG.": "If the plug was pulled
would it be recoverable?" YES - the panel is as it was before the update.

- The flash holds two copies of the firmware, A and B (PicoPanel/update.h,
  notes/spike.md 45). An update is written to the copy that does not run; the
  one that runs is not touched.
- Cut while it is written: the chip's boot ROM starts the old copy at the next
  power. The update is sent again.
- Cut after it, while the new copy is on trial: a new copy keeps its place only
  when it has been on the network for 15 s and says so itself; any restart
  before that is the old copy's.
- HOW FAR THAT IS TRIED: the boot ROM's own code run in an emulator over a
  made-up flash, the power cut at some 90 places of an update and in the
  confirming - the old copy started each time (spike.md 45). ON A BOARD: an
  update cancelled and two done (the ResTouch, 2026-12-20); a plug pulled in the
  middle of the writing - NOT TRIED.
- THE ONE EXCEPTION: a board's FIRST update ends by writing the table of the two
  copies, a twentieth of a second or so; cut just then, the board waits for a
  .uf2 over USB. A board that has been updated once is past it.
- THE LAST RESORT, always there: BOOT held while the USB cable is plugged in, a
  .uf2 dropped onto the drive that appears. That loader is in the chip's ROM;
  no firmware, good or damaged, can take it away.
- So the capitals say more than the risk is: what a pulled plug loses is the
  update. The words could say so (offered 22:26, not asked for).

## 2. A tool that puts firmware back

The owner 22:28: "Could we provide a FPC version of Picotool that replaced
damaged firmware?" YES, AND IT NEED NOT BE A PICOTOOL. Bringing a board back is
two steps: the chip in its USB loader (BOOTSEL), a .uf2 copied to the drive it
shows.

THE SMALL TOOL - Free Pascal with files and a serial port, no USB library, no
driver, the same on Windows, macOS and Linux:
1. Into the loader. BOOT held while plugging in: always. No firmware that the
   ROM accepts: it goes there by itself. A firmware that still runs: its USB
   serial port opened at 1200 baud restarts it into the loader - the Pico SDK's
   own (2.3.1: pico_usb_reset, PICO_ENABLE_USB_RESET_VIA_BAUD_RATE, on unless
   turned off) - NOT TRIED ON OUR BUILDS.
2. The drive found (its INFO_UF2.TXT says what it is), the .uf2 copied; the
   board restarts itself.

A PICOTOOL IN FREE PASCAL - the loader's own protocol, PICOBOOT, over USB by
libusb's bindings: 32-byte commands (erase, write, read, reboot; the SDK's
src/common/boot_picoboot_headers/include/boot/picoboot.h). It gains a check of
what was written, progress, no drive to look for. On Windows the RP2350 brings
the descriptors by which the driver is installed without Zadig - so picotool's
own notes say of Zadig ("only required for RP2040") and a third tool's (rpprog:
"usually"); not tried here. More code and libusb on each system; recovery does
not need it.

TO BE SETTLED BEFORE ANYONE ELSE RUNS EITHER:
- WHICH BOARD. In the loader a Presto and a Plus 2 W are the same chip and take
  the same family of .uf2: the wrong board's image goes in without a word. The
  tool asks, or reads the board from the firmware while it still runs.
- WHICH IMAGE. The owner's builds have his WiFi's password and his update key
  in them (README: "never pass one on"). An image for others is built with
  neither; the panel's own WiFi setup joins it to a network. The build asks for
  a network today (CMakeLists.txt): it wants a way to be built without.
- HOW OLD. A board that has had an update takes only firmware from delivery 85
  on (spike.md 45).
- WHERE IT LIVES: which repository; whether this workspace can compile Free
  Pascal was not looked at.

NOT DECIDED: whether to make either. The owner was asking.
