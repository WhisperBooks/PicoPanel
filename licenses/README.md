# licenses - what the panel must be able to show

Started in delivery 67 (the owner 2026-12-19 00:25: "We should start a
licenses folder for when the UI will need the ability to display them for
legal reasons later"). THE PANEL SHOWS IT SINCE DELIVERY 112: "Settings" >
"System" > "Licenses..." lists index.txt's lines, the `may` ones too, and a
touch shows a license's files in the order index.txt names them, under its
name and kind. Not a lawyer's work: what the licenses say, as read.

AFTER ANYTHING HERE HAS CHANGED: `python3 tools/make_licenses.py` at the
repository's top - it makes PicoPanel/licenses_data.h, which is what the
firmware has (each file in it once, byte for byte; kept in the repository as
the other made headers are). A license of more than two files wants
textui.h's TEXTUI_PARTS raised: the tool says so.

- `index.txt` - one line for each: whether it must be shown (`must`) or only
  may be, the name, the license, its files. `|` between, `#` a comment. A
  screen or a page is to be made from this, not from a list in code.
- The other files are the licenses' own words: whole files as they came, or
  notices copied from the heads of the sources with the comment marks off.
  NOT TO BE EDITED OR SHORTENED. They may hold an e-mail address or a letter
  beyond ASCII (a name in lwip.txt): the panel's fonts have ASCII alone, and
  its page writes a "?" for such a letter - the bytes kept are the file's.
- newlib.txt is 78 KB of the 101: some 370 screens of the Presto's (305 of the
  ResTouch's) - all there, an arrow held runs through it in about a minute. A
  page for a phone, or a QR code to one, would still be kinder.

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

1. DONE in delivery 68: the SD driver's SDIO files, after ZuluSCSI-firmware
   and so GPL 3, are out of lib/ and of the firmware (no_sdio/ has the few
   names the rest of the driver asks for). They are still in GitHub's
   history, and in every .uf2 built before 68: none of those to be given to
   anyone.
2. The newlib text is from its repository, not from the toolchain the owner
   builds with (Arm's 15.2): to be set beside that one's before a release.
3. No separate license was found for the WiFi chip's own firmware, which
   cyw43-driver carries.
4. PicoPanel itself has no license.

Delivery 81 added Roboto, the keyboard's letters: pictures made from the font's
2.137 (Apache 2.0, as the file itself says and the npm package it came in,
roboto-fontface 0.10.0; newer ones are under the OFL).

Delivery 68 added Nayuki's QR codes. Its DHCP and DNS servers are
PicoPanel's own: nothing of pico-examples' is used.
