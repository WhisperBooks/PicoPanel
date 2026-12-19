# licenses - what the panel must be able to show

Started in delivery 67 (the owner 2026-12-19 00:25: "We should start a
licenses folder for when the UI will need the ability to display them for
legal reasons later"). Nothing reads it yet. Not a lawyer's work: what the
licenses say, as read.

- `index.txt` - one line for each: whether it must be shown (`must`) or only
  may be, the name, the license, its files. `|` between, `#` a comment. A
  screen or a page is to be made from this, not from a list in code.
- The other files are the licenses' own words: whole files as they came, or
  notices copied from the heads of the sources with the comment marks off.
  NOT TO BE EDITED OR SHORTENED. They may hold an e-mail address or a letter
  beyond ASCII (a name in lwip.txt): the panel's 8 x 8 font has ASCII alone.
- newlib.txt is 78 KB of the 101: a page for a phone, or a QR code to one,
  more than a 240-pixel screen.

THE RULE: whatever is added to the firmware from elsewhere gets its text and
its line here in the same delivery.

## How the list was made

From the link maps of build 66's three firmwares (gcc 13.2, SDK 2.3.1): every
file that puts a byte in them, and the license at its head - not from the
notes. Where each text is from: the SDK 2.3.1 and its lib/cyw43-driver
(055d642), lib/lwip (77dcd25), lib/tinyusb (86ad6e5); lib/ here;
presto_screen.c; newlib's COPYING.NEWLIB from github.com/mirror/
newlib-cygwin (1b7c72f, 2024-09-11).

Not listed, as nothing is asked for: libgcc (GPL 3 with GCC's runtime
exception, which frees programs built by GCC); Inter (OFL - only a picture
drawn with it is in the firmware).

## Open

1. THE SD DRIVER'S SDIO FILES ARE NOT COVERED. They are after
   ZuluSCSI-firmware, which is GPL 3 (the driver's README says where they
   come from; 329 of rp2040_sdio.c's 587 lines are in ZuluSCSI's sdio.cpp
   word for word); the driver gives them no notice. They are in lib/ and
   linked into all three firmwares, though the card is read by SPI and they
   never run. Until they are out, a .uf2 given to others may fall under the
   GPL as a whole. Tried, not applied: without them the three firmwares
   build, 10 KB smaller, the SPI code the same.
2. The newlib text is from its repository, not from the toolchain the owner
   builds with (Arm's 15.2): to be set beside that one's before a release.
3. No separate license was found for the WiFi chip's own firmware, which
   cyw43-driver carries.
4. PicoPanel itself has no license.

Coming with the WiFi's setup: the DHCP server (MIT, Damien P. George - in
micropython.txt's words), the DNS server (BSD-3-Clause, Raspberry Pi), the
QR code (MIT, Project Nayuki).
